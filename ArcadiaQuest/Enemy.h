#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>

enum class EnemyType { SLIME, SKELETON, SPIDER, MAGE, DRAGON };

struct Projectile {
    sf::Vector2f pos;
    sf::Vector2f vel;
    float radius;
    int dmg;
    sf::CircleShape shape;

    Projectile(sf::Vector2f start, sf::Vector2f target, float speed, int damage)
        : pos(start), dmg(damage) {
        sf::Vector2f dir = target - start;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        vel = (len > 1e-3f) ? dir / len * speed : sf::Vector2f(0, 0);
        radius = 6.f;
        shape.setRadius(radius);
        shape.setOrigin(radius, radius);
        shape.setFillColor(sf::Color::Cyan);
        shape.setPosition(pos);
    }

    void update(float dt) {
        pos += vel * dt;
        shape.setPosition(pos);
    }

    bool collidesWith(sf::Vector2f playerPos, float playerRadius) {
        float dx = pos.x - playerPos.x;
        float dy = pos.y - playerPos.y;
        float d2 = dx * dx + dy * dy;
        float rSum = radius + playerRadius;
        return d2 < rSum * rSum;
    }

    void draw(sf::RenderWindow& window) {
        window.draw(shape);
    }
};

class Enemy {
public:
    EnemyType type;
    sf::Vector2f pos;
    float radius;
    int hp;
    int xpValue;
    bool flash = false;
    float flashTimer = 0.f;

    enum class DragonAttackMode { NONE, CLAWS, PROJECTILES };
    DragonAttackMode dragonAttackMode = DragonAttackMode::NONE;

    std::vector<Projectile> projectiles;

    float speed;
    float attackTimer = 0.f;
    float attackCooldown;

    bool leftClawDown = false;
    bool rightClawDown = false;
    sf::FloatRect leftClawRect;
    sf::FloatRect rightClawRect;
    

    std::vector<sf::FloatRect> getActiveClawHitboxes() const {
        std::vector<sf::FloatRect> claws;
        if (leftClawDown) claws.push_back(leftClawRect);
        if (rightClawDown) claws.push_back(rightClawRect);
        return claws;
    }

    Enemy(EnemyType t, sf::Vector2f position);

    void update(float dt, sf::Vector2f playerPos);
    void draw(sf::RenderWindow& window);



    static bool circleIntersectsRect(sf::Vector2f cPos, float cRad, sf::FloatRect rect);

private:
    bool isRanged() const;
    void moveTowardPlayer(float dt, sf::Vector2f playerPos);
};