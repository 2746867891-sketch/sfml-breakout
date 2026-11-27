#pragma once

#include <SFML/Graphics.hpp>

// ============================================================
// Brick：单块砖
// 用"耐久值"表达强度：1 = 一击碎，2 = 两击，3 = 三击。
// 被击碎后不再拥有碰撞体积（isAlive() == false），
// 由 Game 在帧内统一从 vector 中移除。
// ============================================================
class Brick {
public:
    Brick(sf::Vector2f position, sf::Vector2f size, int hitPoints);

    sf::FloatRect getBounds() const;
    sf::Vector2f getCenter() const;

    bool isAlive() const { return alive_; }
    int getHitPoints() const { return hitPoints_; }
    int getMaxHitPoints() const { return maxHitPoints_; }
    // 分数与耐久相关：耐久越高越难打，得分越多
    int getScoreValue() const { return 10 * maxHitPoints_; }

    // 承受一次撞击；返回 true 表示这一击把砖打碎了
    bool damage();

    void draw(sf::RenderWindow& window) const;

private:
    void refreshColor();

    sf::RectangleShape shape_;
    int hitPoints_;
    int maxHitPoints_;
    bool alive_;
};
