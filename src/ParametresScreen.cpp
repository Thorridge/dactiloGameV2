#include "ParametresScreen.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

ParametresScreen::ParametresScreen(const sf::Font& font, const sf::Vector2f& tailleVue)
    : m_font(font)
    , m_tailleVue(tailleVue)
    // Clickable zones (logical 1920 x 1080 coordinates)
    , m_boutonMenu(228.f, 102.f, 240.f, 90.f)
    , m_boutonAppliquer(1458.f, 102.f, 240.f, 90.f)
    , m_volumeMoins(470.f, 385.f, 170.f, 110.f)
    , m_volumePlus(1310.f, 385.f, 170.f, 110.f)
    , m_zoneVolume(660.f, 385.f, 620.f, 110.f)
    , m_texteMoins(470.f, 625.f, 170.f, 110.f)
    , m_textePlus(1310.f, 625.f, 170.f, 110.f)
    , m_zoneTexte(660.f, 625.f, 620.f, 110.f)
{
    m_texteTaille.setFont(m_font);
    m_texteTaille.setCharacterSize(55);
    m_texteTaille.setFillColor(sf::Color::Black);
}

bool ParametresScreen::chargerRessources()
{
    if (!m_bgTexture.loadFromFile("assets/images/fond_param.png"))
    {
        std::cout << "Impossible de charger fond_param.png" << std::endl;
        return false;
    }

    m_bgSprite.setTexture(m_bgTexture);
    m_bgSprite.setScale(
        m_tailleVue.x / m_bgTexture.getSize().x,
        m_tailleVue.y / m_bgTexture.getSize().y
    );

    // One image per volume level: volume_20.png ... volume_80.png
    for (int i = 0; i < 7; ++i)
    {
        int val = 20 + i * 10;
        std::ostringstream oss;
        oss << "assets/images/volume/volume_" << val << ".png";
        std::string chemin = oss.str();

        if (!m_volumeTextures[i].loadFromFile(chemin))
        {
            std::cout << "Impossible de charger " << chemin << std::endl;
            return false;
        }
    }

    return true;
}

bool ParametresScreen::traiterClic(const sf::Vector2f& souris, GameConfig& config)
{
    // Back to the menu: Game switches screen when we return true
    if (m_boutonMenu.contains(souris))
    {
        return true;
    }

    if (m_boutonAppliquer.contains(souris))
    {
        config.appliquer();
        std::cout << "PARAMETRES APPLIQUES" << std::endl;
    }
    else if (m_volumeMoins.contains(souris) && config.volume > 20)
    {
        config.volume -= 10;
    }
    else if (m_volumePlus.contains(souris) && config.volume < 80)
    {
        config.volume += 10;
    }
    else if (m_texteMoins.contains(souris) && config.tailleTexte > PETITE)
    {
        config.tailleTexte -= 1;
    }
    else if (m_textePlus.contains(souris) && config.tailleTexte < GRANDE)
    {
        config.tailleTexte += 1;
    }

    return false;
}

void ParametresScreen::update(const GameConfig& config)
{
    // Text size label, centered in its zone
    if (config.tailleTexte == PETITE)
    {
        m_texteTaille.setString("PETITE");
    }
    else if (config.tailleTexte == MOYENNE)
    {
        m_texteTaille.setString("MOYENNE");
    }
    else
    {
        m_texteTaille.setString("GRANDE");
    }

    const sf::FloatRect limites = m_texteTaille.getLocalBounds();
    m_texteTaille.setOrigin(
        limites.left + limites.width / 2.f,
        limites.top + limites.height / 2.f
    );
    m_texteTaille.setPosition(
        m_zoneTexte.left + m_zoneTexte.width / 2.f,
        m_zoneTexte.top + m_zoneTexte.height / 2.f
    );

    // Volume image matching the current volume (clamped to the 7 available images)
    int indexVolume = (config.volume - 20) / 10;
    if (indexVolume < 0)
    {
        indexVolume = 0;
    }
    if (indexVolume > 6)
    {
        indexVolume = 6;
    }

    // Scale the image to fit its zone (keeping the ratio) and center it
    const sf::Texture& tex = m_volumeTextures[indexVolume];
    m_volumeSprite.setTexture(tex);

    float scaleX = m_zoneVolume.width / static_cast<float>(tex.getSize().x);
    float scaleY = m_zoneVolume.height / static_cast<float>(tex.getSize().y);
    float scale = std::min(scaleX, scaleY) * 0.75f;

    m_volumeSprite.setScale(scale, scale);

    float largeurImage = tex.getSize().x * scale;
    float hauteurImage = tex.getSize().y * scale;

    m_volumeSprite.setPosition(
        m_zoneVolume.left + (m_zoneVolume.width - largeurImage) / 2.f,
        m_zoneVolume.top + (m_zoneVolume.height - hauteurImage) / 2.f
    );
}

void ParametresScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_bgSprite);
    window.draw(m_volumeSprite);
    window.draw(m_texteTaille);
}
