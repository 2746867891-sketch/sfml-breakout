#pragma once

#include <SFML/Graphics.hpp>

// 道具类型：加长挡板 / 分裂多球
enum class PowerUpType {
    ExpandPaddle,
    MultiBall
};

// ============================================================
// PowerUp：从被击碎的砖块处落下的小方块
// 只负责下落、绘制与"是否被接住"的判定。
// 真正生效的逻辑在 Game::applyPowerUp 中，方便统一管理计时与上限。
// ============================================================
class PowerUp {
public:
    PowerUp(PowerUpType type, sf::Vector2f center);

    void update(float dt);
    void draw(sf::RenderWindow& window) const;

    PowerUpType getType() const { return type_; }
    bool isActive() const { return active_; }
    void consume() { active_ = false; }  // 被接住后立即失效

    sf::FloatRect getBounds() const;
    bool isCaughtBy(const sf::FloatRect& paddleBounds) const;
    bool isBelow(float bottom) const;

private:
    static constexpr float kSize = 26.f;  // 道具方块边长

    PowerUpType type_;
    sf::RectangleShape body_;
    float speed_;            // 下落速度（像素 / 秒）
    bool active_ = true;
};
