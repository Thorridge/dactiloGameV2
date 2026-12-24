#ifndef LEVEL4SCREEN_H
#define LEVEL4SCREEN_H

#include "NiveauScreen.h"

// Level 4 uses the shared timing and scoring rules from LevelScreen.
class Level4Screen : public LevelScreen
{
public:
    Level4Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : LevelScreen(4, font, windowSize)   // 4 = level number
    {
    }
};

#endif
