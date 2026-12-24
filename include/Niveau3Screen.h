#ifndef LEVEL3SCREEN_H
#define LEVEL3SCREEN_H

#include "NiveauScreen.h"

// Level 3 uses the shared timing and scoring rules from LevelScreen.
class Level3Screen : public LevelScreen
{
public:
    Level3Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : LevelScreen(3, font, windowSize)   // 3 = level number
    {
    }
};

#endif
