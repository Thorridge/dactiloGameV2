#ifndef NIVEAU1SCREEN_H
#define NIVEAU1SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Level 1  -  TEMPLATE TO COPY FOR THE OTHER LEVELS
//
// To create level 2:
//   1. Copy this file to Niveau2Screen.h, then replace "Niveau1" with "Niveau2"
//      everywhere and the number 1 with 2 in the constructor.
//   2. No text to add: every level uses the texts of the chosen difficulty (assets/textes.json)
//   3. In Game.h  : #include "Niveau2Screen.h"  and  Niveau2Screen m_niveau2;
//      In Game.cpp: initialize it like m_niveau1, call m_niveau2.chargerRessources()
//      in init(), and add  case 2: ...  in Game::ouvrirNiveau().
//   4. Add the new file to the build: in CMakeLists.txt (header list) and in
//      dactiloGame.cbp (<Unit filename="include/Niveau2Screen.h" />, or right click
//      on the project > Add files).
//
// Level 1 has no particularity: all of its behavior comes from NiveauScreen.
// A special level only overrides what it needs, for example:
//
//   float tempsLimite() const override { return 60.f; }   // a shorter countdown
//   void onDemarrage() override { /* reset a bonus, a counter... */ }
//   void onTermine() override   { /* unlock the next level, play a sound... */ }
//   void dessinerSpecifique(sf::RenderWindow& window) const override { /* draw more */ }
// =============================================================================
class Niveau1Screen : public NiveauScreen
{
public:
    Niveau1Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(1, font, windowSize)   // 1 = level number (used to pick the texts)
    {
    }
};

#endif
