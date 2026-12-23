#ifndef NIVEAU2SCREEN_H
#define NIVEAU2SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Level 2  -  copy of the Niveau1Screen.h template (see the steps at the top of that file).
//
// It has no particularity yet: all of its behavior comes from NiveauScreen, and the texts
// come from the chosen difficulty (assets/textes.json). To give this level its own rules,
// override what you need (tempsLimite(), onDemarrage(), onTermine(), dessinerSpecifique()).
// =============================================================================
class Niveau2Screen : public NiveauScreen
{
public:
    Niveau2Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(2, font, windowSize)   // 2 = level number
    {
    }
};

#endif
