#include "../include/Game.h"
#include <array>
#include <iostream>

namespace
{
    // Les zones cliquables et les fonds utilisent le meme repere.
    const sf::Vector2f TAILLE_VUE(1920.f, 1080.f);

    const sf::FloatRect FLECHE_GAUCHE(247.f, 556.f, 98.f, 151.f);
    const sf::FloatRect FLECHE_DROITE(1594.f, 556.f, 97.f, 151.f);
    const std::array<sf::FloatRect, 5> CASES_NIVEAUX = {{
        {398.f, 374.f, 321.f, 216.f},
        {795.f, 374.f, 339.f, 216.f},
        {1207.f, 374.f, 340.f, 216.f},
        {592.f, 664.f, 339.f, 216.f},
        {1007.f, 664.f, 340.f, 216.f}
    }};
}

Game::Game()
    : m_window(sf::VideoMode::getDesktopMode(), "Dactylo Speed Simulator", sf::Style::Fullscreen)
    , m_etatActuel(INTRO)
    , m_difficulte(MOYEN)
    , m_numeroNiveau(0)
    , m_boutonJouer(783.f, 250.f, 330.f, 95.f)
    , m_boutonParametres(783.f, 370.f, 330.f, 95.f)
    , m_boutonQuitter(783.f, 490.f, 330.f, 95.f)
    , m_boutonRetour(228.f, 108.f, 240.f, 90.f)
    , m_parametresScreen(m_font, TAILLE_VUE)
{
}

void Game::adapterVue()
{
    const sf::Vector2u taille = m_window.getSize();
    if (taille.x == 0 || taille.y == 0)
    {
        return;
    }

    const float ratioEcran = static_cast<float>(taille.x) / taille.y;
    const float ratioVue = TAILLE_VUE.x / TAILLE_VUE.y;
    sf::FloatRect zone(0.f, 0.f, 1.f, 1.f);

    // Centrer le jeu sans etirer les boutons sur les ecrans autres que 16:9.
    if (ratioEcran > ratioVue)
    {
        zone.width = ratioVue / ratioEcran;
        zone.left = (1.f - zone.width) / 2.f;
    }
    else
    {
        zone.height = ratioEcran / ratioVue;
        zone.top = (1.f - zone.height) / 2.f;
    }

    sf::View vue(sf::FloatRect(0.f, 0.f, TAILLE_VUE.x, TAILLE_VUE.y));
    vue.setViewport(zone);
    m_window.setView(vue);
}

bool Game::Fond::charger(const char* chemin)
{
    if (!texture.loadFromFile(chemin))
    {
        std::cerr << "Impossible de charger " << chemin << std::endl;
        return false;
    }

    sprite.setTexture(texture);
    sprite.setScale(
        TAILLE_VUE.x / texture.getSize().x,
        TAILLE_VUE.y / texture.getSize().y
    );
    return true;
}

bool Game::init()
{
    adapterVue();
    m_window.setKeyRepeatEnabled(false);

    if (!m_menu.charger("ressources/fond.png") ||
        !m_selections[FACILE].charger("ressources/fond_level_facile.png") ||
        !m_selections[MOYEN].charger("ressources/fond_level_moyen.png") ||
        !m_selections[DIFFICILE].charger("ressources/fond_level_difficile.png") ||
        !m_jeu.charger("ressources/fond_level.png"))
    {
        return false;
    }

    if (!m_font.loadFromFile("ressources/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return false;
    }

    if (!m_parametresScreen.chargerRessources())
    {
        return false;
    }

    // Sans l'intro, le jeu reste jouable : on passe directement au menu.
    if (m_intro.charger("ressources/intro.mpg", "ressources/intro.ogg", TAILLE_VUE, m_font))
    {
        m_intro.demarrer(static_cast<float>(m_config.volumeApplique));
    }
    else
    {
        m_etatActuel = MENU;
    }

    return true;
}

void Game::run()
{
    while (m_window.isOpen())
    {
        processEvents();
        if (!m_window.isOpen())
        {
            break;
        }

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
            return;
        }

        if (event.type == sf::Event::Resized)
        {
            adapterVue();
        }
        else if (m_etatActuel == INTRO)
        {
            // Echap, Espace, Entree ou un clic sur le bouton "Passer" passent l'intro.
            const bool touchePasser = event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Escape ||
                 event.key.code == sf::Keyboard::Space ||
                 event.key.code == sf::Keyboard::Enter);

            if (event.type == sf::Event::MouseMoved)
            {
                const sf::Vector2i pixel(event.mouseMove.x, event.mouseMove.y);
                m_intro.survoler(m_window.mapPixelToCoords(pixel));
            }
            else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
                if (m_intro.clicSurPasser(m_window.mapPixelToCoords(pixel)))
                {
                    terminerIntro();
                }
            }
            else if (touchePasser)
            {
                terminerIntro();
            }
        }
        else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
        {
            if (m_etatActuel == MENU)
            {
                m_window.close();
                return;
            }

            m_etatActuel = (m_etatActuel == JEU) ? SELECTION_NIVEAU : MENU;
        }
        else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
        {
            const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
            if (m_window.getViewport(m_window.getView()).contains(pixel))
            {
                traiterClic(m_window.mapPixelToCoords(pixel));
                if (!m_window.isOpen())
                {
                    return;
                }
            }
        }
    }
}

void Game::traiterClic(const sf::Vector2f& souris)
{
    if (m_etatActuel == MENU)
    {
        if (m_boutonJouer.contains(souris))
        {
            m_difficulte = MOYEN;
            m_numeroNiveau = 0;
            m_etatActuel = SELECTION_NIVEAU;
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
    else if (m_etatActuel == SELECTION_NIVEAU)
    {
        traiterSelection(souris);
    }
    else if (m_etatActuel == PARAMETRES && m_parametresScreen.traiterClic(souris, m_config))
    {
        m_etatActuel = MENU;
    }
}

void Game::traiterSelection(const sf::Vector2f& souris)
{
    if (m_boutonRetour.contains(souris))
    {
        m_etatActuel = MENU;
        return;
    }

    if (m_difficulte != FACILE && FLECHE_GAUCHE.contains(souris))
    {
        m_difficulte = (m_difficulte == MOYEN) ? FACILE : MOYEN;
        return;
    }

    if (m_difficulte != DIFFICILE && FLECHE_DROITE.contains(souris))
    {
        m_difficulte = (m_difficulte == MOYEN) ? DIFFICILE : MOYEN;
        return;
    }

    for (std::size_t i = 0; i < CASES_NIVEAUX.size(); ++i)
    {
        if (CASES_NIVEAUX[i].contains(souris))
        {
            ouvrirNiveau(static_cast<int>(i) + 1);
            return;
        }
    }
}

void Game::ouvrirNiveau(int numero)
{
    m_numeroNiveau = numero;
    m_etatActuel = JEU;
}

void Game::terminerIntro()
{
    m_intro.arreter();
    m_etatActuel = MENU;
}

void Game::update()
{
    if (m_etatActuel == INTRO)
    {
        m_intro.update();
        if (m_intro.estFinie())
        {
            terminerIntro();
        }
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.update(m_config);
    }
}

void Game::render()
{
    m_window.clear(sf::Color::Black);

    if (m_etatActuel == INTRO)
    {
        m_intro.draw(m_window);
    }
    else if (m_etatActuel == MENU)
    {
        m_window.draw(m_menu.sprite);
    }
    else if (m_etatActuel == SELECTION_NIVEAU)
    {
        m_window.draw(m_selections[m_difficulte].sprite);
    }
    else if (m_etatActuel == JEU)
    {
        m_window.draw(m_jeu.sprite);
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.draw(m_window);
    }

    m_window.display();
}
