#include "../include/ParametresScreen.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

ParametresScreen::ParametresScreen(const sf::Font& font, const sf::Vector2u& windowSize)
    : m_font(font)
    , m_windowSize(windowSize)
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
    if (!m_bgTexture.loadFromFile("bin/Debug/fond_param.png"))
    {
        std::cout << "Impossible de charger fond_param.png" << std::endl;
        return false;
    }

    m_bgSprite.setTexture(m_bgTexture);
    m_bgSprite.setScale(
        static_cast<float>(m_windowSize.x) / m_bgTexture.getSize().x,
        static_cast<float>(m_windowSize.y) / m_bgTexture.getSize().y
    );

    for (int i = 0; i < 7; ++i)
    {
        int val = 20 + i * 10;
        std::ostringstream oss;
        oss << "bin/Debug/volume/volume_" << val << ".png";
        std::string chemin = oss.str();

        if (!m_volumeTextures[i].loadFromFile(chemin))
        {
            std::cout << "Impossible de charger " << chemin << std::endl;
            return false;
        }
    }

    return true;
}

bool ParametresScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window, GameConfig& config)
{
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        sf::Vector2f souris = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        if (m_boutonMenu.contains(souris))
        {
            return true;
        }

        if (m_boutonAppliquer.contains(souris))
        {
            config.appliquer();
            std::cout << "PARAMETRES APPLIQUES" << std::endl;
        }

        if (m_volumeMoins.contains(souris))
        {
            config.volume -= 10;
            if (config.volume < 20)
            {
                config.volume = 20;
            }
        }

        if (m_volumePlus.contains(souris))
        {
            config.volume += 10;
            if (config.volume > 80)
            {
                config.volume = 80;
            }
        }

        if (m_texteMoins.contains(souris))
        {
            config.tailleTexte--;
            if (config.tailleTexte < PETITE)
            {
                config.tailleTexte = PETITE;
            }
        }

        if (m_textePlus.contains(souris))
        {
            config.tailleTexte++;
            if (config.tailleTexte > GRANDE)
            {
                config.tailleTexte = GRANDE;
            }
        }
    }

    return false;
}

void ParametresScreen::update(const GameConfig& config)
{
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

    m_texteTaille.setPosition(
        m_zoneTexte.left + 150.f,
        m_zoneTexte.top + 15.f
    );

    int indexVolume = (config.volume - 20) / 10;
    if (indexVolume < 0)
    {
        indexVolume = 0;
    }
    if (indexVolume > 6)
    {
        indexVolume = 6;
    }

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
