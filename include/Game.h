#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"
#include "ParametresScreen.h"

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

    ParametresScreen m_parametresScreen;
};

#endif
