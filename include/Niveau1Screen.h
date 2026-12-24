#ifndef LEVEL1SCREEN_H
#define LEVEL1SCREEN_H

#include "NiveauScreen.h"

// Level 1 uses the shared timing and scoring rules from LevelScreen.
class Level1Screen : public LevelScreen
{
public:
    Level1Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : LevelScreen(1, font, windowSize)
    {
    }
};

#endif
