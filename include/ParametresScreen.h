#ifndef PARAMETRESSCREEN_H
#define PARAMETRESSCREEN_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"

class ParametresScreen
{
public:
    ParametresScreen(const sf::Font& font, const sf::Vector2u& windowSize);
    bool chargerRessources();

    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window, GameConfig& config);
    void update(const GameConfig& config);
    void draw(sf::RenderWindow& window) const;

private:
    const sf::Font& m_font;
    sf::Vector2u m_windowSize;

    sf::Texture m_bgTexture;
    sf::Sprite m_bgSprite;

    sf::Texture m_volumeTextures[7]; // 20, 30, 40, 50, 60, 70, 80
    sf::Sprite m_volumeSprite;
    sf::Text m_texteTaille;

    sf::FloatRect m_boutonMenu;
    sf::FloatRect m_boutonAppliquer;
    sf::FloatRect m_volumeMoins;
    sf::FloatRect m_volumePlus;
    sf::FloatRect m_zoneVolume;
    sf::FloatRect m_texteMoins;
    sf::FloatRect m_textePlus;
    sf::FloatRect m_zoneTexte;
};

#endif
