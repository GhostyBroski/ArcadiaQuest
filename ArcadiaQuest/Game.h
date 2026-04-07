#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include "Player.h"
#include "Room.h"
#include "Fade.h"
#include "Enemy.h"
#include <vector>

constexpr int WINDOW_W = 1000;
constexpr int WINDOW_H = 700;
extern bool fontLoaded;

enum class GameState { START, PLAYING, LEVEL_UP, DEAD, WIN };

class Game
{
public:
    Game();
    void run();

private:
    void processEvents();
    void update(sf::Time delta);
    void render();

    // room / map helpers
    void loadMaps();
    void startNewRun();
    void enterRoom(int rx, int ry, int entryDirX, int entryDirY);
    void spawnEnemiesInRoom(Room& r, int entryDirX, int entryDirY);
    bool isNearEntry(const sf::Vector2f& pos, int entryDirX, int entryDirY);

    sf::RenderWindow window;
    sf::View cameraView;
    Player player;

    using Grid = std::vector<std::vector<Room>>;
    Grid grid;
    std::vector<Grid> predefinedMaps;
    int chosenMapIndex = 0;
    int gridW = 3, gridH = 3;
    int curX = 1, curY = 1; // start pos in grid

    bool transitioning = false;
    float fadeTimer = 0.f;
    int nextX = 1, nextY = 1;
    sf::RectangleShape fadeRect;

    // player stats & progression
    int halfHearts = 6; // 3 hearts = 6 half-hearts
    int xp = 0;
    int level = 1;

    // game state
    GameState state = GameState::PLAYING;

    sf::Font font;
};

#endif
