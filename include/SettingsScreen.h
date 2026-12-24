#ifndef SETTINGSSCREEN_H
#define SETTINGSSCREEN_H

#include <SFML/Graphics.hpp>
#include "GameConfig.h"

// Settings screen: volume and text size.
// All rectangles are expressed in the logical 1920 x 1080 coordinates (see ScreenUtils.h).
class SettingsScreen
{
public:
    SettingsScreen(const sf::Font& font, const sf::Vector2f& viewSize);
    bool loadResources();
    void open(GameConfig& config);

    // Handles a click (already converted to logical coordinates).
    // Returns true when the player clicked on the "Menu" button.
    bool handleClick(const sf::Vector2f& mousePosition, GameConfig& config);
    void update(const GameConfig& config);
    void draw(sf::RenderWindow& window) const;

private:
    const sf::Font& m_font;
    sf::Vector2f m_viewSize;

    sf::Texture m_bgTexture;
    sf::Sprite m_bgSprite;

    sf::Texture m_volumeTextures[7]; // 20, 30, 40, 50, 60, 70, 80
    sf::Sprite m_volumeSprite;
    sf::Text m_sizeLabel;
    sf::Clock m_confirmationClock;
    bool m_confirmation = false;

    sf::FloatRect m_menuButton;
    sf::FloatRect m_applyButton;
    sf::FloatRect m_volumeDown;
    sf::FloatRect m_volumeUp;
    sf::FloatRect m_volumeArea;
    sf::FloatRect m_sizeDown;
    sf::FloatRect m_sizeUp;
    sf::FloatRect m_textArea;
};

#endif
