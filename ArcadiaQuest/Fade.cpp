#include "Fade.h"

Fade::Fade()
{
    overlay.setSize(sf::Vector2f(800, 600));
    overlay.setFillColor(sf::Color(0, 0, 0, 0));
    alpha = 0.f;
    fadingIn = fadingOut = false;
}

void Fade::startFadeIn()
{
    fadingIn = true;
    fadingOut = false;
    alpha = 255.f;
}

void Fade::startFadeOut()
{
    fadingOut = true;
    fadingIn = false;
    alpha = 0.f;
}

void Fade::update(sf::Time delta)
{
    const float fadeSpeed = 200.f;

    if (fadingIn)
    {
        alpha -= fadeSpeed * delta.asSeconds();
        if (alpha <= 0.f) { alpha = 0.f; fadingIn = false; }
    }
    else if (fadingOut)
    {
        alpha += fadeSpeed * delta.asSeconds();
        if (alpha >= 255.f) { alpha = 255.f; fadingOut = false; }
    }

    overlay.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(alpha)));
}

void Fade::draw(sf::RenderWindow& window)
{
    window.draw(overlay);
}

bool Fade::isFadeComplete() const
{
    return alpha == 255.f || alpha == 0.f;
}
