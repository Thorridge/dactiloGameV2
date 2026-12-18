#include "../include/Game.h"
#include <iostream>

Game::Game()
    : m_window(sf::VideoMode::getDesktopMode(), "Dactylo Speed Simulator", sf::Style::Fullscreen)
    , m_etatActuel(MENU)
    , m_boutonJouer(783.f, 250.f, 330.f, 95.f)
    , m_boutonParametres(783.f, 370.f, 330.f, 95.f)
    , m_boutonQuitter(783.f, 490.f, 330.f, 95.f)
    , m_boutonRetour(228.f, 108.f, 240.f, 90.f)
    , m_parametresScreen(m_font, m_window.getSize())
{
}

bool Game::init()
{
    if (!m_menuTexture.loadFromFile("bin/Debug/fond.png"))
    {
        std::cout << "Impossible de charger fond.png" << std::endl;
        return false;
    }

    m_menuSprite.setTexture(m_menuTexture);
    m_menuSprite.setScale(
        static_cast<float>(m_window.getSize().x) / m_menuTexture.getSize().x,
        static_cast<float>(m_window.getSize().y) / m_menuTexture.getSize().y
    );

    if (!m_levelTexture.loadFromFile("bin/Debug/fond_level.png"))
    {
        std::cout << "Impossible de charger fond_level.png" << std::endl;
        return false;
    }

    m_levelSprite.setTexture(m_levelTexture);
    m_levelSprite.setScale(
        static_cast<float>(m_window.getSize().x) / m_levelTexture.getSize().x,
        static_cast<float>(m_window.getSize().y) / m_levelTexture.getSize().y
    );

    if (!m_font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return false;
    }

    if (!m_parametresScreen.chargerRessources())
    {
        return false;
    }

    return true;
}

void Game::run()
{
    while (m_window.isOpen())
    {
        processEvents();
        update();
        render();
    }
}

void Game::processEvents()
{
    sf::Event event;
    while (m_window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            m_window.close();
        }

        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
        {
            if (m_etatActuel == MENU)
            {
                m_window.close();
            }
            else
            {
                m_etatActuel = MENU;
            }
        }

        if (m_etatActuel == MENU)
        {
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f souris = m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window));

                if (m_boutonJouer.contains(souris))
                {
                    m_etatActuel = LEVEL;
                }
                else if (m_boutonParametres.contains(souris))
                {
                    m_etatActuel = PARAMETRES;
                }
                else if (m_boutonQuitter.contains(souris))
                {
                    m_window.close();
                }
            }
        }
        else if (m_etatActuel == LEVEL)
        {
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f souris = m_window.mapPixelToCoords(sf::Mouse::getPosition(m_window));
                if (m_boutonRetour.contains(souris))
                {
                    m_etatActuel = MENU;
                }
            }
        }
        else if (m_etatActuel == PARAMETRES)
        {
            bool retourMenu = m_parametresScreen.handleEvent(event, m_window, m_config);
            if (retourMenu)
            {
                m_etatActuel = MENU;
            }
        }
    }
}

void Game::update()
{
    if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.update(m_config);
    }
}

void Game::render()
{
    m_window.clear();

    if (m_etatActuel == MENU)
    {
        m_window.draw(m_menuSprite);
    }
    else if (m_etatActuel == LEVEL)
    {
        m_window.draw(m_levelSprite);
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.draw(m_window);
    }

    m_window.display();
}
