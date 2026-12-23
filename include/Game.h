#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include "BossScreen.h"
#include "GameConfig.h"
#include "IntroVideo.h"
#include "Niveau1Screen.h"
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
    void openBoss();
    void leaveBoss();
    void chargerReglement();
    void dessinerReglement();
    void terminerIntro();                               // stops the intro and goes to the menu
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
    ParametresScreen m_parametresScreen;

    // Levels. Only level 1 exists for now (see Niveau1Screen.h to add the others).
    Niveau1Screen m_niveau1;
    NiveauScreen* m_niveauCourant;   // level being played (nullptr outside the JEU state)
    BossScreen m_boss;
};

#endif
