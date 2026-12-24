#ifndef LEVEL5SCREEN_H
#define LEVEL5SCREEN_H

#include "NiveauScreen.h"

// Level 5 uses the shared timing and scoring rules from LevelScreen.
class Level5Screen : public LevelScreen
{
public:
    Level5Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : LevelScreen(5, font, windowSize)   // 5 = level number
    {
    }
};

#endif
