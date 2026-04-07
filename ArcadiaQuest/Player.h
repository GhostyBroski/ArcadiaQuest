#ifndef PLAYER_H
#define PLAYER_H

#include <SFML/Graphics.hpp>

// Player responsibilities:
// - movement (WASD)
// - dash (Space) with cooldown and temporary invulnerability
// - melee attack (LMB) : visible sword arc + short hitbox pulse
// - track timing/cooldowns and expose helper functions for Game to query
// - optional "powers" for future Level Up choices

class Player
{
public:
    enum class PowerType { NONE, FIRE, ICE, LIGHTNING };

    Player();

    sf::FloatRect getHitbox() const {
        float r = collisionRadius();
        sf::Vector2f pos = getWorldPosition();
        return sf::FloatRect(pos.x - r, pos.y - r, 2 * r, 2 * r);
    }

    // called per-frame to update movement & timers
    void update(sf::Time delta);

    // called to update timers while not moving (e.g., during transitions)
    void updateTimers(float seconds);

    // draw player and sword arc
    void draw(sf::RenderWindow& window);

    // attempt attack toward world coordinate (mouse)
    void tryAttack(const sf::Vector2f& worldMouse);

    // resets position & state (entering room)
    void resetPosition();

    // accessors used by Game
    sf::Vector2f getWorldPosition() const;     // player's position in world coords (room)
    sf::Vector2f getCameraCenterOffset() const; // where camera should center to keep player mid-screen
    bool isInvulnerable() const;
    void hitInvulnerability(); // called when player takes damage
    bool isAttacking() const;
    sf::FloatRect getAttackHitbox() const;
    float collisionRadius() const;
    int attackDamage() const;

    void setAttackDamage(int dmg) { attackDmg = dmg; }
    void resetAttackDamage() { attackDmg = 1; }

    // cooldown status for HUD
    float dashCooldownPercent() const;   // 0 = ready, 1 = full cooldown
    float attackCooldownPercent() const;

    // current selected power (set by level-up)
    PowerType power = PowerType::NONE;

private:
    sf::RectangleShape body;
    float speed;

    // dash
    bool dashing = false;
    sf::Vector2f dashDir = { 0,0 };
    float dashTimer = 0.f;
    float dashDuration = 0.18f;
    float dashCooldown = 1.0f; // seconds
    float dashCooldownTimer = 0.f;
    float dashSpeedMultiplier = 4.0f;
    bool invulnerable = false;
    float invulnTimer = 0.f;
    float invulnDurationAfterHit = 0.6f;

    // attack
    bool attacking = false;
    float attackTimer = 0.f;
    float attackDuration = 0.20f; // arc duration
    float attackCooldown = 0.45f;
    float attackCooldownTimer = 0.f;
    sf::FloatRect attackHitbox; // updated when attack starts
    sf::Vector2f attackTarget;  // mouse world pos at attack start
    int attackDmg = 1;

    // small visual sword arc
    sf::RectangleShape swordArc;

    // last movement direction for dash fallback
    sf::Vector2f lastMoveDir = { 1.f, 0.f };
};

#endif
