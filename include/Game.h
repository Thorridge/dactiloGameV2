#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"
#include "IntroVideo.h"
#include "ParametresScreen.h"

class Game
{
public:
    Game();
    bool init();
    void run();

private:
    void adapterVue();
    void processEvents();
    void traiterClic(const sf::Vector2f& souris);
    void traiterSelection(const sf::Vector2f& souris);
    void ouvrirNiveau(int numero);
    void terminerIntro();
    void update();
    void render();

    sf::RenderWindow m_window;
    Etat m_etatActuel;
    Difficulte m_difficulte;
    int m_numeroNiveau;
    GameConfig m_config;
    sf::Font m_font;

    struct Fond
    {
        sf::Texture texture;
        sf::Sprite sprite;

        bool charger(const char* chemin);
    };

    Fond m_menu;
    Fond m_selections[NB_DIFFICULTES];
    Fond m_jeu;

    sf::FloatRect m_boutonJouer;
    sf::FloatRect m_boutonParametres;
    sf::FloatRect m_boutonQuitter;
    sf::FloatRect m_boutonRetour;

    ParametresScreen m_parametresScreen;
    IntroVideo m_intro;
};

#endif
