#ifndef NIVEAU4SCREEN_H
#define NIVEAU4SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Level 4  -  copy of the Niveau1Screen.h template (see the steps at the top of that file).
//
// It has no particularity yet: all of its behavior comes from NiveauScreen, and the texts
// come from the chosen difficulty (assets/textes.json). To give this level its own rules,
// override what you need (tempsLimite(), onDemarrage(), onTermine(), dessinerSpecifique()).
// =============================================================================
class Niveau4Screen : public NiveauScreen
{
public:
    Niveau4Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(4, font, windowSize)   // 4 = level number
    {
    }
};

#endif
