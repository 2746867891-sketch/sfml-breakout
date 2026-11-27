#include "Ball.h"

#include <cmath>

Ball::Ball(sf::Vector2f position, float radius)
    : shape_(radius) {
    shape_.setOrigin(radius, radius);  // 原点搬到圆心，position 即球心
    shape_.setPosition(position);
    shape_.setFillColor(sf::Color(246, 249, 255));
    // 负的描边厚度表示内描边，不会撑大图形，也不影响碰撞尺寸
    shape_.setOutlineThickness(-2.f);
    shape_.setOutlineColor(sf::Color(110, 176, 255, 140));
}

float Ball::getSpeed() const {
    return std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y);
}

void Ball::aim(float radians, float speed) {
    velocity_ = sf::Vector2f(std::cos(radians) * speed, std::sin(radians) * speed);
}

sf::FloatRect Ball::getBounds() const {
    const sf::Vector2f center = shape_.getPosition();
    const float r = shape_.getRadius();
    return sf::FloatRect(center.x - r, center.y - r, r * 2.f, r * 2.f);
}

void Ball::update(float dt) {
    shape_.move(velocity_ * dt);
}

void Ball::draw(sf::RenderWindow& window) const {
    window.draw(shape_);

    // 左上角一点高光，让纯几何图形也有点立体感
    const float r = shape_.getRadius();
    sf::CircleShape shine(r * 0.32f);
    shine.setOrigin(shine.getRadius(), shine.getRadius());
    shine.setPosition(shape_.getPosition() + sf::Vector2f(-r * 0.3f, -r * 0.3f));
    shine.setFillColor(sf::Color(255, 255, 255, 150));
    window.draw(shine);
}
