#include "Game.h"
#include <random>
#include <ctime>
#include <iostream>
#include <algorithm>

using namespace std;

static std::mt19937 rng((unsigned)std::time(nullptr));
bool fontLoaded = false;

Game::Game()
    : window({ WINDOW_W, WINDOW_H }, "Arcadia Quest"),
    cameraView({ (float)WINDOW_W / 2.f, (float)WINDOW_H / 2.f, (float)WINDOW_W, (float)WINDOW_H })
{
    window.setFramerateLimit(60);
    state = GameState::START;  // show start screen first

    loadMaps();  // load predefined maps

    fadeRect.setSize({ (float)WINDOW_W, (float)WINDOW_H });
    fadeRect.setFillColor(sf::Color::Transparent);

    if (!font.loadFromFile("VT323-Regular.ttf")) {
        std::cerr << "?? Could not load font VT323-Regular.ttf! Make sure it’s in the same folder as the .exe.\n";
    }
    else {
        std::cout << "? Font loaded successfully.\n";
        fontLoaded = true;
    }

    // --- Start the first run immediately ---
    startNewRun();  // initializes grid, curX/curY, player, enemies, doors
}


void Game::run()
{
    sf::Clock clock;
    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        processEvents();
        update(sf::seconds(dt));
        render();
    }
}

void Game::processEvents()
{
    sf::Event ev;
    while (window.pollEvent(ev))
    {
        if (ev.type == sf::Event::Closed) window.close();

        // --- Key pressed events ---
        if (ev.type == sf::Event::KeyPressed) {
            if (state == GameState::WIN) {
                if (ev.key.code == sf::Keyboard::R) {
                    startNewRun();
                    state = GameState::PLAYING; // start a fresh game
                }
                if (ev.key.code == sf::Keyboard::Escape) window.close();
            }

            if (state == GameState::LEVEL_UP) {
                // Keyboard input
                if (ev.key.code == sf::Keyboard::Num1) { player.power = Player::PowerType::FIRE; state = GameState::PLAYING; }
                if (ev.key.code == sf::Keyboard::Num2) { player.power = Player::PowerType::ICE; state = GameState::PLAYING; }
                if (ev.key.code == sf::Keyboard::Num3) { player.power = Player::PowerType::LIGHTNING; state = GameState::PLAYING; }

                switch (player.power) {
                case Player::PowerType::FIRE: player.setAttackDamage(3); break;
                case Player::PowerType::ICE: player.setAttackDamage(2); break;
                case Player::PowerType::LIGHTNING: player.setAttackDamage(4); break;
                default: player.resetAttackDamage(); break;
                }
            }

            if (state == GameState::PLAYING && !transitioning) {
                if (ev.key.code == sf::Keyboard::R) startNewRun();
                if (ev.key.code == sf::Keyboard::E) {
                    Room& cr = grid[curY][curX];
                    for (auto& d : cr.doors) {
                        sf::FloatRect doorRect = d.rect.getGlobalBounds();
                        if (doorRect.contains(player.getWorldPosition())) {
                            // Move player to the new room
                            enterRoom(d.targetX, d.targetY, curX - d.targetX, curY - d.targetY);
                            curX = d.targetX;
                            curY = d.targetY;
                            player.resetPosition();
                            break;
                        }
                    }
                }
            }
        }

        // --- Mouse click events ---

        // LEVEL_UP buttons
        if (state == GameState::LEVEL_UP && ev.type == sf::Event::MouseButtonPressed) {
            if (ev.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePos = window.mapPixelToCoords({ ev.mouseButton.x, ev.mouseButton.y });

                float buttonW = 200.f;
                float buttonH = 100.f; // match render
                float spacingX = 250.f;
                float startX = WINDOW_W / 2.f - spacingX;
                float centerY = WINDOW_H / 2.f;

                for (int i = 0; i < 3; ++i) {
                    sf::FloatRect buttonRect(
                        startX + i * spacingX - buttonW / 2.f,
                        centerY - buttonH / 2.f,
                        buttonW,
                        buttonH
                    );

                    if (buttonRect.contains(mousePos)) {
                        if (i == 0) player.power = Player::PowerType::FIRE;
                        else if (i == 1) player.power = Player::PowerType::ICE;
                        else if (i == 2) player.power = Player::PowerType::LIGHTNING;

                        state = GameState::PLAYING;

                        switch (player.power) {
                        case Player::PowerType::FIRE: player.setAttackDamage(3); break;
                        case Player::PowerType::ICE: player.setAttackDamage(2); break;
                        case Player::PowerType::LIGHTNING: player.setAttackDamage(4); break;
                        default: player.resetAttackDamage(); break;
                        }


                        break;
                    }
                }
            }
        }

        // PLAYING mouse clicks (attacks)
        if (state == GameState::PLAYING && ev.type == sf::Event::MouseButtonPressed) {
            if (ev.mouseButton.button == sf::Mouse::Left) {
                player.tryAttack(window.mapPixelToCoords({ ev.mouseButton.x, ev.mouseButton.y }, cameraView));
            }
        }

        if (state == GameState::WIN) {
            if (ev.key.code == sf::Keyboard::R) {
                startNewRun();
                state = GameState::PLAYING; // start a fresh game
            }
            if (ev.key.code == sf::Keyboard::Escape) window.close();
        }

        if (state == GameState::START && ev.type == sf::Event::MouseButtonPressed) {
            if (ev.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mousePos = window.mapPixelToCoords({ ev.mouseButton.x, ev.mouseButton.y });
                float buttonW = 200.f, buttonH = 80.f;
                sf::FloatRect playButtonRect(WINDOW_W / 2 - buttonW / 2, 350 - buttonH / 2, buttonW, buttonH);
                if (playButtonRect.contains(mousePos)) {
                    startNewRun();          // Generate map, player, enemies
                    state = GameState::PLAYING;
                }
            }
        }
    }
}

void Game::update(sf::Time delta)
{
    const float dt = delta.asSeconds();

    switch (state)
    {
    case GameState::PLAYING:
    {
        if (transitioning) {
            fadeTimer += dt;
            if (fadeTimer >= 0.45f) {
                curX = nextX; curY = nextY;
                player.resetPosition();
                grid[curY][curX].visited = true;
                transitioning = false; fadeTimer = 0.f;
            }
            player.updateTimers(dt);
            return;
        }

        player.update(delta);
        cameraView.setCenter(player.getCameraCenterOffset());

        Room& cr = grid[curY][curX];

        for (auto& d : cr.doors) {
            if (d.rect.getGlobalBounds().intersects(player.getHitbox())) {
                // Move player to the new room
                enterRoom(d.targetX, d.targetY, curX - d.targetX, curY - d.targetY);
                curX = d.targetX;
                curY = d.targetY;
                player.resetPosition();
                break; // only enter one door per frame
            }
        }

        for (auto it = cr.enemies.begin(); it != cr.enemies.end();)
        {
            it->update(dt, player.getWorldPosition());

            // Enemy ? player collision (melee)
            if (it->type != EnemyType::DRAGON) {
                float dx = it->pos.x - player.getWorldPosition().x;
                float dy = it->pos.y - player.getWorldPosition().y;
                float d2 = dx * dx + dy * dy;
                float minDist = it->radius + player.collisionRadius();
                if (d2 < minDist * minDist && !player.isInvulnerable()) {
                    halfHearts -= 1;
                    player.hitInvulnerability();
                    if (halfHearts <= 0) state = GameState::DEAD;
                }
            }

            // Dragon attacks (choose either claw or projectile per frame)
            if (it->dragonAttackMode == Enemy::DragonAttackMode::CLAWS) {
                sf::Vector2f pPos = player.getWorldPosition();
                float r = player.collisionRadius();
                sf::FloatRect playerRect(pPos.x - r, pPos.y - r, 2 * r, 2 * r);

                if (it->leftClawDown && it->leftClawRect.intersects(playerRect) && !player.isInvulnerable()) {
                    halfHearts -= 1;
                    player.hitInvulnerability();
                    if (halfHearts <= 0) state = GameState::DEAD;
                }
                if (it->rightClawDown && it->rightClawRect.intersects(playerRect) && !player.isInvulnerable()) {
                    halfHearts -= 1;
                    player.hitInvulnerability();
                    if (halfHearts <= 0) state = GameState::DEAD;
                }
            }
            else if (it->dragonAttackMode == Enemy::DragonAttackMode::PROJECTILES) {
                for (auto pit = it->projectiles.begin(); pit != it->projectiles.end();) {
                    pit->update(dt);
                    if (pit->collidesWith(player.getWorldPosition(), player.collisionRadius())) {
                        if (!player.isInvulnerable()) {
                            halfHearts -= 1;
                            player.hitInvulnerability();
                            if (halfHearts <= 0) state = GameState::DEAD;
                        }
                        pit = it->projectiles.erase(pit);
                        continue;
                    }
                    ++pit;
                }
            }

            // Player attack check
            if (player.isAttacking()) {
                sf::FloatRect hb = player.getAttackHitbox();
                if (Enemy::circleIntersectsRect(it->pos, it->radius, hb)) {
                    it->hp -= player.attackDamage();
                    it->flash = true; it->flashTimer = 0.12f;
                    if (it->hp <= 0) {
                        xp += it->xpValue;
                        it = cr.enemies.erase(it);
                        continue;
                    }
                }

                // Damage dragon claws if down
                if (it->type == EnemyType::DRAGON) {
                    if (it->leftClawDown && it->leftClawRect.intersects(hb)) {
                        it->hp -= player.attackDamage();
                        it->flash = true; it->flashTimer = 0.12f;
                    }
                    if (it->rightClawDown && it->rightClawRect.intersects(hb)) {
                        it->hp -= player.attackDamage();
                        it->flash = true; it->flashTimer = 0.12f;
                    }
                }
            }

            // Enemy projectiles
            for (auto pit = it->projectiles.begin(); pit != it->projectiles.end();) {
                pit->update(dt);
                if (pit->collidesWith(player.getWorldPosition(), player.collisionRadius())) {
                    if (!player.isInvulnerable()) {
                        halfHearts -= 1;
                        player.hitInvulnerability();
                        if (halfHearts <= 0) state = GameState::DEAD;
                    }
                    pit = it->projectiles.erase(pit);
                    continue;
                }
                ++pit;
            }

            ++it;
        }

        // XP and level-up
        const int XP_TO_LEVEL = 100;
        if (xp >= XP_TO_LEVEL * level) {
            xp -= XP_TO_LEVEL * level;
            level++;
            state = GameState::LEVEL_UP;
        }

        bool bossAlive = false;
        for (auto& e : cr.enemies) {
            if (e.type == EnemyType::DRAGON) {
                bossAlive = true;
                break;
            }
        }

        if (cr.type == RoomType::BOSS && !bossAlive) {
            state = GameState::WIN;
        }

        break;
    }

    case GameState::DEAD:
    {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::R))
        {
            // Reset stats
            halfHearts = 6;
            xp = 0;

            // Reset sword damage
            player.resetAttackDamage();
            player.power = Player::PowerType::NONE;

            // Respawn centered in middle room
            curX = gridW / 2;
            curY = gridH / 2;
            player.resetPosition();

            // Clear and respawn enemies
            grid[curY][curX].enemies.clear();
            spawnEnemiesInRoom(grid[curY][curX], 0, 0);

            // Return to playing
            state = GameState::PLAYING;
        }

        // Optionally quit
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape))
            window.close();

        break;
    }

    case GameState::LEVEL_UP:
        break;
    }
}


void Game::render()
{
    window.clear(sf::Color(18, 18, 20));
    window.setView(cameraView);

    if (state == GameState::PLAYING) {
        Room& cr = grid[curY][curX];
        cr.draw(window);
        for (auto& e : cr.enemies) e.draw(window);
        player.draw(window);
    }

    window.setView(window.getDefaultView());

    // --- Hearts ---
    float x = 16.f, y = 10.f, w = 28.f;
    for (int i = 0; i < 3; ++i) {
        int half1 = (halfHearts > (i * 2)) ? 1 : 0;
        int half2 = (halfHearts > (i * 2 + 1)) ? 1 : 0;
        sf::RectangleShape heart({ w, 14.f });
        heart.setPosition(x + i * (w + 6.f), y);
        heart.setFillColor((half1 || half2) ? sf::Color(200, 20, 20) : sf::Color(70, 70, 70));
        window.draw(heart);
        if (half1 && !half2) {
            sf::RectangleShape cover({ w / 2.f,14.f });
            cover.setPosition(x + i * (w + 6.f) + w / 2.f, y);
            cover.setFillColor(sf::Color(70, 70, 70));
            window.draw(cover);
        }
    }

    // --- XP bar ---
    float xpBarW = 200.f, xpBarH = 10.f;
    float xpBarX = WINDOW_W / 2.f - xpBarW / 2.f;
    float xpBarY = 10.f;

    sf::RectangleShape bg({ xpBarW, xpBarH });
    bg.setPosition(xpBarX, xpBarY);
    bg.setFillColor({ 50,50,50,180 });
    window.draw(bg);

    int displayLevel = std::max(level, 1);
    float XP_TO_LEVEL = 100.f * displayLevel;
    float xpFraction = std::min(xp / XP_TO_LEVEL, 1.f); // clamp 0..1

    sf::RectangleShape fg({ xpBarW * xpFraction, xpBarH });
    fg.setPosition(xpBarX, xpBarY);
    fg.setFillColor({ 100,180,50,200 });
    window.draw(fg);

    // --- Level text centered under XP bar ---
    if (fontLoaded) {
        std::string lvlStr = "Level: " + std::to_string(displayLevel) + "  XP: " + std::to_string((int)xp) + "/" + std::to_string((int)XP_TO_LEVEL);
        sf::Text levelText(lvlStr, font, 20);
        levelText.setFillColor(sf::Color::White);

        // center under XP bar
        float textX = xpBarX + xpBarW / 2.f - levelText.getLocalBounds().width / 2.f;
        float textY = xpBarY + xpBarH + 5.f; // 5 pixels below XP bar
        levelText.setPosition(textX, textY);

        window.draw(levelText);
    }


    // --- Minimap ---
    float mapSize = 10.f;
    float offsetX = WINDOW_W - gridW * mapSize - 10.f;
    float offsetY = 10.f;

    for (int y = 0; y < gridH; y++) {
        for (int x = 0; x < gridW; x++) {
            sf::RectangleShape cell({ mapSize,mapSize });
            cell.setPosition(offsetX + x * mapSize, offsetY + y * mapSize);
            if (grid[y][x].type == RoomType::EMPTY) cell.setFillColor(sf::Color(20, 20, 20));
            else if (grid[y][x].visited) cell.setFillColor(sf::Color(100, 100, 180));
            else cell.setFillColor(sf::Color(50, 50, 80));

            if (x == curX && y == curY) cell.setFillColor(sf::Color::Yellow);
            window.draw(cell);
        }
    }

    // --- Dash / Attack cooldown bars ---
// Shifted down so Level text is not overlapped
    float barW = 120.f, barH = 10.f, bx = 16.f, by = 40.f + 20.f; // moved down by +20
    {
        sf::RectangleShape bg({ barW, barH });
        bg.setPosition(bx, by);
        bg.setFillColor({ 40,40,40,180 });
        window.draw(bg);

        sf::RectangleShape fg({ barW * player.dashCooldownPercent(), barH });
        fg.setPosition(bx, by);
        fg.setFillColor({ 20,180,180,180 });
        window.draw(fg);
    }
    {
        sf::RectangleShape bg({ barW, barH });
        bg.setPosition(bx, by + 16);
        bg.setFillColor({ 40,40,40,180 });
        window.draw(bg);

        sf::RectangleShape fg({ barW * player.attackCooldownPercent(), barH });
        fg.setPosition(bx, by + 16);
        fg.setFillColor({ 200,100,20,180 });
        window.draw(fg);
    }

    // --- Death screen overlay ---
    if (state == GameState::DEAD) {
        sf::RectangleShape overlay({ WINDOW_W, WINDOW_H });
        overlay.setFillColor(sf::Color(0, 0, 0, 230));
        window.draw(overlay);

        if (font.getInfo().family != "") {
            sf::Text title("YOU DIED!", font, 72);
            title.setFillColor(sf::Color::Red);
            title.setStyle(sf::Text::Bold);
            title.setLetterSpacing(1.2f);
            title.setPosition(WINDOW_W / 2.f - title.getLocalBounds().width / 2.f,
                WINDOW_H / 2.f - 120.f);
            window.draw(title);

            sf::Text prompt("Press R to Respawn\nEsc to Quit", font, 28);
            prompt.setFillColor(sf::Color::White);
            prompt.setPosition(WINDOW_W / 2.f - prompt.getLocalBounds().width / 2.f,
                WINDOW_H / 2.f);
            window.draw(prompt);
        }
    }

    // --- Level up screen overlay ---
    if (state == GameState::LEVEL_UP) {
        sf::RectangleShape overlay({ (float)WINDOW_W, (float)WINDOW_H });
        overlay.setFillColor(sf::Color(0, 0, 0, 180));
        window.draw(overlay);

        if (fontLoaded) {
            // Bigger LEVEL UP title
            sf::Text title("LEVEL UP!", font, 72);
            title.setFillColor(sf::Color::Yellow);
            title.setStyle(sf::Text::Bold);
            title.setPosition(WINDOW_W / 2.f - title.getLocalBounds().width / 2.f, 50.f);
            window.draw(title);

            std::string options[3] = { "1) Fire", "2) Ice", "3) Lightning" };
            sf::Color colors[3] = { sf::Color::Red, sf::Color::Blue, sf::Color(255, 255, 0) }; // yellow

            float buttonW = 200.f;
            float buttonH = 120.f;      // taller
            float spacingX = 250.f;     // horizontal spacing
            float startX = WINDOW_W / 2.f - spacingX; // first button X
            float centerY = WINDOW_H / 2.f;          // vertical center

            sf::Vector2i mousePixelPos = sf::Mouse::getPosition(window);
            sf::Vector2f mousePos = window.mapPixelToCoords(mousePixelPos);

            for (int i = 0; i < 3; ++i) {
                // Rectangle button
                sf::RectangleShape button({ buttonW, buttonH });
                button.setOrigin(buttonW / 2.f, buttonH / 2.f);
                button.setPosition(startX + i * spacingX, centerY);

                // Highlight on hover (clamp RGB to 255)
                if (sf::FloatRect(button.getPosition().x - buttonW / 2.f, button.getPosition().y - buttonH / 2.f,
                    buttonW, buttonH).contains(mousePos))
                {
                    sf::Color c = colors[i];
                    button.setFillColor(sf::Color(
                        std::min(c.r + 50, 255),
                        std::min(c.g + 50, 255),
                        std::min(c.b + 50, 255)
                    ));
                }
                else button.setFillColor(colors[i]);

                window.draw(button);

                // Text BELOW the button
                sf::Text text(options[i], font, 28);
                text.setFillColor(sf::Color::White); // readable on all buttons
                text.setPosition(
                    button.getPosition().x - text.getLocalBounds().width / 2.f,
                    button.getPosition().y + buttonH / 2.f + 10.f // 10px below rectangle
                );
                window.draw(text);
            }
        }
    }

    if (state == GameState::WIN) {
        sf::RectangleShape overlay({ WINDOW_W, WINDOW_H });
        overlay.setFillColor(sf::Color(0, 0, 0, 220));
        window.draw(overlay);

        if (fontLoaded) {
            sf::Text title("Congratulations", font, 72);
            title.setFillColor(sf::Color::Yellow);
            title.setStyle(sf::Text::Bold);
            title.setPosition(WINDOW_W / 2.f - title.getLocalBounds().width / 2.f, 150.f);
            window.draw(title);

            sf::Text sub("You Win", font, 48);
            sub.setFillColor(sf::Color::White);
            sub.setPosition(WINDOW_W / 2.f - sub.getLocalBounds().width / 2.f, 250.f);
            window.draw(sub);

            sf::Text prompt("Press R to play again or Esc to quit", font, 28);
            prompt.setFillColor(sf::Color::White);
            prompt.setPosition(WINDOW_W / 2.f - prompt.getLocalBounds().width / 2.f, 350.f);
            window.draw(prompt);
        }
    }

    if (state == GameState::START) {
        sf::RectangleShape overlay({ WINDOW_W, WINDOW_H });
        overlay.setFillColor(sf::Color(10, 10, 50, 255));
        window.draw(overlay);

        if (fontLoaded) {
            sf::Text title("Arcadia Quest", font, 72);
            title.setFillColor(sf::Color::Yellow);
            title.setStyle(sf::Text::Bold);
            title.setPosition(WINDOW_W / 2.f - title.getLocalBounds().width / 2.f, 150.f);
            window.draw(title);

            // Play button
            float buttonW = 200.f, buttonH = 80.f;
            sf::RectangleShape button({ buttonW, buttonH });
            button.setOrigin(buttonW / 2.f, buttonH / 2.f);
            button.setPosition(WINDOW_W / 2.f, 350.f);
            button.setFillColor(sf::Color(50, 180, 50));
            window.draw(button);

            sf::Text playText("Play", font, 36);
            playText.setFillColor(sf::Color::White);
            playText.setPosition(WINDOW_W / 2.f - playText.getLocalBounds().width / 2.f,
                350.f - playText.getLocalBounds().height / 2.f);
            window.draw(playText);
        }
    }


    window.display();
}


// loadMaps(), startNewRun(), enterRoom(), spawnEnemiesInRoom(), isNearEntry() same as previous


// Map / room generation helpers

void Game::loadMaps()
{
    // 3 preset maps (3x3 grid layout)
    std::vector<std::vector<char>> m1 = {
        {'#','R','#'},
        {'S','R','B'},
        {'#','R','#'}
    };
    std::vector<std::vector<char>> m2 = {
        {'#','R','B'},
        {'R','S','R'},
        {'#','R','#'}
    };
    std::vector<std::vector<char>> m3 = {
        {'#','R','#'},
        {'R','S','R'},
        {'B','R','#'}
    };
    auto makeGridFromCharMap = [&](const std::vector<std::vector<char>>& cm) {
        Grid g(cm.size(), std::vector<Room>(cm[0].size()));
        for (size_t y=0;y<cm.size();++y) {
            for (size_t x=0;x<cm[y].size();++x) {
                char c = cm[y][x];
                Room r;
                if (c == '#') r = Room({800,600}, sf::Color(20,20,30)); // empty placeholder
                else if (c == 'R') r = Room({800,600}, sf::Color(60,60,70));
                else if (c == 'S') r = Room({800,600}, sf::Color(80,60,40));
                else if (c == 'B') r = Room({800,600}, sf::Color(60,10,10), true);
                g[y][x] = r;
            }
        }
        return g;
    };

    predefinedMaps.push_back(makeGridFromCharMap(m1));
    predefinedMaps.push_back(makeGridFromCharMap(m2));
    predefinedMaps.push_back(makeGridFromCharMap(m3));
}

void Game::startNewRun()
{
    // Pick a random map
    chosenMapIndex = std::uniform_int_distribution<int>(0, (int)predefinedMaps.size() - 1)(rng);
    grid = predefinedMaps[chosenMapIndex];
    gridH = (int)grid.size();
    gridW = (int)grid[0].size();

    // Reset all rooms & find START room
    bool startFound = false;
    for (int y = 0; y < gridH; y++) {
        for (int x = 0; x < gridW; x++) {
            Room& room = grid[y][x];
            room.visited = false;
            room.enemies.clear();
            room.doors.clear();

            if (!startFound && room.type == RoomType::START) {
                curX = x;
                curY = y;
                startFound = true;
            }
        }
    }

    // If no START room found, fallback to middle
    if (!startFound) {
        curX = gridW / 2;
        curY = gridH / 2;
    }

    // Reset player stats
    halfHearts = 6;
    xp = 0;
    level = 1;
    player.resetPosition();
    player.power = Player::PowerType::NONE;
    player.resetAttackDamage();

    // Spawn enemies in the start room
    enterRoom(curX, curY, 0, 0);

    // Generate doors for all rooms
    for (int y = 0; y < gridH; y++) {
        for (int x = 0; x < gridW; x++) {
            Room& room = grid[y][x];
            room.doors.clear();
            if (room.type != RoomType::EMPTY) {
                // Top
                if (y > 0 && grid[y - 1][x].type != RoomType::EMPTY) {
                    Door d;
                    d.rect.setSize({60,20});
                    d.rect.setPosition(370, 0);
                    d.rect.setFillColor(sf::Color(180,180,50));
                    d.targetX = x;
                    d.targetY = y - 1;
                    room.doors.push_back(d);
                }
                // Bottom
                if (y < gridH - 1 && grid[y + 1][x].type != RoomType::EMPTY) {
                    Door d;
                    d.rect.setSize({60,20});
                    d.rect.setPosition(370, 580);
                    d.rect.setFillColor(sf::Color(180,180,50));
                    d.targetX = x;
                    d.targetY = y + 1;
                    room.doors.push_back(d);
                }
                // Left
                if (x > 0 && grid[y][x - 1].type != RoomType::EMPTY) {
                    Door d;
                    d.rect.setSize({20,60});
                    d.rect.setPosition(0, 270);
                    d.rect.setFillColor(sf::Color(180,180,50));
                    d.targetX = x - 1;
                    d.targetY = y;
                    room.doors.push_back(d);
                }
                // Right
                if (x < gridW - 1 && grid[y][x + 1].type != RoomType::EMPTY) {
                    Door d;
                    d.rect.setSize({20,60});
                    d.rect.setPosition(780, 270);
                    d.rect.setFillColor(sf::Color(180,180,50));
                    d.targetX = x + 1;
                    d.targetY = y;
                    room.doors.push_back(d);
                }
            }
        }
    }
}


void Game::enterRoom(int rx, int ry, int entryDirX, int entryDirY)
{
    if (rx < 0 || ry < 0 || rx >= gridW || ry >= gridH) return;
    Room& r = grid[ry][rx];
    r.visited = true;

    // ? Spawn enemies only once per room
    if (r.enemies.empty()) {
        spawnEnemiesInRoom(r, entryDirX, entryDirY);
    }
}

void Game::spawnEnemiesInRoom(Room& r, int entryDirX, int entryDirY)
{
    std::uniform_real_distribution<float> dx(80.f, 720.f);
    std::uniform_real_distribution<float> dy(80.f, 520.f);

    sf::Vector2f playerPos = player.getWorldPosition();

    auto isTooCloseToPlayer = [&](const sf::Vector2f& pos) {
        float distX = pos.x - playerPos.x;
        float distY = pos.y - playerPos.y;
        return distX * distX + distY * distY < 160.f * 160.f;
        };

    if (r.type == RoomType::BOSS) {
        // ?? Spawn dragon
        sf::Vector2f dragonPos;
        int attempts = 0;
        do {
            dragonPos = { dx(rng), dy(rng) };
            attempts++;
        } while ((dragonPos.x < 50.f || dragonPos.x > 750.f || dragonPos.y < 50.f || dragonPos.y > 550.f
            || isTooCloseToPlayer(dragonPos)) && attempts < 30);

        r.enemies.emplace_back(EnemyType::DRAGON, dragonPos);

        // ?? Spawn 1–2 weaker minions nearby
        std::uniform_int_distribution<int> extraCount(1, 2);
        int count = extraCount(rng);

        for (int i = 0; i < count; i++) {
            sf::Vector2f pos;
            attempts = 0;
            do {
                float offsetX = std::uniform_real_distribution<float>(-120.f, 120.f)(rng);
                float offsetY = std::uniform_real_distribution<float>(-120.f, 120.f)(rng);
                pos = { dragonPos.x + offsetX, dragonPos.y + offsetY };
                attempts++;
            } while ((pos.x < 50.f || pos.x > 750.f || pos.y < 50.f || pos.y > 550.f
                || isTooCloseToPlayer(pos)) && attempts < 30);

            int roll = std::uniform_int_distribution<int>(0, 100)(rng);
            if (roll < 40) r.enemies.emplace_back(EnemyType::SLIME, pos);
            else if (roll < 70) r.enemies.emplace_back(EnemyType::SKELETON, pos);
            else r.enemies.emplace_back(EnemyType::SPIDER, pos);
        }
    }
    else {
        // ?? Normal rooms: random 2–4 enemies
        std::uniform_int_distribution<int> distN(2, 4);
        int count = distN(rng);

        for (int i = 0; i < count; i++) {
            sf::Vector2f p;
            int attempts = 0;
            do {
                p = { dx(rng), dy(rng) };
                attempts++;
            } while ((isNearEntry(p, entryDirX, entryDirY) || isTooCloseToPlayer(p)) && attempts < 30);

            int roll = std::uniform_int_distribution<int>(0, 100)(rng);
            if (roll < 50) r.enemies.emplace_back(EnemyType::SLIME, p);
            else if (roll < 75) r.enemies.emplace_back(EnemyType::SKELETON, p);
            else if (roll < 90) r.enemies.emplace_back(EnemyType::SPIDER, p);
            else r.enemies.emplace_back(EnemyType::MAGE, p);
        }
    }
}

bool Game::isNearEntry(const sf::Vector2f& pos, int entryDirX, int entryDirY)
{
    float margin = 120.f;
    if (entryDirY == -1 && pos.y < margin) return true;
    if (entryDirY == 1 && pos.y > 600 - margin) return true;
    if (entryDirX == -1 && pos.x < margin) return true;
    if (entryDirX == 1 && pos.x > 800 - margin) return true;
    return false;
}
