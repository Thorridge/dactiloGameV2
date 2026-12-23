#ifndef NIVEAU5SCREEN_H
#define NIVEAU5SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Level 5  -  copy of the Niveau1Screen.h template (see the steps at the top of that file).
//
// It has no particularity yet: all of its behavior comes from NiveauScreen, and the texts
// come from the chosen difficulty (assets/textes.json). To give this level its own rules,
// override what you need (tempsLimite(), onDemarrage(), onTermine(), dessinerSpecifique()).
// =============================================================================
class Niveau5Screen : public NiveauScreen
{
public:
    Niveau5Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(5, font, windowSize)   // 5 = level number
    {
    }
};

#endif
