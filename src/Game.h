#pragma once

#include <SFML/Graphics.hpp>

#include <random>
#include <string>
#include <vector>

#include "Ball.h"
#include "Brick.h"
#include "Paddle.h"
#include "PowerUp.h"

// ============================================================
// 全局配置：窗口尺寸、场地边界、砖块网格、关卡数量等
// 集中放在这里，改数值就能调整难度与手感
// ============================================================
namespace cfg {

constexpr unsigned kWindowWidth = 900;
constexpr unsigned kWindowHeight = 700;

constexpr float kHudHeight = 56.f;                                        // 顶部信息栏高度
constexpr float kFieldLeft = 20.f;                                        // 场地左右边界（球在此反弹）
constexpr float kFieldRight = static_cast<float>(kWindowWidth) - 20.f;
constexpr float kFieldTop = 64.f;                                         // 场地顶边界，球在上方反弹
constexpr float kFieldBottom = static_cast<float>(kWindowHeight);         // 底边界，球越过即出界

constexpr float kPaddleY = 630.f;                                         // 挡板中心 y

constexpr int kGridRows = 6;                                              // 砖块网格行数
constexpr int kGridCols = 10;                                             // 砖块网格列数
constexpr float kBrickWidth = 76.f;
constexpr float kBrickHeight = 26.f;
constexpr float kBrickGapX = 6.f;
constexpr float kBrickGapY = 8.f;
constexpr float kBrickTop = 96.f;
// 整片砖块水平居中
constexpr float kBrickOriginX =
    (static_cast<float>(kWindowWidth) - (kGridCols * kBrickWidth + (kGridCols - 1) * kBrickGapX)) * 0.5f;

constexpr float kBallRadius = 8.f;
constexpr float kBallSpeed = 340.f;          // 初始球速（像素 / 秒）
constexpr float kBallSpeedMax = 760.f;       // 球速上限，防止越来越快导致穿透
constexpr float kBallSpeedPerLevel = 22.f;   // 每关基础球速增量

constexpr float kPaddleBoostWidth = 186.f;   // 加长道具生效时的宽度（基础宽度见 Paddle.cpp）
constexpr float kPaddleBoostTime = 12.f;     // 加长持续时间（秒）

constexpr float kPowerUpChance = 0.22f;      // 砖块被击碎时掉落道具的概率
constexpr float kMaxBounceAngleDeg = 60.f;   // 撞挡板边缘时的最大偏转角
constexpr int kMaxBalls = 12;                // 多球数量上限
constexpr int kStartLives = 3;
constexpr int kLevelCount = 3;

}  // namespace cfg

// ============================================================
// Game：游戏主控
// 持有窗口、实体容器与状态机，负责事件、固定步长更新、碰撞与渲染。
// ============================================================
class Game {
public:
    Game();
    void run();  // 进入主循环，直到窗口关闭

private:
    // 游戏状态机
    enum class State {
        Ready,       // 球贴在挡板上待发射
        Playing,     // 正常进行
        Paused,      // 暂停
        LevelClear,  // 本关砖块清空
        GameOver,    // 生命耗尽
        Victory      // 三关全部通过
    };

    // ---- 主循环 ----
    void processEvents();
    void update(float dt);
    void render();

    // ---- 流程控制 ----
    void restartGame();
    void startLevel(int level);
    void nextLevel();
    void respawnBall();
    void launchBall();
    void loseLife();

    // ---- 逐帧更新 ----
    void updatePaddle(float dt);
    void updatePaddleBoost(float dt);
    void updateBalls(float dt);
    void updatePowerUps(float dt);
    void updateStatus(float dt);

    // ---- 碰撞处理 ----
    void handleWallCollision(Ball& ball);
    void handlePaddleCollision(Ball& ball);
    void handleBrickCollision(Ball& ball);

    // ---- 道具 ----
    void maybeDropPowerUp(const Brick& brick);
    void applyPowerUp(PowerUpType type);
    void splitBalls();
    void setStatus(std::string text);

    // ---- 绘制 ----
    void drawBackground();
    void drawHud();
    void drawOverlay();
    void drawText(const std::string& text, unsigned size, sf::Vector2f position,
                  sf::Color color, bool centered = false);

    // ---- 工具 ----
    bool loadFont();
    bool isCleared() const { return bricks_.empty(); }
    sf::Vector2f ballRestPosition() const;

    // ---- 成员 ----
    sf::RenderWindow window_;
    sf::Font font_;
    bool fontLoaded_ = false;  // 找不到系统字体时降级为"无文字"模式

    State state_ = State::Ready;
    Paddle paddle_;
    std::vector<Ball> balls_;
    std::vector<Brick> bricks_;
    std::vector<PowerUp> powerUps_;

    int score_ = 0;
    int lives_ = cfg::kStartLives;
    int level_ = 1;

    float paddleBoostTimer_ = 0.f;  // > 0 表示加长效果生效中
    std::string statusText_;        // 接到道具时的短提示
    float statusTimer_ = 0.f;

    std::mt19937 rng_;
};
