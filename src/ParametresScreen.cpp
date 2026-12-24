#include "ParametresScreen.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

SettingsScreen::SettingsScreen(const sf::Font& font, const sf::Vector2f& viewSize)
    : m_font(font)
    , m_viewSize(viewSize)
    // Clickable zones (logical 1920 x 1080 coordinates)
    , m_menuButton(228.f, 102.f, 240.f, 90.f)
    , m_applyButton(1454.f, 103.f, 255.f, 89.f)
    , m_volumeDown(470.f, 385.f, 170.f, 110.f)
    , m_volumeUp(1310.f, 385.f, 170.f, 110.f)
    , m_volumeArea(660.f, 385.f, 620.f, 110.f)
    , m_sizeDown(470.f, 625.f, 170.f, 110.f)
    , m_sizeUp(1310.f, 625.f, 170.f, 110.f)
    , m_textArea(660.f, 625.f, 620.f, 110.f)
{
    m_sizeLabel.setFont(m_font);
    m_sizeLabel.setFillColor(sf::Color::Black);
}

bool SettingsScreen::loadResources()
{
    if (!m_bgTexture.loadFromFile("assets/images/fond_param.png"))
    {
        std::cout << "Could not load fond_param.png" << std::endl;
        return false;
    }

    m_bgSprite.setTexture(m_bgTexture);
    m_bgSprite.setScale(
        m_viewSize.x / m_bgTexture.getSize().x,
        m_viewSize.y / m_bgTexture.getSize().y
    );

    // One image per volume level: volume_20.png ... volume_80.png
    for (int i = 0; i < 7; ++i)
    {
        int volumeLevel = 20 + i * 10;
        std::ostringstream oss;
        oss << "assets/images/volume/volume_" << volumeLevel << ".png";
        std::string path = oss.str();

        if (!m_volumeTextures[i].loadFromFile(path))
        {
            std::cout << "Could not load " << path << std::endl;
            return false;
        }
    }

    return true;
}

void SettingsScreen::open(GameConfig& config)
{
    config.discardChanges();
    m_confirmation = false;
    update(config);
}

bool SettingsScreen::handleClick(const sf::Vector2f& mousePosition, GameConfig& config)
{
    // Back to the menu: Game switches screen when we return true
    if (m_menuButton.contains(mousePosition))
    {
        return true;
    }

    if (m_applyButton.contains(mousePosition))
    {
        config.apply();
        m_confirmationClock.restart();
        m_confirmation = true;
    }
    else if (m_volumeDown.contains(mousePosition) && config.volume > 20)
    {
        config.volume -= 10;
    }
    else if (m_volumeUp.contains(mousePosition) && config.volume < 80)
    {
        config.volume += 10;
    }
    else if (m_sizeDown.contains(mousePosition) && config.textSize > SMALL)
    {
        config.textSize -= 1;
    }
    else if (m_sizeUp.contains(mousePosition) && config.textSize < LARGE)
    {
        config.textSize += 1;
    }

    return false;
}

void SettingsScreen::update(const GameConfig& config)
{
    if (m_confirmation && (m_confirmationClock.getElapsedTime().asSeconds() >= 2.f ||
        config.textSize != config.appliedTextSize || config.volume != config.appliedVolume))
    {
        m_confirmation = false;
    }

    // Text size label, centered in its area
    if (config.textSize == SMALL)
    {
        m_sizeLabel.setString("PETITE");
    }
    else if (config.textSize == NORMAL)
    {
        m_sizeLabel.setString("MOYENNE");
    }
    else
    {
        m_sizeLabel.setString("GRANDE");
    }

    m_sizeLabel.setCharacterSize(GameConfig::fontSize(config.textSize));
    const sf::FloatRect bounds = m_sizeLabel.getLocalBounds();
    m_sizeLabel.setOrigin(
        bounds.left + bounds.width / 2.f,
        bounds.top + bounds.height / 2.f
    );
    m_sizeLabel.setPosition(
        m_textArea.left + m_textArea.width / 2.f,
        m_textArea.top + m_textArea.height / 2.f
    );

    // Volume image matching the current volume (clamped to the 7 available images)
    int volumeIndex = (config.volume - 20) / 10;
    if (volumeIndex < 0)
    {
        volumeIndex = 0;
    }
    if (volumeIndex > 6)
    {
        volumeIndex = 6;
    }

    // Scale the image to fit its area (keeping the ratio) and center it
    const sf::Texture& tex = m_volumeTextures[volumeIndex];
    m_volumeSprite.setTexture(tex);

    float scaleX = m_volumeArea.width / static_cast<float>(tex.getSize().x);
    float scaleY = m_volumeArea.height / static_cast<float>(tex.getSize().y);
    float scale = std::min(scaleX, scaleY) * 0.75f;

    m_volumeSprite.setScale(scale, scale);

    float imageWidth = tex.getSize().x * scale;
    float imageHeight = tex.getSize().y * scale;

    m_volumeSprite.setPosition(
        m_volumeArea.left + (m_volumeArea.width - imageWidth) / 2.f,
        m_volumeArea.top + (m_volumeArea.height - imageHeight) / 2.f
    );
}

void SettingsScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_bgSprite);
    window.draw(m_volumeSprite);
    window.draw(m_sizeLabel);

    const sf::Vector2f center(m_viewSize.x / 2.f, 844.f);
    sf::Text message(L"Voici un exemple de texte à recopier.", m_font, m_sizeLabel.getCharacterSize());
    message.setFillColor(sf::Color(84, 40, 18));
    if (m_confirmation)
    {
        sf::RectangleShape panel({590.f, 98.f});
        panel.setOrigin(295.f, 49.f);
        panel.setPosition(center);
        panel.setFillColor(sf::Color(66, 39, 24));
        panel.setOutlineColor(sf::Color(236, 165, 66));
        panel.setOutlineThickness(5.f);
        window.draw(panel);

        message.setString(L"Paramètres appliqués");
        message.setCharacterSize(42);
        message.setStyle(sf::Text::Bold);
        message.setFillColor(sf::Color(255, 237, 193));
    }
    const auto messageBounds = message.getLocalBounds();
    message.setOrigin(messageBounds.left + messageBounds.width / 2.f, messageBounds.top + messageBounds.height / 2.f);
    message.setPosition(center);
    window.draw(message);
}
