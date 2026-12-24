#ifndef LEVEL2SCREEN_H
#define LEVEL2SCREEN_H

#include "NiveauScreen.h"

// Level 2 uses the shared timing and scoring rules from LevelScreen.
class Level2Screen : public LevelScreen
{
public:
    Level2Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : LevelScreen(2, font, windowSize)   // 2 = level number
    {
    }
};

#endif
