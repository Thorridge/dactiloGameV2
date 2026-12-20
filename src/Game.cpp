#include "Game.h"
#include "Outils.h"
#include <cstdlib>
#include <ctime>
#include <iostream>

Game::Game()
    : m_window(sf::VideoMode::getDesktopMode(), "Dactylo Speed Simulator", sf::Style::Fullscreen)
    , m_etatActuel(MENU)
    , m_boutonJouer(783.f, 250.f, 330.f, 95.f)
    , m_boutonParametres(783.f, 370.f, 330.f, 95.f)
    , m_boutonQuitter(783.f, 490.f, 330.f, 95.f)
    , m_boutonRetour(228.f, 108.f, 240.f, 90.f)
    , m_parametresScreen(m_font, m_window.getSize())
    , m_niveau1(m_font, m_window.getSize())
    , m_niveauCourant(nullptr)
{
    m_window.setFramerateLimit(60);

    // Boutons 1 à 5 de l'écran de sélection (positions mesurées sur fond_level.png)
    const sf::Vector2u fenetre = m_window.getSize();
    m_boutonsNiveaux[0] = rectSurEcran(350.f, 268.f, 275.f, 182.f, fenetre);
    m_boutonsNiveaux[1] = rectSurEcran(693.f, 268.f, 295.f, 184.f, fenetre);
    m_boutonsNiveaux[2] = rectSurEcran(1052.f, 268.f, 294.f, 184.f, fenetre);
    m_boutonsNiveaux[3] = rectSurEcran(518.f, 518.f, 292.f, 185.f, fenetre);
    m_boutonsNiveaux[4] = rectSurEcran(878.f, 518.f, 292.f, 185.f, fenetre);
}

bool Game::init()
{
    std::srand(static_cast<unsigned>(std::time(nullptr))); // pour les textes tirés au hasard

    if (!m_menuTexture.loadFromFile("assets/images/fond.png"))
    {
        std::cout << "Impossible de charger fond.png" << std::endl;
        return false;
    }

    m_menuSprite.setTexture(m_menuTexture);
    m_menuSprite.setScale(
        static_cast<float>(m_window.getSize().x) / m_menuTexture.getSize().x,
        static_cast<float>(m_window.getSize().y) / m_menuTexture.getSize().y
    );

    if (!m_levelTexture.loadFromFile("assets/images/fond_level.png"))
    {
        std::cout << "Impossible de charger fond_level.png" << std::endl;
        return false;
    }

    m_levelSprite.setTexture(m_levelTexture);
    m_levelSprite.setScale(
        static_cast<float>(m_window.getSize().x) / m_levelTexture.getSize().x,
        static_cast<float>(m_window.getSize().y) / m_levelTexture.getSize().y
    );

    if (!m_font.loadFromFile("assets/fonts/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return false;
    }

    if (!m_parametresScreen.chargerRessources())
    {
        return false;
    }

    // Un niveau = un écran : on charge ses ressources ici (fond, police, textes)
    if (!m_niveau1.chargerRessources())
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
            else if (m_etatActuel == NIVEAU)
            {
                m_etatActuel = LEVEL; // depuis un niveau, Échap revient à la sélection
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
                else
                {
                    // Clic sur un des boutons 1 à 5
                    for (int i = 0; i < 5; ++i)
                    {
                        if (m_boutonsNiveaux[i].contains(souris))
                        {
                            ouvrirNiveau(i + 1);
                        }
                    }
                }
            }
        }
        else if (m_etatActuel == NIVEAU)
        {
            // Le niveau gère ses touches ; il répond true quand on clique sur "Retour"
            if (m_niveauCourant != nullptr && m_niveauCourant->handleEvent(event, m_window))
            {
                m_etatActuel = LEVEL;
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
    else if (m_etatActuel == NIVEAU)
    {
        if (m_niveauCourant != nullptr)
        {
            m_niveauCourant->draw(m_window);
        }
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.draw(m_window);
    }

    m_window.display();
}

// Ouvre le niveau demandé (1 à 5). Les niveaux pas encore créés sont ignorés.
void Game::ouvrirNiveau(int numero)
{
    switch (numero)
    {
    case 1:
        m_niveauCourant = &m_niveau1;
        break;
    // case 2:
    //     m_niveauCourant = &m_niveau2;
    //     break;
    default:
        return; // ce niveau n'existe pas encore : on ne fait rien
    }

    m_niveauCourant->demarrer(); // choisit un nouveau texte
    m_etatActuel = NIVEAU;
}
