#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"
#include "ParametresScreen.h"
#include "Niveau1Screen.h"

class Game
{
public:
    Game();
    bool init();
    void run();

private:
    void processEvents();
    void update();
    void render();
    void ouvrirNiveau(int numero);

    sf::RenderWindow m_window;
    Etat m_etatActuel;
    GameConfig m_config;
    sf::Font m_font;

    sf::Texture m_menuTexture;
    sf::Sprite m_menuSprite;

    sf::Texture m_levelTexture;
    sf::Sprite m_levelSprite;

    sf::FloatRect m_boutonJouer;
    sf::FloatRect m_boutonParametres;
    sf::FloatRect m_boutonQuitter;
    sf::FloatRect m_boutonRetour;
    sf::FloatRect m_boutonsNiveaux[5]; // boutons 1 à 5 de l'écran de sélection

    ParametresScreen m_parametresScreen;

    // Les niveaux. Pour en ajouter un : voir le mode d'emploi dans Niveau1Screen.h
    Niveau1Screen m_niveau1;
    NiveauScreen* m_niveauCourant; // le niveau affiché quand l'état est NIVEAU
};

#endif
