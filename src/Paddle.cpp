#include "Paddle.h"

#include <algorithm>

namespace {
constexpr float kHeight = 15.f;        // 挡板厚度
constexpr float kSpeed = 620.f;        // 挡板移动速度（像素 / 秒）
constexpr float kBaseWidth = 110.f;    // 初始宽度
constexpr float kMinWidth = 70.f;
constexpr float kMaxWidth = 260.f;

const sf::Color kNormalColor(74, 196, 240);
const sf::Color kBoostColor(104, 232, 168);
}

Paddle::Paddle(float centerX, float y, float fieldLeft, float fieldRight)
    : shape_(sf::Vector2f(kBaseWidth, kHeight)),
      speed_(kSpeed),
      baseWidth_(kBaseWidth),
      fieldLeft_(fieldLeft),
      fieldRight_(fieldRight) {
    shape_.setOrigin(kBaseWidth * 0.5f, kHeight * 0.5f);  // 原点在中心，位置即中心点
    shape_.setPosition(centerX, y);
    shape_.setOutlineThickness(-2.f);
    shape_.setOutlineColor(sf::Color(255, 255, 255, 70));
    refreshColor();
}

void Paddle::update(float dt, float direction) {
    if (direction == 0.f) {
        return;
    }
    shape_.move(direction * speed_ * dt, 0.f);
    clampToField();
}

void Paddle::setWidth(float width) {
    const float clamped = std::clamp(width, kMinWidth, kMaxWidth);
    const sf::Vector2f center = shape_.getPosition();

    shape_.setSize(sf::Vector2f(clamped, kHeight));
    shape_.setOrigin(clamped * 0.5f, kHeight * 0.5f);  // 原点跟着新宽度走，保持中心不动
    shape_.setPosition(center);

    clampToField();
    refreshColor();
}

void Paddle::centerAt(float x) {
    shape_.setPosition(x, shape_.getPosition().y);
    clampToField();
}

void Paddle::clampToField() {
    const float half = shape_.getSize().x * 0.5f;
    float x = shape_.getPosition().x;
    if (x - half < fieldLeft_) {
        x = fieldLeft_ + half;
    }
    if (x + half > fieldRight_) {
        x = fieldRight_ - half;
    }
    shape_.setPosition(x, shape_.getPosition().y);
}

void Paddle::refreshColor() {
    shape_.setFillColor(isExtended() ? kBoostColor : kNormalColor);
}

sf::FloatRect Paddle::getBounds() const {
    const sf::Vector2f size = shape_.getSize();
    const sf::Vector2f center = shape_.getPosition();
    return sf::FloatRect(center.x - size.x * 0.5f, center.y - size.y * 0.5f, size.x, size.y);
}

void Paddle::draw(sf::RenderWindow& window) const {
    window.draw(shape_);

    const sf::FloatRect bounds = getBounds();

    // 顶部高光
    sf::RectangleShape shine(sf::Vector2f(bounds.width - 10.f, 4.f));
    shine.setPosition(bounds.left + 5.f, bounds.top + 3.f);
    shine.setFillColor(sf::Color(255, 255, 255, 85));
    window.draw(shine);

    // 中心刻度：方便玩家判断"打中正中间"会垂直弹起
    sf::RectangleShape tick(sf::Vector2f(2.f, bounds.height - 5.f));
    tick.setPosition(bounds.left + bounds.width * 0.5f - 1.f, bounds.top + 2.5f);
    tick.setFillColor(sf::Color(18, 42, 62, 130));
    window.draw(tick);
}
