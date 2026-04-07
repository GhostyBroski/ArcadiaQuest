#ifndef FADE_H
#define FADE_H

#include <SFML/Graphics.hpp>

class Fade
{
public:
    Fade();
    void startFadeIn();
    void startFadeOut();
    void update(sf::Time delta);
    void draw(sf::RenderWindow& window);
    bool isFadeComplete() const;

private:
    sf::RectangleShape overlay;
    float alpha;
    bool fadingIn;
    bool fadingOut;
};

#endif
