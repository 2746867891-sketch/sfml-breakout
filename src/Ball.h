#pragma once

#include <SFML/Graphics.hpp>

// ============================================================
// Ball：球
// 只负责保存自身的位置、速度，以及推进位移与绘制。
// 与墙壁 / 挡板 / 砖块的碰撞判定统一放在 Game 中处理，
// 这样反弹规则（尤其是挡板的角度反弹）只在一个地方实现。
// ============================================================
class Ball {
public:
    Ball(sf::Vector2f position, float radius = 8.f);

    // ---- 位置与速度 ----
    sf::Vector2f getPosition() const { return shape_.getPosition(); }
    void setPosition(sf::Vector2f position) { shape_.setPosition(position); }

    sf::Vector2f getVelocity() const { return velocity_; }
    void setVelocity(sf::Vector2f velocity) { velocity_ = velocity; }

    float getRadius() const { return shape_.getRadius(); }
    float getSpeed() const;

    // 以弧度设置方向（0 为 +x，-PI/2 为 -y 即正上方）与速度大小
    void aim(float radians, float speed);

    // 用 AABB 近似圆做碰撞检测：对打砖块这种轴对齐场景足够，且数值稳定
    sf::FloatRect getBounds() const;

    // 球整体掉出下边界即视为出界
    bool isOutOfField(float bottom) const { return shape_.getPosition().y - getRadius() > bottom; }

    void update(float dt);
    void draw(sf::RenderWindow& window) const;

private:
    sf::CircleShape shape_;            // 原点设在圆心，位置即球心
    sf::Vector2f velocity_{0.f, 0.f};  // 像素 / 秒
};
