#ifndef PARAMETRESSCREEN_H
#define PARAMETRESSCREEN_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"

// Settings screen: volume and text size.
// All rectangles are expressed in the logical 1920 x 1080 coordinates (see Outils.h).
class ParametresScreen
{
public:
    ParametresScreen(const sf::Font& font, const sf::Vector2f& tailleVue);
    bool chargerRessources();
    void ouvrir(GameConfig& config);

    // Handles a click (already converted to logical coordinates).
    // Returns true when the player clicked on the "Menu" button.
    bool traiterClic(const sf::Vector2f& souris, GameConfig& config);
    void update(const GameConfig& config);
    void draw(sf::RenderWindow& window) const;

private:
    const sf::Font& m_font;
    sf::Vector2f m_tailleVue;

    sf::Texture m_bgTexture;
    sf::Sprite m_bgSprite;

    sf::Texture m_volumeTextures[7]; // 20, 30, 40, 50, 60, 70, 80
    sf::Sprite m_volumeSprite;
    sf::Text m_texteTaille;
    sf::Clock m_chronoConfirmation;
    bool m_confirmation = false;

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
