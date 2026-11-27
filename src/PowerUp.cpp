#include "PowerUp.h"

namespace {
constexpr float kFallSpeed = 175.f;
}

PowerUp::PowerUp(PowerUpType type, sf::Vector2f center)
    : type_(type),
      body_(sf::Vector2f(kSize, kSize)),
      speed_(kFallSpeed) {
    body_.setOrigin(kSize * 0.5f, kSize * 0.5f);
    body_.setPosition(center);
    body_.setFillColor(type_ == PowerUpType::ExpandPaddle ? sf::Color(46, 178, 132)
                                                          : sf::Color(198, 78, 168));
    body_.setOutlineThickness(2.f);
    body_.setOutlineColor(sf::Color(255, 255, 255, 170));
}

void PowerUp::update(float dt) {
    body_.move(0.f, speed_ * dt);
}

sf::FloatRect PowerUp::getBounds() const {
    const sf::Vector2f center = body_.getPosition();
    return sf::FloatRect(center.x - kSize * 0.5f, center.y - kSize * 0.5f, kSize, kSize);
}

bool PowerUp::isCaughtBy(const sf::FloatRect& paddleBounds) const {
    return active_ && getBounds().intersects(paddleBounds);
}

bool PowerUp::isBelow(float bottom) const {
    return body_.getPosition().y - kSize * 0.5f > bottom;
}

void PowerUp::draw(sf::RenderWindow& window) const {
    window.draw(body_);

    const sf::Vector2f center = body_.getPosition();
    const sf::Color icon(255, 255, 255, 235);

    if (type_ == PowerUpType::ExpandPaddle) {
        // 图标：一根被拉长的横条 + 左右两个箭头，表示"挡板变长"
        sf::RectangleShape bar(sf::Vector2f(15.f, 4.f));
        bar.setOrigin(7.5f, 2.f);
        bar.setPosition(center);
        bar.setFillColor(icon);
        window.draw(bar);

        for (int side = -1; side <= 1; side += 2) {
            sf::ConvexShape arrow(3);
            const float tipX = center.x + static_cast<float>(side) * 10.f;
            const float baseX = center.x + static_cast<float>(side) * 6.f;
            arrow.setPoint(0, sf::Vector2f(tipX, center.y));
            arrow.setPoint(1, sf::Vector2f(baseX, center.y - 5.f));
            arrow.setPoint(2, sf::Vector2f(baseX, center.y + 5.f));
            arrow.setFillColor(icon);
            window.draw(arrow);
        }
    } else {
        // 图标：三个小球，表示"分裂成多个球"
        const sf::Vector2f offsets[3] = {
            sf::Vector2f(-7.f, 3.f),
            sf::Vector2f(0.f, -4.f),
            sf::Vector2f(7.f, 3.f)
        };
        for (const sf::Vector2f& offset : offsets) {
            sf::CircleShape dot(3.f);
            dot.setOrigin(3.f, 3.f);
            dot.setPosition(center + offset);
            dot.setFillColor(icon);
            window.draw(dot);
        }
    }
}
