#include "Brick.h"

#include <algorithm>

namespace {

// 按耐久决定配色，让玩家一眼看出这块要打几下
sf::Color baseColor(int maxHitPoints) {
    switch (maxHitPoints) {
    case 3:  return sf::Color(196, 118, 255);  // 紫：重装砖
    case 2:  return sf::Color(255, 172, 76);   // 橙：加固砖
    default: return sf::Color(92, 166, 255);   // 蓝：普通砖
    }
}

sf::Uint8 shade(sf::Uint8 channel, float scale) {
    const float value = static_cast<float>(channel) * scale;
    return static_cast<sf::Uint8>(std::clamp(value, 0.f, 255.f));
}

}  // namespace

Brick::Brick(sf::Vector2f position, sf::Vector2f size, int hitPoints)
    : shape_(size),
      hitPoints_(std::max(1, hitPoints)),
      maxHitPoints_(std::max(1, hitPoints)),
      alive_(true) {
    shape_.setPosition(position);
    shape_.setOutlineThickness(-2.f);
    shape_.setOutlineColor(sf::Color(255, 255, 255, 55));
    refreshColor();
}

void Brick::refreshColor() {
    const sf::Color base = baseColor(maxHitPoints_);
    // 每损失一点耐久就压暗一档，破损状态肉眼可辨
    const float ratio = static_cast<float>(hitPoints_) / static_cast<float>(maxHitPoints_);
    const float scale = 0.62f + 0.38f * ratio;
    shape_.setFillColor(sf::Color(shade(base.r, scale), shade(base.g, scale), shade(base.b, scale)));
}

bool Brick::damage() {
    if (!alive_) {
        return false;
    }
    --hitPoints_;
    if (hitPoints_ <= 0) {
        alive_ = false;
        return true;
    }
    refreshColor();
    return false;
}

sf::FloatRect Brick::getBounds() const {
    const sf::Vector2f position = shape_.getPosition();
    const sf::Vector2f size = shape_.getSize();
    return sf::FloatRect(position.x, position.y, size.x, size.y);
}

sf::Vector2f Brick::getCenter() const {
    const sf::Vector2f position = shape_.getPosition();
    const sf::Vector2f size = shape_.getSize();
    return sf::Vector2f(position.x + size.x * 0.5f, position.y + size.y * 0.5f);
}

void Brick::draw(sf::RenderWindow& window) const {
    window.draw(shape_);

    const sf::FloatRect bounds = getBounds();

    // 顶部高光
    sf::RectangleShape shine(sf::Vector2f(bounds.width - 8.f, 4.f));
    shine.setPosition(bounds.left + 4.f, bounds.top + 4.f);
    shine.setFillColor(sf::Color(255, 255, 255, 45));
    window.draw(shine);

    // 右下角的小方点表示剩余耐久（n-1 个点）
    for (int i = 1; i < hitPoints_; ++i) {
        sf::RectangleShape pip(sf::Vector2f(5.f, 5.f));
        pip.setPosition(bounds.left + 7.f + static_cast<float>(i - 1) * 8.f, bounds.top + bounds.height - 9.f);
        pip.setFillColor(sf::Color(255, 255, 255, 150));
        window.draw(pip);
    }
}
