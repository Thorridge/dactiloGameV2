#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <array>
#include "BossScreen.h"
#include "GameConfig.h"
#include "IntroVideo.h"
#include "Niveau1Screen.h"
#include "Niveau2Screen.h"
#include "Niveau3Screen.h"
#include "Niveau4Screen.h"
#include "Niveau5Screen.h"
#include "ParametresScreen.h"

// The game: owns the window and switches between the screens (see enum Etat).
class Game
{
public:
    Game();
    bool init();
    void run();

private:
    void adapterVue();                                  // keeps the 1920 x 1080 view on any window size
    void processEvents();
    void traiterClic(const sf::Vector2f& souris);       // click in logical coordinates
    void traiterSelection(const sf::Vector2f& souris);  // clicks on the level selection screen
    void ouvrirNiveau(int numero);
    bool areAllLevelsCompleted() const;                 // opens the door of the final boss
    std::array<int, NB_DIFFICULTES> m_reussis{};
    int m_bookPileClicks = 0;                           // see BOOK_PILE in Game.cpp
    void dessinerProgression();
    void unlockEverything();                            // shortcut of the presentation, see BOOK_PILE
    void openBoss();                                    // plays Orlando's video first, if needed
    void startBossFight();
    void leaveBoss();
    void chargerReglement();
    void dessinerReglement();
    bool videoEnCours() const { return m_etatActuel == INTRO || m_etatActuel == VIDEO_BOSS; }
    IntroVideo& videoCourante() { return m_etatActuel == VIDEO_BOSS ? m_videoBoss : m_intro; }
    void terminerVideo();                               // intro -> menu, Orlando's video -> boss fight
    void update();
    void render();

    sf::RenderWindow m_window;
    Etat m_etatActuel;
    Difficulte m_difficulte;
    int m_numeroNiveau;
    GameConfig m_config;
    sf::Font m_font;

    // A full-screen background image
    struct Fond
    {
        sf::Texture texture;
        sf::Sprite sprite;

        bool charger(const char* chemin);
    };

    Fond m_menu;
    Fond m_reglement;
    Fond m_selections[NB_DIFFICULTES];   // one level selection background per difficulty

    sf::FloatRect m_boutonJouer;
    sf::FloatRect m_boutonParametres;
    sf::FloatRect m_boutonQuitter;
    sf::FloatRect m_boutonRetour;

    IntroVideo m_intro;
    IntroVideo m_videoBoss;
    bool m_videoBossChargee = false;                    // false = no file: the fight starts directly
    bool m_ignorerTexte = false;                        // the key that skips the video must not be typed in the fight
    ParametresScreen m_parametresScreen;

    // The five levels (see Niveau1Screen.h to add one more)
    Niveau1Screen m_niveau1;
    Niveau2Screen m_niveau2;
    Niveau3Screen m_niveau3;
    Niveau4Screen m_niveau4;
    Niveau5Screen m_niveau5;
    NiveauScreen* m_niveauCourant;   // level being played (nullptr outside the JEU state)
    BossScreen m_boss;
};

#endif