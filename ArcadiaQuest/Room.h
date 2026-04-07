#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "Enemy.h"

enum class RoomType { EMPTY, NORMAL, START, BOSS };

struct Door {
    sf::RectangleShape rect;
    int targetX, targetY; // coordinates of the room this door leads to
};

class Room {
public:
    std::vector<Door> doors;
    bool visited = false;
    RoomType type = RoomType::NORMAL;
    sf::Vector2f size;
    sf::Color color;
    bool isBossRoom = false;
    std::vector<Enemy> enemies;

    Room() : size({ 800.f,600.f }), color(sf::Color(60, 60, 70)), isBossRoom(false) {}
    Room(sf::Vector2f sz, sf::Color col, bool boss = false)
        : size(sz), color(col), isBossRoom(boss) {
        if (boss) type = RoomType::BOSS;
    }

    void draw(sf::RenderWindow& window) {
        sf::RectangleShape bg(size);
        bg.setFillColor(color);
        bg.setPosition(0.f, 0.f);
        window.draw(bg);

        // Draw doors
        for (auto& d : doors) window.draw(d.rect);

        // Draw enemies
        for (auto& e : enemies) e.draw(window);
    }
};
