#pragma once

#include <SFML/Graphics.hpp>

// ============================================================
// Paddle：底部挡板
// 负责左右移动、限制在场地内、以及"加长"效果的尺寸切换。
// 速度方向由 Game 根据按键计算后传入，Paddle 本身不读取输入。
// ============================================================
class Paddle {
public:
    Paddle(float centerX, float y, float fieldLeft, float fieldRight);

    // direction: -1 向左，+1 向右，0 静止
    void update(float dt, float direction);
    void draw(sf::RenderWindow& window) const;

    // ---- 几何 ----
    sf::FloatRect getBounds() const;
    sf::Vector2f getCenter() const { return shape_.getPosition(); }
    float getWidth() const { return shape_.getSize().x; }
    float getBaseWidth() const { return baseWidth_; }
    float getTop() const { return shape_.getPosition().y - shape_.getSize().y * 0.5f; }

    // ---- 尺寸 ----
    void setWidth(float width);    // 以中心为基准改变宽度（用于加长道具）
    void resetWidth() { setWidth(baseWidth_); }
    bool isExtended() const { return getWidth() > baseWidth_ + 0.5f; }

    // 关卡开始时把挡板放回场地中央
    void centerAt(float x);

private:
    void clampToField();
    void refreshColor();

    sf::RectangleShape shape_;
    float speed_;        // 像素 / 秒
    float baseWidth_;    // 原始宽度，加长道具结束后恢复
    float fieldLeft_;
    float fieldRight_;
};
