#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kDegToRad = kPi / 180.f;

// 固定时间步长 1/120 秒：逻辑更新与渲染帧率解耦，物理表现稳定
constexpr float kFixedStep = 1.f / 120.f;
// 单帧最大累计时间：拖动窗口、系统卡顿后避免"时间爆炸"式追帧
constexpr float kMaxFrameTime = 0.1f;

// 系统字体候选路径（只用于 HUD 与提示文字，不参与玩法）
// 全部加载失败时自动隐藏文字，游戏仍可完整游玩
const char* const kFontCandidates[] = {
    "C:/Windows/Fonts/msyh.ttc",
    "C:/Windows/Fonts/msyhbd.ttc",
    "C:/Windows/Fonts/arial.ttf",
    "C:/Windows/Fonts/segoeui.ttf",
    "/System/Library/Fonts/PingFang.ttc",
    "/System/Library/Fonts/Helvetica.ttc",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
};

// 关卡布局（二维数组）：0 = 空，1 = 普通砖（1 击），2 = 加固砖（2 击），3 = 重装砖（3 击）
// 每关固定 6 行 × 10 列，直接改数字就能编辑关卡
const int kLevelLayouts[cfg::kLevelCount][cfg::kGridRows][cfg::kGridCols] = {
    // ---- 第 1 关：经典满排，中间夹一排加固砖 ----
    {
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 2, 2, 2, 2, 2, 2, 1, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    },
    // ---- 第 2 关：金字塔，塔尖放重装砖 ----
    {
        {0, 0, 0, 0, 3, 3, 0, 0, 0, 0},
        {0, 0, 0, 2, 2, 2, 2, 0, 0, 0},
        {0, 0, 1, 1, 1, 1, 1, 1, 0, 0},
        {0, 1, 1, 2, 2, 2, 2, 1, 1, 0},
        {1, 1, 2, 2, 3, 3, 2, 2, 1, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    },
    // ---- 第 3 关：对称堡垒，缺口多、整体更硬 ----
    {
        {2, 2, 0, 0, 3, 3, 0, 0, 2, 2},
        {1, 1, 0, 0, 1, 1, 0, 0, 1, 1},
        {0, 0, 2, 2, 0, 0, 2, 2, 0, 0},
        {0, 2, 1, 1, 2, 2, 1, 1, 2, 0},
        {1, 1, 2, 2, 1, 1, 2, 2, 1, 1},
        {2, 0, 1, 1, 0, 0, 1, 1, 0, 2},
    },
};

}  // namespace

// ============================================================
// 构造与主循环
// ============================================================

Game::Game()
    : window_(sf::VideoMode(cfg::kWindowWidth, cfg::kWindowHeight),
              "Breakout  -  C++17 + SFML 2.5",
              sf::Style::Titlebar | sf::Style::Close),
      paddle_(static_cast<float>(cfg::kWindowWidth) * 0.5f, cfg::kPaddleY,
              cfg::kFieldLeft, cfg::kFieldRight),
      rng_(std::random_device{}()) {
    window_.setVerticalSyncEnabled(true);
    // 双保险：即使显示器不支持垂直同步，也不会进入忙等空转状态
    window_.setFramerateLimit(60u);
    window_.setKeyRepeatEnabled(false);

    loadFont();
    restartGame();
}

void Game::run() {
    sf::Clock frameClock;
    float accumulator = 0.f;

    while (window_.isOpen()) {
        processEvents();

        float frameTime = frameClock.restart().asSeconds();
        if (frameTime > kMaxFrameTime) {
            frameTime = kMaxFrameTime;
        }
        accumulator += frameTime;

        // 以固定步长消费累计时间：渲染帧率高低都不会改变逻辑步长
        while (accumulator >= kFixedStep) {
            update(kFixedStep);
            accumulator -= kFixedStep;
        }

        render();
    }
}

void Game::processEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            continue;
        }
        if (event.type != sf::Event::KeyPressed) {
            continue;
        }

        switch (event.key.code) {
        case sf::Keyboard::Escape:
            window_.close();
            break;

        case sf::Keyboard::P:
            if (state_ == State::Playing) {
                state_ = State::Paused;
            } else if (state_ == State::Paused) {
                state_ = State::Playing;
            }
            break;

        case sf::Keyboard::R:
            restartGame();
            break;

        case sf::Keyboard::Space:
            if (state_ == State::Ready) {
                launchBall();
            } else if (state_ == State::LevelClear) {
                nextLevel();
            } else if (state_ == State::GameOver || state_ == State::Victory) {
                restartGame();
            } else if (state_ == State::Paused) {
                state_ = State::Playing;
            }
            break;

        default:
            break;
        }
    }
}

// ============================================================
// 流程控制
// ============================================================

void Game::restartGame() {
    score_ = 0;
    lives_ = cfg::kStartLives;
    level_ = 1;
    statusText_.clear();
    statusTimer_ = 0.f;
    startLevel(level_);
}

void Game::startLevel(int level) {
    level_ = std::clamp(level, 1, cfg::kLevelCount);

    bricks_.clear();
    balls_.clear();
    powerUps_.clear();
    paddleBoostTimer_ = 0.f;

    // 依据二维数组布局实例化砖块对象
    const int (*layout)[cfg::kGridCols] = kLevelLayouts[level_ - 1];
    bricks_.reserve(static_cast<std::size_t>(cfg::kGridRows * cfg::kGridCols));
    for (int row = 0; row < cfg::kGridRows; ++row) {
        for (int col = 0; col < cfg::kGridCols; ++col) {
            const int hitPoints = layout[row][col];
            if (hitPoints <= 0) {
                continue;
            }
            const float x = cfg::kBrickOriginX + static_cast<float>(col) * (cfg::kBrickWidth + cfg::kBrickGapX);
            const float y = cfg::kBrickTop + static_cast<float>(row) * (cfg::kBrickHeight + cfg::kBrickGapY);
            bricks_.emplace_back(sf::Vector2f(x, y), sf::Vector2f(cfg::kBrickWidth, cfg::kBrickHeight), hitPoints);
        }
    }

    paddle_.resetWidth();  // 恢复出厂宽度（同时清掉上一关残留的加长状态）
    paddle_.centerAt(static_cast<float>(cfg::kWindowWidth) * 0.5f);

    respawnBall();
    state_ = State::Ready;
}

void Game::nextLevel() {
    if (level_ >= cfg::kLevelCount) {
        state_ = State::Victory;
        return;
    }
    startLevel(level_ + 1);
}

void Game::respawnBall() {
    balls_.clear();
    balls_.emplace_back(ballRestPosition(), cfg::kBallRadius);
}

void Game::launchBall() {
    if (state_ != State::Ready || balls_.empty()) {
        return;
    }

    // 发射方向接近垂直向上，带一点随机偏移，避免每次开局完全一样
    std::uniform_real_distribution<float> spread(-18.f, 18.f);
    const float angle = (-90.f + spread(rng_)) * kDegToRad;
    const float speed = std::min(cfg::kBallSpeed + static_cast<float>(level_ - 1) * cfg::kBallSpeedPerLevel,
                                 cfg::kBallSpeedMax);

    Ball& ball = balls_.front();
    ball.setPosition(ballRestPosition());
    ball.aim(angle, speed);
    state_ = State::Playing;
}

void Game::loseLife() {
    --lives_;
    paddleBoostTimer_ = 0.f;
    paddle_.resetWidth();
    powerUps_.clear();

    if (lives_ <= 0) {
        lives_ = 0;
        balls_.clear();
        state_ = State::GameOver;
        return;
    }

    respawnBall();
    state_ = State::Ready;
}

// ============================================================
// 逐帧更新
// ============================================================

void Game::update(float dt) {
    switch (state_) {
    case State::Ready:
        updatePaddle(dt);
        updateStatus(dt);
        if (!balls_.empty()) {
            // 待发射时球贴住挡板，跟着一起移动
            balls_.front().setPosition(ballRestPosition());
        }
        break;

    case State::Playing:
        updatePaddle(dt);
        updatePaddleBoost(dt);
        updatePowerUps(dt);
        updateBalls(dt);  // 内部可能触发扣命或过关，从而改变 state_
        updateStatus(dt);
        break;

    default:
        // 暂停 / 过关 / 结束：世界静止
        break;
    }
}

void Game::updatePaddle(float dt) {
    float direction = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) {
        direction -= 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) {
        direction += 1.f;
    }
    paddle_.update(dt, direction);
}

void Game::updatePaddleBoost(float dt) {
    if (paddleBoostTimer_ <= 0.f) {
        return;
    }
    paddleBoostTimer_ -= dt;
    if (paddleBoostTimer_ <= 0.f) {
        paddleBoostTimer_ = 0.f;
        paddle_.resetWidth();
    }
}

void Game::updateBalls(float dt) {
    for (Ball& ball : balls_) {
        // 按本帧位移拆成小步：单步位移不超过 0.8 倍半径，杜绝高速穿透
        const float distance = ball.getSpeed() * dt;
        const float maxStep = cfg::kBallRadius * 0.8f;
        int steps = 1;
        if (distance > maxStep) {
            steps = static_cast<int>(std::ceil(distance / maxStep));
        }
        steps = std::clamp(steps, 1, 16);
        const float subDt = dt / static_cast<float>(steps);

        for (int i = 0; i < steps; ++i) {
            ball.update(subDt);

            handleWallCollision(ball);
            handlePaddleCollision(ball);
            handleBrickCollision(ball);

            if (ball.isOutOfField(cfg::kFieldBottom)) {
                break;
            }
        }
    }

    // 及时回收失效对象：出界的球、已被击碎的砖块
    balls_.erase(std::remove_if(balls_.begin(), balls_.end(),
                                [](const Ball& ball) { return ball.isOutOfField(cfg::kFieldBottom); }),
                 balls_.end());
    bricks_.erase(std::remove_if(bricks_.begin(), bricks_.end(),
                                 [](const Brick& brick) { return !brick.isAlive(); }),
                  bricks_.end());

    // 过关优先判定：最后一颗砖被击碎的同时球也掉出去，仍算通关
    if (isCleared()) {
        score_ += 100 * level_;  // 过关奖励
        balls_.clear();
        powerUps_.clear();
        paddleBoostTimer_ = 0.f;
        paddle_.resetWidth();
        state_ = (level_ >= cfg::kLevelCount) ? State::Victory : State::LevelClear;
        return;
    }

    // 所有球都出界才扣命（多球时掉一颗不影响）
    if (balls_.empty()) {
        loseLife();
    }
}

void Game::updatePowerUps(float dt) {
    for (PowerUp& powerUp : powerUps_) {
        powerUp.update(dt);

        // 只有被挡板接住才生效
        if (powerUp.isCaughtBy(paddle_.getBounds())) {
            powerUp.consume();
            applyPowerUp(powerUp.getType());
        }
    }

    powerUps_.erase(std::remove_if(powerUps_.begin(), powerUps_.end(),
                                   [](const PowerUp& powerUp) {
                                       return !powerUp.isActive() || powerUp.isBelow(cfg::kFieldBottom);
                                   }),
                    powerUps_.end());
}

void Game::updateStatus(float dt) {
    if (statusTimer_ <= 0.f) {
        return;
    }
    statusTimer_ -= dt;
    if (statusTimer_ <= 0.f) {
        statusTimer_ = 0.f;
        statusText_.clear();
    }
}

// ============================================================
// 碰撞处理
// 统一原则：
//   1) 先修正位置把球推出物体表面，再改速度方向；
//   2) 用 abs() 强制速度指向"正确的一侧"，同一帧内重复检测也不会反复翻转。
// ============================================================

void Game::handleWallCollision(Ball& ball) {
    const float radius = ball.getRadius();
    sf::Vector2f position = ball.getPosition();
    sf::Vector2f velocity = ball.getVelocity();
    bool changed = false;

    if (position.x - radius < cfg::kFieldLeft) {
        position.x = cfg::kFieldLeft + radius;
        velocity.x = std::abs(velocity.x);
        changed = true;
    } else if (position.x + radius > cfg::kFieldRight) {
        position.x = cfg::kFieldRight - radius;
        velocity.x = -std::abs(velocity.x);
        changed = true;
    }

    if (position.y - radius < cfg::kFieldTop) {
        position.y = cfg::kFieldTop + radius;
        velocity.y = std::abs(velocity.y);
        changed = true;
    }

    if (changed) {
        ball.setPosition(position);
        ball.setVelocity(velocity);
    }
}

void Game::handlePaddleCollision(Ball& ball) {
    // 只处理向下运动的球，避免在挡板内部反复触发
    if (ball.getVelocity().y <= 0.f) {
        return;
    }

    const sf::FloatRect paddleBounds = paddle_.getBounds();
    if (!ball.getBounds().intersects(paddleBounds)) {
        return;
    }

    const sf::Vector2f center = ball.getPosition();
    // 球心已经钻到挡板下半部：判定为漏球，交给出界逻辑处理
    if (center.y > paddleBounds.top + paddleBounds.height * 0.6f) {
        return;
    }

    // 把球贴到挡板顶面上，防止嵌入
    ball.setPosition(sf::Vector2f(center.x, paddleBounds.top - ball.getRadius() - 0.01f));

    // ---- 核心：按击中位置决定反弹角度 ----
    // offset ∈ [-1, 1]：-1 最左，0 正中间，+1 最右
    const float halfWidth = paddleBounds.width * 0.5f;
    const float paddleCenterX = paddleBounds.left + halfWidth;
    const float offset = std::clamp((center.x - paddleCenterX) / halfWidth, -1.f, 1.f);

    // 偏离中心越远，反弹越偏向水平；正中间则近乎垂直弹起
    const float angle = offset * cfg::kMaxBounceAngleDeg * kDegToRad;
    const sf::Vector2f direction(std::sin(angle), -std::cos(angle));

    float speed = ball.getSpeed();
    speed = std::clamp(speed * 1.01f, cfg::kBallSpeed, cfg::kBallSpeedMax);  // 每次接球略微加速
    ball.setVelocity(direction * speed);
}

void Game::handleBrickCollision(Ball& ball) {
    const sf::FloatRect ballBounds = ball.getBounds();

    // 一步之内可能同时压到多块砖：只处理穿透最浅的一块，剩下的留给下一步
    Brick* hitBrick = nullptr;
    sf::FloatRect hitBounds;
    float hitOverlapX = 0.f;
    float hitOverlapY = 0.f;
    float bestDepth = std::numeric_limits<float>::max();

    for (Brick& brick : bricks_) {
        if (!brick.isAlive()) {
            continue;
        }
        const sf::FloatRect brickBounds = brick.getBounds();
        if (!ballBounds.intersects(brickBounds)) {
            continue;
        }

        const float overlapX = std::min(ballBounds.left + ballBounds.width, brickBounds.left + brickBounds.width) -
                               std::max(ballBounds.left, brickBounds.left);
        const float overlapY = std::min(ballBounds.top + ballBounds.height, brickBounds.top + brickBounds.height) -
                               std::max(ballBounds.top, brickBounds.top);
        const float depth = std::min(overlapX, overlapY);

        if (depth < bestDepth) {
            bestDepth = depth;
            hitBrick = &brick;
            hitBounds = brickBounds;
            hitOverlapX = overlapX;
            hitOverlapY = overlapY;
        }
    }

    if (hitBrick == nullptr) {
        return;
    }

    sf::Vector2f position = ball.getPosition();
    sf::Vector2f velocity = ball.getVelocity();
    const float radius = ball.getRadius();
    constexpr float kEps = 0.05f;

    // 穿透较浅的方向就是撞击面：水平面反弹 vx，垂直面反弹 vy
    if (hitOverlapX < hitOverlapY) {
        if (position.x < hitBounds.left + hitBounds.width * 0.5f) {
            position.x = hitBounds.left - radius - kEps;
            velocity.x = -std::abs(velocity.x);
        } else {
            position.x = hitBounds.left + hitBounds.width + radius + kEps;
            velocity.x = std::abs(velocity.x);
        }
    } else {
        if (position.y < hitBounds.top + hitBounds.height * 0.5f) {
            position.y = hitBounds.top - radius - kEps;
            velocity.y = -std::abs(velocity.y);
        } else {
            position.y = hitBounds.top + hitBounds.height + radius + kEps;
            velocity.y = std::abs(velocity.y);
        }
    }

    ball.setPosition(position);
    ball.setVelocity(velocity);

    if (hitBrick->damage()) {
        score_ += hitBrick->getScoreValue();
        maybeDropPowerUp(*hitBrick);  // 击碎时按概率掉落道具
    }
}

// ============================================================
// 道具
// ============================================================

void Game::maybeDropPowerUp(const Brick& brick) {
    std::uniform_real_distribution<float> chance(0.f, 1.f);
    if (chance(rng_) > cfg::kPowerUpChance) {
        return;
    }

    std::uniform_int_distribution<int> pick(0, 1);
    const PowerUpType type = (pick(rng_) == 0) ? PowerUpType::ExpandPaddle : PowerUpType::MultiBall;
    powerUps_.emplace_back(type, brick.getCenter());
}

void Game::applyPowerUp(PowerUpType type) {
    switch (type) {
    case PowerUpType::ExpandPaddle:
        paddle_.setWidth(cfg::kPaddleBoostWidth);
        paddleBoostTimer_ = cfg::kPaddleBoostTime;
        setStatus("PADDLE EXTENDED +" + std::to_string(static_cast<int>(cfg::kPaddleBoostTime)) + "s");
        break;

    case PowerUpType::MultiBall:
        splitBalls();
        setStatus("MULTI BALL");
        break;
    }
}

void Game::splitBalls() {
    const std::size_t currentCount = balls_.size();
    std::vector<Ball> extra;
    extra.reserve(currentCount * 2);

    const std::size_t limit = static_cast<std::size_t>(cfg::kMaxBalls);
    const float offsets[2] = {-30.f, 30.f};

    for (std::size_t i = 0; i < currentCount; ++i) {
        if (balls_.size() + extra.size() >= limit) {
            break;
        }

        const Ball& source = balls_[i];
        const sf::Vector2f velocity = source.getVelocity();
        float speed = source.getSpeed();
        float baseAngle = -90.f * kDegToRad;
        if (speed > 1.f) {
            baseAngle = std::atan2(velocity.y, velocity.x);
        } else {
            speed = cfg::kBallSpeed;
        }

        for (float offsetDeg : offsets) {
            if (balls_.size() + extra.size() >= limit) {
                break;
            }
            Ball clone = source;
            // 稍微错开出生点，避免两颗球完全重叠
            clone.setPosition(source.getPosition() + sf::Vector2f(offsetDeg > 0.f ? 2.f : -2.f, 0.f));
            clone.aim(baseAngle + offsetDeg * kDegToRad, speed);
            extra.push_back(clone);
        }
    }

    balls_.insert(balls_.end(), extra.begin(), extra.end());
}

void Game::setStatus(std::string text) {
    statusText_ = std::move(text);
    statusTimer_ = 2.2f;
}

// ============================================================
// 绘制
// ============================================================

void Game::render() {
    window_.clear(sf::Color(11, 14, 22));

    drawBackground();

    for (const Brick& brick : bricks_) {
        brick.draw(window_);
    }
    for (const PowerUp& powerUp : powerUps_) {
        powerUp.draw(window_);
    }
    paddle_.draw(window_);
    for (const Ball& ball : balls_) {
        ball.draw(window_);
    }

    drawHud();
    drawOverlay();

    window_.display();
}

void Game::drawBackground() {
    // 场地底板
    sf::RectangleShape field(sf::Vector2f(cfg::kFieldRight - cfg::kFieldLeft,
                                          cfg::kFieldBottom - cfg::kFieldTop));
    field.setPosition(cfg::kFieldLeft, cfg::kFieldTop);
    field.setFillColor(sf::Color(17, 21, 33));
    field.setOutlineThickness(2.f);
    field.setOutlineColor(sf::Color(44, 54, 82));
    window_.draw(field);

    // 底部危险带：提示球从这里掉下去会扣命
    sf::RectangleShape danger(sf::Vector2f(cfg::kFieldRight - cfg::kFieldLeft, 4.f));
    danger.setPosition(cfg::kFieldLeft, cfg::kFieldBottom - 4.f);
    danger.setFillColor(sf::Color(126, 44, 66));
    window_.draw(danger);

    // 点阵背景：只计算一次，之后每帧复用
    static const std::vector<sf::Vector2f> dots = [] {
        std::vector<sf::Vector2f> points;
        for (float y = cfg::kFieldTop + 36.f; y < cfg::kFieldBottom - 26.f; y += 46.f) {
            for (float x = cfg::kFieldLeft + 36.f; x < cfg::kFieldRight - 24.f; x += 46.f) {
                points.emplace_back(x, y);
            }
        }
        return points;
    }();

    sf::CircleShape dot(1.6f);
    dot.setFillColor(sf::Color(255, 255, 255, 14));
    for (const sf::Vector2f& position : dots) {
        dot.setPosition(position);
        window_.draw(dot);
    }
}

void Game::drawHud() {
    const float width = static_cast<float>(cfg::kWindowWidth);

    sf::RectangleShape bar(sf::Vector2f(width, cfg::kHudHeight));
    bar.setFillColor(sf::Color(18, 23, 36));
    window_.draw(bar);

    sf::RectangleShape divider(sf::Vector2f(width, 2.f));
    divider.setPosition(0.f, cfg::kHudHeight - 2.f);
    divider.setFillColor(sf::Color(48, 60, 92));
    window_.draw(divider);

    drawText("SCORE  " + std::to_string(score_), 20, sf::Vector2f(26.f, 15.f), sf::Color(232, 238, 255));
    drawText("LEVEL  " + std::to_string(level_) + " / " + std::to_string(cfg::kLevelCount), 20,
             sf::Vector2f(width * 0.5f, 15.f), sf::Color(138, 212, 255), true);

    // 生命：小球图标（纯图形，即使没有字体也看得懂）
    const float iconRadius = 8.f;
    const float startX = cfg::kFieldRight - iconRadius - 2.f;
    for (int i = 0; i < lives_; ++i) {
        sf::CircleShape life(iconRadius);
        life.setOrigin(iconRadius, iconRadius);
        life.setPosition(startX - static_cast<float>(i) * (iconRadius * 2.f + 9.f), cfg::kHudHeight * 0.5f);
        life.setFillColor(sf::Color(120, 218, 255));
        life.setOutlineThickness(-2.f);
        life.setOutlineColor(sf::Color(255, 255, 255, 70));
        window_.draw(life);
    }
    drawText("LIVES", 15, sf::Vector2f(cfg::kFieldRight - 124.f, 18.f), sf::Color(118, 132, 164));

    // 加长效果倒计时
    if (paddleBoostTimer_ > 0.f) {
        const int seconds = static_cast<int>(std::ceil(paddleBoostTimer_));
        drawText("BOOST  " + std::to_string(seconds) + "s", 16,
                 sf::Vector2f(cfg::kFieldRight - 262.f, 19.f), sf::Color(110, 236, 176));
    }

    // 接到道具时的短提示
    if (!statusText_.empty() && statusTimer_ > 0.f) {
        drawText(statusText_, 18, sf::Vector2f(cfg::kFieldLeft + 10.f, cfg::kFieldBottom - 32.f),
                 sf::Color(255, 224, 130));
    }
}

void Game::drawOverlay() {
    const float centerX = static_cast<float>(cfg::kWindowWidth) * 0.5f;
    const float centerY = (cfg::kFieldTop + cfg::kFieldBottom) * 0.5f;

    if (state_ == State::Ready) {
        // 待发射：只在挡板上方给提示，不遮挡场地
        drawText("PRESS SPACE TO LAUNCH", 18, sf::Vector2f(centerX, cfg::kPaddleY - 76.f),
                 sf::Color(156, 186, 226, 215), true);
        drawText("A / D  or  < - >   move        P  pause        R  restart", 15,
                 sf::Vector2f(centerX, cfg::kPaddleY - 50.f), sf::Color(110, 126, 156, 190), true);
        return;
    }

    if (state_ == State::Playing) {
        return;
    }

    // 半透明遮罩
    sf::RectangleShape veil(sf::Vector2f(cfg::kFieldRight - cfg::kFieldLeft,
                                         cfg::kFieldBottom - cfg::kFieldTop));
    veil.setPosition(cfg::kFieldLeft, cfg::kFieldTop);
    veil.setFillColor(sf::Color(8, 11, 18, 205));
    window_.draw(veil);

    switch (state_) {
    case State::Paused:
        drawText("PAUSED", 52, sf::Vector2f(centerX, centerY - 46.f), sf::Color(160, 220, 255), true);
        drawText("press  P  to resume", 20, sf::Vector2f(centerX, centerY + 26.f),
                 sf::Color(196, 208, 234), true);
        break;

    case State::LevelClear:
        drawText("LEVEL " + std::to_string(level_) + " CLEARED", 44,
                 sf::Vector2f(centerX, centerY - 56.f), sf::Color(120, 240, 180), true);
        drawText("score  " + std::to_string(score_), 22, sf::Vector2f(centerX, centerY + 4.f),
                 sf::Color(214, 228, 250), true);
        drawText("press SPACE for level " + std::to_string(level_ + 1), 19,
                 sf::Vector2f(centerX, centerY + 52.f), sf::Color(176, 196, 232), true);
        break;

    case State::GameOver:
        drawText("GAME OVER", 56, sf::Vector2f(centerX, centerY - 66.f), sf::Color(255, 108, 128), true);
        drawText("score  " + std::to_string(score_), 24, sf::Vector2f(centerX, centerY + 2.f),
                 sf::Color(214, 228, 250), true);
        drawText("press SPACE to play again", 19, sf::Vector2f(centerX, centerY + 54.f),
                 sf::Color(176, 196, 232), true);
        break;

    case State::Victory:
        drawText("ALL LEVELS CLEARED", 46, sf::Vector2f(centerX, centerY - 66.f),
                 sf::Color(255, 226, 120), true);
        drawText("final score  " + std::to_string(score_), 24, sf::Vector2f(centerX, centerY + 2.f),
                 sf::Color(214, 228, 250), true);
        drawText("press SPACE to play again", 19, sf::Vector2f(centerX, centerY + 54.f),
                 sf::Color(176, 196, 232), true);
        break;

    default:
        break;
    }
}

void Game::drawText(const std::string& text, unsigned size, sf::Vector2f position,
                    sf::Color color, bool centered) {
    if (!fontLoaded_ || text.empty()) {
        return;
    }

    sf::Text label;
    label.setFont(font_);
    label.setString(text);
    label.setCharacterSize(size);
    label.setFillColor(color);

    if (centered) {
        const sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
    }
    label.setPosition(position);
    window_.draw(label);
}

// ============================================================
// 工具
// ============================================================

bool Game::loadFont() {
    for (const char* path : kFontCandidates) {
        std::ifstream file(path, std::ios::binary);
        if (!file.good()) {
            continue;  // 先判断文件是否存在，避免 SFML 对每个失败路径都打印错误
        }
        file.close();

        if (font_.loadFromFile(path)) {
            fontLoaded_ = true;
            return true;
        }
    }

    std::cerr << "[Breakout] No system font found: text HUD disabled, gameplay unaffected." << std::endl;
    return false;
}

sf::Vector2f Game::ballRestPosition() const {
    return sf::Vector2f(paddle_.getCenter().x, paddle_.getTop() - cfg::kBallRadius - 1.f);
}
