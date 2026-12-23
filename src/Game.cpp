#include "Game.h"
#include "Outils.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>

namespace
{
    const sf::FloatRect BOUTON_REGLES(1483.f, 106.f, 228.f, 89.f);
    // Coordinates in the original 1448 x 1086 artwork.
    const sf::FloatRect RETOUR_REGLEMENT(540.f, 882.f, 366.f, 122.f);

    // Clickable zones of the level selection screen (logical 1920 x 1080 coordinates,
    // see TAILLE_VUE in Outils.h): the two arrows that change the difficulty, then the
    // difficulty tabs, then the five level boxes (box number i opens level i + 1).
    const sf::FloatRect FLECHE_GAUCHE(247.f, 556.f, 98.f, 151.f);
    const sf::FloatRect FLECHE_DROITE(1594.f, 556.f, 97.f, 151.f);
    // Difficulty tabs, drawn above the level boxes. They cover the "Niveau actuel : ..."
    // banner that is part of the selection images. Positions measured on those images
    // (1672 x 941) and converted to the logical screen: 3 tabs of 206 x 98, 8 px apart.
    const std::array<sf::FloatRect, NB_DIFFICULTES> ONGLETS_DIFFICULTE = {{
        rectSurEcran(519.f, 192.f, 206.f, 98.f, sf::Vector2u(TAILLE_VUE)),
        rectSurEcran(733.f, 192.f, 206.f, 98.f, sf::Vector2u(TAILLE_VUE)),
        rectSurEcran(947.f, 192.f, 206.f, 98.f, sf::Vector2u(TAILLE_VUE))
    }};
    const char* const NOMS_DIFFICULTE[NB_DIFFICULTES] = {"Facile", "Moyen", "Difficile"};
    // ...and the five level boxes (box number i opens level i + 1)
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
    , m_etatActuel(INTRO)   // the game starts with the intro video
    , m_difficulte(MOYEN)
    , m_numeroNiveau(0)
    // Menu buttons (logical coordinates)
    , m_boutonJouer(783.f, 250.f, 330.f, 95.f)
    , m_boutonParametres(783.f, 370.f, 330.f, 95.f)
    , m_boutonQuitter(783.f, 490.f, 330.f, 95.f)
    , m_boutonRetour(228.f, 108.f, 240.f, 90.f)
    , m_parametresScreen(m_font, TAILLE_VUE)
    , m_niveau1(m_font, sf::Vector2u(TAILLE_VUE))
    , m_niveau2(m_font, sf::Vector2u(TAILLE_VUE))
    , m_niveau3(m_font, sf::Vector2u(TAILLE_VUE))
    , m_niveau4(m_font, sf::Vector2u(TAILLE_VUE))
    , m_niveau5(m_font, sf::Vector2u(TAILLE_VUE))
    , m_niveauCourant(nullptr)
{
}

void Game::adapterVue()
{
    const sf::Vector2u taille = m_window.getSize();
    if (taille.x == 0 || taille.y == 0)
    {
        return;
    }

    // Keep the 16:9 ratio of the logical screen
    const float ratioEcran = static_cast<float>(taille.x) / taille.y;
    const float ratioVue = TAILLE_VUE.x / TAILLE_VUE.y;
    sf::FloatRect zone(0.f, 0.f, 1.f, 1.f);

    // Center the game without stretching the buttons on screens that are not 16:9.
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

    // The view always covers 1920 x 1080 logical units; the viewport is the part of the
    // window where it is drawn (black bars around it when the ratio differs).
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
    // Stretch the image over the whole logical screen
    sprite.setScale(
        TAILLE_VUE.x / texture.getSize().x,
        TAILLE_VUE.y / texture.getSize().y
    );
    return true;
}

bool Game::init()
{
    adapterVue();
    m_window.setKeyRepeatEnabled(false);   // holding a key must not type the same letter again and again
    m_window.setFramerateLimit(60);
    std::srand(static_cast<unsigned int>(std::time(nullptr)));   // random texts differ at every launch

    if (!m_menu.charger("assets/images/fond.png") ||
        !m_selections[FACILE].charger("assets/images/fond_level_facile.png") ||
        !m_selections[MOYEN].charger("assets/images/fond_level_moyen.png") ||
        !m_selections[DIFFICILE].charger("assets/images/fond_level_difficile.png"))
    {
        return false;
    }

    chargerReglement();

    if (!m_font.loadFromFile("assets/fonts/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return false;
    }

    // Each screen loads its own images
    if (!m_parametresScreen.chargerRessources() ||
        !m_niveau1.chargerRessources() || !m_niveau2.chargerRessources() ||
        !m_niveau3.chargerRessources() || !m_niveau4.chargerRessources() ||
        !m_niveau5.chargerRessources())
    {
        return false;
    }

    // Without the intro the game is still playable: we go straight to the menu.
    if (m_intro.charger("assets/video/intro.mpg", "assets/video/intro.ogg", TAILLE_VUE, m_font))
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
        // State at the start of the event: a click that OPENS a level must not also
        // be sent to that level.
        const Etat etatAvant = m_etatActuel;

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
            // Escape, Space, Enter or a click on the "Passer" button skip the intro.
            const bool touchePasser = event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Escape ||
                 event.key.code == sf::Keyboard::Space ||
                 event.key.code == sf::Keyboard::Enter);

            if (event.type == sf::Event::MouseMoved)
            {
                const sf::Vector2i pixel(event.mouseMove.x, event.mouseMove.y);
                m_intro.survoler(m_window.mapPixelToCoords(pixel));   // hover effect on the button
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

            const bool retourSelection = m_etatActuel == JEU || m_etatActuel == REGLEMENT;
            m_etatActuel = retourSelection ? SELECTION_NIVEAU : MENU;
        }
        else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
        {
            const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
            // Ignore clicks in the black bars, then convert to logical coordinates
            if (m_window.getViewport(m_window.getView()).contains(pixel))
            {
                traiterClic(m_window.mapPixelToCoords(pixel));
                if (!m_window.isOpen())
                {
                    return;
                }
            }
        }

        // While playing, the level receives the events (typed letters, click on Retour).
        // It returns true when the player clicked on "Retour".
        if (etatAvant == JEU && m_etatActuel == JEU && m_niveauCourant != nullptr
            && m_niveauCourant->handleEvent(event, m_window))
        {
            m_etatActuel = SELECTION_NIVEAU;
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
    else if (m_etatActuel == REGLEMENT)
    {
        const sf::Vector2f point = m_reglement.sprite.getInverseTransform().transformPoint(souris);
        if (RETOUR_REGLEMENT.contains(point))
        {
            m_etatActuel = SELECTION_NIVEAU;
        }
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

    if (BOUTON_REGLES.contains(souris))
    {
        m_etatActuel = REGLEMENT;
        return;
    }

    // Click on one of the three tabs: choose that difficulty directly
    for (int i = 0; i < NB_DIFFICULTES; ++i)
    {
        if (ONGLETS_DIFFICULTE[i].contains(souris))
        {
            m_difficulte = static_cast<Difficulte>(i);
            return;
        }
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

// Starts level "numero". To add a level, add a case here (see Niveau1Screen.h).
// The difficulty (m_difficulte) chooses the texts and the constraints (see NiveauScreen.h).
void Game::ouvrirNiveau(int numero)
{
    switch (numero)
    {
    case 1:
        m_niveauCourant = &m_niveau1;
        break;
    case 2:
        m_niveauCourant = &m_niveau2;
        break;
    case 3:
        m_niveauCourant = &m_niveau3;
        break;
    case 4:
        m_niveauCourant = &m_niveau4;
        break;
    case 5:
        m_niveauCourant = &m_niveau5;
        break;
    default:
        std::cout << "Le niveau " << numero << " n'est pas encore disponible" << std::endl;
        return;   // stay on the selection screen
    }

    m_numeroNiveau = numero;
    m_niveauCourant->definirVolume(static_cast<float>(m_config.volumeApplique));
    m_niveauCourant->demarrer(m_difficulte);   // picks a new text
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
        m_intro.update();   // decodes the frames matching the sound position
        if (m_intro.estFinie())
        {
            terminerIntro();
        }
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.update(m_config);
    }
    else if (m_etatActuel == JEU && m_niveauCourant != nullptr)
    {
        m_niveauCourant->update();   // countdown
    }
}

void Game::chargerReglement()
{
    const char* chemin = "assets/images/fond_reglement.png";
    if (std::ifstream(chemin).good() && m_reglement.texture.loadFromFile(chemin))
    {
        m_reglement.texture.setSmooth(true);
        m_reglement.sprite.setTexture(m_reglement.texture);
    }

    // Centre le parchemin et conserve le meme repere pour le bouton Retour.
    const float echelle = std::min(TAILLE_VUE.x / 1448.f, TAILLE_VUE.y / 1086.f);
    m_reglement.sprite.setScale(echelle, echelle);
    m_reglement.sprite.setPosition((TAILLE_VUE.x - 1448.f * echelle) / 2.f,
                                    (TAILLE_VUE.y - 1086.f * echelle) / 2.f);
}

void Game::dessinerReglement()
{
    sf::RectangleShape voile(TAILLE_VUE);
    voile.setFillColor(sf::Color(0, 0, 0, 185));
    m_window.draw(voile);

    if (m_reglement.sprite.getTexture())
    {
        m_window.draw(m_reglement.sprite);
        return;
    }

    // Version lisible si le fichier PNG est absent.
    const sf::RenderStates repere(m_reglement.sprite.getTransform());
    const sf::Color brun(69, 32, 13);
    const sf::Color orClair(255, 190, 80);
    auto cadre = [&](sf::FloatRect zone, sf::Color fond, float bord)
    {
        sf::RectangleShape rect({zone.width, zone.height});
        rect.setPosition(zone.left, zone.top);
        rect.setFillColor(fond);
        rect.setOutlineColor(brun);
        rect.setOutlineThickness(bord);
        m_window.draw(rect, repere);
    };
    auto texte = [&](const wchar_t* contenu, float x, float y, unsigned int taille, bool titre)
    {
        sf::Text ligne(contenu, m_font, taille);
        ligne.setFillColor(brun);
        if (titre)
        {
            ligne.setStyle(sf::Text::Bold);
            const auto limites = ligne.getLocalBounds();
            ligne.setOrigin(limites.left + limites.width / 2.f, limites.top + limites.height / 2.f);
        }
        ligne.setPosition(x, y);
        m_window.draw(ligne, repere);
    };

    cadre({64, 55, 1320, 976}, orClair, 8);
    cadre({85, 76, 1278, 934}, sf::Color(255, 226, 179), 3);
    cadre({425, 93, 598, 108}, orClair, 4);
    texte(L"Règlement", 724, 147, 63, true);
    texte(L"Le but du jeu est simple : recopier un maximum de mots avant la fin\n"
          L"du temps imparti. Plus tu enchaînes les mots sans faire d'erreur, plus\n"
          L"ton combo augmente et plus tu gagnes de points. Pour débloquer le\n"
          L"niveau suivant, tu devras atteindre le score demandé.", 141, 229, 34, false);
    texte(L"Mécanismes des difficultés", 724, 451, 44, true);
    texte(L"Facile : les textes sont en anglais et des cheveux gênent ta lecture\n"
          L"à l'écran.", 141, 500, 33, false);
    texte(L"Moyen : les textes sont en français. Des fenêtres pop-up apparaissent\n"
          L"et un buzzer retentit en cas d'erreur.", 141, 602, 33, false);
    texte(L"Difficile : les textes sont en latin. Toutes les contraintes précédentes\n"
          L"se cumulent et chaque erreur te fait reculer de deux mots.", 141, 704, 33, false);
    texte(L"À toi de rester rapide, précis et concentré pour obtenir le meilleur score possible !",
          141, 819, 29, false);
    cadre(RETOUR_REGLEMENT, orClair, 5);
    texte(L"Retour", 723, 943, 56, true);
}

// Draws the three difficulty tabs; the chosen one is lighter, bigger and has a thicker border.
void Game::dessinerOngletsDifficulte()
{
    const sf::Color bois(190, 135, 75);
    const sf::Color boisChoisi(244, 200, 128);
    const sf::Color bord(90, 46, 16);
    const sf::Color couleurTexte(58, 26, 8);

    for (int i = 0; i < NB_DIFFICULTES; ++i)
    {
        const bool choisi = (i == m_difficulte);
        const sf::FloatRect zone = ONGLETS_DIFFICULTE[i];

        // Shadow, then the wooden board
        sf::FloatRect ombre = zone;
        ombre.left += 4.f;
        ombre.top += 6.f;
        sf::ConvexShape formeOmbre = formeRectArrondi(ombre, 18.f);
        formeOmbre.setFillColor(sf::Color(0, 0, 0, 90));
        m_window.draw(formeOmbre);

        sf::ConvexShape planche = formeRectArrondi(zone, 18.f);
        planche.setFillColor(choisi ? boisChoisi : bois);
        planche.setOutlineColor(bord);
        planche.setOutlineThickness(choisi ? 5.f : 3.f);
        m_window.draw(planche);

        // Label centered in the tab
        sf::Text texte(NOMS_DIFFICULTE[i], m_font, choisi ? 46 : 40);
        texte.setStyle(sf::Text::Bold);
        texte.setFillColor(couleurTexte);
        const sf::FloatRect bornes = texte.getLocalBounds();
        texte.setPosition(zone.left + (zone.width - bornes.width) / 2.f - bornes.left,
                          zone.top + (zone.height - bornes.height) / 2.f - bornes.top);
        m_window.draw(texte);
    }
}

void Game::render()
{
    m_window.clear(sf::Color::Black);   // the black bars around the view stay black

    if (m_etatActuel == INTRO)
    {
        m_intro.draw(m_window);
    }
    else if (m_etatActuel == MENU)
    {
        m_window.draw(m_menu.sprite);
    }
    else if (m_etatActuel == SELECTION_NIVEAU || m_etatActuel == REGLEMENT)
    {
        m_window.draw(m_selections[m_difficulte].sprite);
        if (m_etatActuel == REGLEMENT)
        {
            dessinerReglement();
        }
        else
        {
            dessinerOngletsDifficulte();
        }
    }
    else if (m_etatActuel == JEU && m_niveauCourant != nullptr)
    {
        m_niveauCourant->draw(m_window);
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.draw(m_window);
    }

    m_window.display();
}
