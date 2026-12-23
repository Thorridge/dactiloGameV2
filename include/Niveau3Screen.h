#ifndef NIVEAU3SCREEN_H
#define NIVEAU3SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Level 3  -  copy of the Niveau1Screen.h template (see the steps at the top of that file).
//
// It has no particularity yet: all of its behavior comes from NiveauScreen, and the texts
// come from the chosen difficulty (assets/textes.json). To give this level its own rules,
// override what you need (tempsLimite(), onDemarrage(), onTermine(), dessinerSpecifique()).
// =============================================================================
class Niveau3Screen : public NiveauScreen
{
public:
    Niveau3Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(3, font, windowSize)   // 3 = level number
    {
    }
};

#endif
