#include "Enemy.h"
#include <random>
#include <ctime>
#include <cmath>

static std::mt19937 rng((unsigned)std::time(nullptr)); // local RNG

Enemy::Enemy(EnemyType t, sf::Vector2f position)
    : type(t), pos(position)
{
    switch (type) {
    case EnemyType::SLIME:
        radius = 20.f; hp = 15; speed = 60.f; xpValue = 10; attackCooldown = 0.f; break;
    case EnemyType::SKELETON:
        radius = 20.f; hp = 20; speed = 80.f; xpValue = 15; attackCooldown = 0.f; break;
    case EnemyType::SPIDER:
        radius = 15.f; hp = 10; speed = 120.f; xpValue = 12; attackCooldown = 0.f; break;
    case EnemyType::MAGE:
        radius = 22.f; hp = 25; speed = 50.f; xpValue = 25; attackCooldown = 1.5f; break;
    case EnemyType::DRAGON:
        radius = 35.f; hp = 200; speed = 30.f; xpValue = 100; attackCooldown = 2.5f; break;
    }
}

bool Enemy::isRanged() const {
    return type == EnemyType::MAGE || type == EnemyType::DRAGON;
}

void Enemy::moveTowardPlayer(float dt, sf::Vector2f playerPos) {
    sf::Vector2f dir = playerPos - pos;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len > 1e-3f) {
        dir /= len;
        pos += dir * speed * dt;
    }
}

bool Enemy::circleIntersectsRect(sf::Vector2f cPos, float cRad, sf::FloatRect rect) {
    float closestX = std::max(rect.left, std::min(cPos.x, rect.left + rect.width));
    float closestY = std::max(rect.top, std::min(cPos.y, rect.top + rect.height));
    float dx = cPos.x - closestX;
    float dy = cPos.y - closestY;
    return (dx * dx + dy * dy) < (cRad * cRad);
}

void Enemy::update(float dt, sf::Vector2f playerPos) {
    static std::mt19937 rng((unsigned)std::time(nullptr));

    // Movement for melee enemies
    if (!isRanged()) moveTowardPlayer(dt, playerPos);

    // Ranged attacks
    if (isRanged()) {
        attackTimer += dt;
        if (attackTimer >= attackCooldown) {
            attackTimer = 0.f;

            if (type == EnemyType::MAGE) {
                projectiles.emplace_back(pos, playerPos, 180.f, 1);
            }
            else if (type == EnemyType::DRAGON) {
                // Pick attack mode per cooldown
                dragonAttackMode = (std::uniform_int_distribution<int>(0, 1)(rng) == 0) ?
                    DragonAttackMode::CLAWS :
                    DragonAttackMode::PROJECTILES;

                if (dragonAttackMode == DragonAttackMode::PROJECTILES) {
                    // spawn 8-way projectiles
                    static float angleOffset = 0.f;
                    int numProj = 8;
                    float speed = 250.f;
                    int damage = 2;
                    for (int i = 0; i < numProj; i++) {
                        float angle = (i * 45.f + angleOffset) * 3.1415926f / 180.f;
                        sf::Vector2f target = pos + sf::Vector2f(std::cos(angle), std::sin(angle)) * 100.f;
                        projectiles.emplace_back(pos, target, speed, damage);
                    }
                    angleOffset += 15.f;
                }
                else if (dragonAttackMode == DragonAttackMode::CLAWS) {
                    int side = std::uniform_int_distribution<int>(0, 1)(rng);
                    if (side == 0) {
                        leftClawDown = true;
                        leftClawRect = sf::FloatRect(pos.x - 150.f, pos.y + 20.f, 150.f, 50.f);
                    }
                    else {
                        rightClawDown = true;
                        rightClawRect = sf::FloatRect(pos.x, pos.y + 20.f, 150.f, 50.f);
                    }
                }
            }
        }
    }

    // Update projectiles
    for (auto& p : projectiles) p.update(dt);

    // Flash timer
    if (flash) {
        flashTimer -= dt;
        if (flashTimer <= 0.f) flash = false;
    }

    // Reset claw down timers (claw stays down 0.5s)
    static float clawTimer = 0.f;
    if (leftClawDown || rightClawDown) {
        clawTimer += dt;
        if (clawTimer >= 0.5f) {
            leftClawDown = rightClawDown = false;
            clawTimer = 0.f;
        }
    }
}

void Enemy::draw(sf::RenderWindow& window) {
    // Draw the enemy itself
    sf::CircleShape shape(radius);
    shape.setOrigin(radius, radius);
    shape.setPosition(pos);
    shape.setFillColor(flash ? sf::Color::Red : sf::Color::Green);
    window.draw(shape);

    // Draw projectiles
    for (auto& p : projectiles) p.draw(window);

    // Draw dragon claws if they are down
    if (type == EnemyType::DRAGON) {
        if (leftClawDown) {
            sf::RectangleShape left(sf::Vector2f(leftClawRect.width, leftClawRect.height));
            left.setPosition(leftClawRect.left, leftClawRect.top);
            left.setFillColor(sf::Color(255, 100, 100, 180)); // red-ish for damageable
            window.draw(left);
        }
        if (rightClawDown) {
            sf::RectangleShape right(sf::Vector2f(rightClawRect.width, rightClawRect.height));
            right.setPosition(rightClawRect.left, rightClawRect.top);
            right.setFillColor(sf::Color(255, 100, 100, 180)); // red-ish for damageable
            window.draw(right);
        }
    }
}
