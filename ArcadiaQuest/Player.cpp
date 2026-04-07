#include "Player.h"
#include <cmath>
#include <algorithm>

template<typename T>
T clamp(T val, T minVal, T maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

Player::Player()
{
    body.setSize({ 28.f, 36.f });
    body.setOrigin(body.getSize() / 2.f);
    body.setFillColor(sf::Color(200, 200, 60));
    body.setPosition(400.f, 300.f); // starting centered in room space
    speed = 180.f;

    swordArc.setSize({ 44.f, 18.f });
    swordArc.setOrigin(6.f, swordArc.getSize().y / 2.f);
    swordArc.setFillColor(sf::Color(255, 220, 150, 180));
}

void Player::update(sf::Time delta)
{
    float dt = delta.asSeconds();

    // Dash key check (space, rising edge)
    static bool spacePrev = false;
    bool spaceNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
    if (spaceNow && !spacePrev && dashCooldownTimer <= 0.f && !dashing) {
        dashDir = lastMoveDir;
        if (std::abs(dashDir.x) < 1e-3f && std::abs(dashDir.y) < 1e-3f) dashDir = { 1.f,0.f };
        dashing = true; dashTimer = 0.f; invulnerable = true;
    }
    spacePrev = spaceNow;

    // Update invulnerability timer
    if (invulnTimer > 0.f) {
        invulnTimer -= dt;
        if (invulnTimer <= 0.f) {
            invulnTimer = 0.f;
            invulnerable = false;
            body.setFillColor(sf::Color(200, 200, 60));
        }
    }

    // Update cooldown timers
    dashCooldownTimer = std::max(0.f, dashCooldownTimer - dt);
    attackCooldownTimer = std::max(0.f, attackCooldownTimer - dt);

    // Dash movement
    if (dashing) {
        dashTimer += dt;
        body.move(dashDir * speed * dashSpeedMultiplier * dt);
        if (dashTimer >= dashDuration) {
            dashing = false;
            dashTimer = 0.f;
            dashCooldownTimer = dashCooldown;
            invulnerable = false;
        }
        return; // skip normal movement while dashing
    }

    // Normal movement
    sf::Vector2f move(0.f, 0.f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) move.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) move.y += 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) move.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) move.x += 1.f;
    float len = std::sqrt(move.x * move.x + move.y * move.y);
    if (len > 1e-5f) { move /= len; lastMoveDir = move; body.move(move * speed * dt); }

    sf::Vector2f pos = body.getPosition();
    pos.x = clamp(pos.x, 0.f + body.getSize().x / 2.f, 800.f - body.getSize().x / 2.f);
    pos.y = clamp(pos.y, 0.f + body.getSize().y / 2.f, 600.f - body.getSize().y / 2.f);
    body.setPosition(pos);

    // Attack timing
    if (attacking) {
        attackTimer += dt;
        sf::Vector2f dir = attackTarget - body.getPosition();
        float llen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (llen < 1e-3f) dir = lastMoveDir; else dir /= llen;
        sf::Vector2f arcPos = body.getPosition() + dir * 36.f;
        float angle = std::atan2(dir.y, dir.x) * 180.f / 3.14159265f;
        swordArc.setPosition(arcPos); swordArc.setRotation(angle);
        switch (power)
        {
        case PowerType::FIRE:
            swordArc.setFillColor(sf::Color(255, 100, 50, 180));
            break;
        case PowerType::ICE:
            swordArc.setFillColor(sf::Color(50, 150, 255, 180));
            break;
        case PowerType::LIGHTNING:
            swordArc.setFillColor(sf::Color(255, 255, 50, 180));
            break;
        default:
            swordArc.setFillColor(sf::Color(255, 220, 150, 180));
            break;
        }
        attackHitbox = swordArc.getGlobalBounds();
        if (attackTimer >= attackDuration) {
            attacking = false; attackTimer = 0.f; attackCooldownTimer = attackCooldown;
        }
    }
}

void Player::updateTimers(float seconds)
{
    if (invulnTimer > 0.f) {
        invulnTimer = std::max(0.f, invulnTimer - seconds);
        if (invulnTimer == 0.f) { invulnerable = false; body.setFillColor(sf::Color(200, 200, 60)); }
    }
    dashCooldownTimer = std::max(0.f, dashCooldownTimer - seconds);
    attackCooldownTimer = std::max(0.f, attackCooldownTimer - seconds);
    if (dashing) {
        dashTimer += seconds;
        if (dashTimer >= dashDuration) { dashing = false; dashTimer = 0.f; dashCooldownTimer = dashCooldown; invulnerable = false; }
    }
    if (attacking) {
        attackTimer += seconds;
        if (attackTimer >= attackDuration) { attacking = false; attackTimer = 0.f; attackCooldownTimer = attackCooldown; }
    }
}

void Player::draw(sf::RenderWindow& window)
{
    window.draw(body);
    if (attacking) window.draw(swordArc);
    if (invulnerable) body.setFillColor(sf::Color(180, 180, 255));
}

void Player::tryAttack(const sf::Vector2f& worldMouse)
{
    if (attackCooldownTimer > 0.f || attacking) return;
    attacking = true; attackTimer = 0.f; attackTarget = worldMouse;
    sf::Vector2f dir = attackTarget - body.getPosition();
    float llen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (llen < 1e-3f) dir = lastMoveDir; else dir /= llen;
    sf::Vector2f arcPos = body.getPosition() + dir * 36.f;
    float angle = std::atan2(dir.y, dir.x) * 180.f / 3.14159265f;
    swordArc.setPosition(arcPos); swordArc.setRotation(angle);
    attackHitbox = swordArc.getGlobalBounds();
}

void Player::resetPosition()
{
    body.setPosition(400.f, 300.f);
    dashing = false; dashTimer = 0.f; dashCooldownTimer = 0.f;
    attacking = false; attackTimer = 0.f;
    invulnerable = false; invulnTimer = 0.f;
}

// Accessors
sf::Vector2f Player::getWorldPosition() const { return body.getPosition(); }
sf::Vector2f Player::getCameraCenterOffset() const { return body.getPosition(); }
bool Player::isInvulnerable() const { return invulnerable; }
void Player::hitInvulnerability() { invulnerable = true; invulnTimer = invulnDurationAfterHit; body.setFillColor(sf::Color(255, 150, 150)); }
bool Player::isAttacking() const { return attacking; }
sf::FloatRect Player::getAttackHitbox() const { return attackHitbox; }
float Player::collisionRadius() const { return std::max(body.getSize().x, body.getSize().y) * 0.45f; }
int Player::attackDamage() const { return attackDmg; }
float Player::dashCooldownPercent() const { return dashCooldownTimer / dashCooldown; }
float Player::attackCooldownPercent() const { return attackCooldownTimer / attackCooldown; }
