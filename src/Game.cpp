#include "Game.h"
#include "Outils.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>
#include <typeinfo>

namespace
{
    // Door on the right of the menu (logical coordinates): entrance of the final boss
    const sf::FloatRect BOSS_DOOR(1450.f, 170.f, 235.f, 520.f);

    // Shortcut for the presentation: 3 clicks on the pile of books unlock the 15 levels
    // and the door of the final boss (nothing is started: the player chooses where to go)
    const sf::FloatRect BOOK_PILE(1062.f, 722.f, 240.f, 166.f);

    const sf::FloatRect BOUTON_REGLES(1483.f, 106.f, 228.f, 89.f);
    // Coordinates in the original 1448 x 1086 artwork.
    const sf::FloatRect RETOUR_REGLEMENT(540.f, 882.f, 366.f, 122.f);

    // Clickable zones of the level selection screen (logical 1920 x 1080 coordinates,
    // see TAILLE_VUE in Outils.h): the two arrows that change the difficulty, then the
    // five level boxes (box number i opens level i + 1).
    const sf::FloatRect FLECHE_GAUCHE(247.f, 556.f, 98.f, 151.f);
    const sf::FloatRect FLECHE_DROITE(1594.f, 556.f, 97.f, 151.f);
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
    , m_difficulte(FACILE)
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
    , m_boss(m_font, sf::Vector2u(TAILLE_VUE))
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
        !m_niveau5.chargerRessources() || !m_boss.loadResources())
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

    // Same for Orlando's video: without it, the boss fight starts directly.
    m_videoBossChargee = m_videoBoss.charger("assets/video/boss.mpg", "assets/video/boss.ogg", TAILLE_VUE, m_font);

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
        else if (videoEnCours())
        {
            // Escape, Space, Enter or a click on the "Passer" button skip the video.
            const bool touchePasser = event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Escape ||
                 event.key.code == sf::Keyboard::Space ||
                 event.key.code == sf::Keyboard::Enter);

            if (event.type == sf::Event::MouseMoved)
            {
                const sf::Vector2i pixel(event.mouseMove.x, event.mouseMove.y);
                videoCourante().survoler(m_window.mapPixelToCoords(pixel));   // hover effect on the button
            }
            else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
                if (videoCourante().clicSurPasser(m_window.mapPixelToCoords(pixel)))
                {
                    terminerVideo();
                }
            }
            else if (touchePasser)
            {
                m_ignorerTexte = true;
                terminerVideo();
            }
        }
        else if (m_etatActuel == BOSS && m_ignorerTexte && event.type == sf::Event::TextEntered)
        {
            // Character of the Space or Enter key that has just skipped the video
            m_ignorerTexte = false;
        }
        else if (m_etatActuel == BOSS)
        {
            if (event.type == sf::Event::KeyPressed || event.type == sf::Event::KeyReleased)
            {
                m_ignorerTexte = false;
            }

            // The boss handles Escape itself: leaving the fight costs an attempt
            if (m_boss.handleEvent(event))
            {
                leaveBoss();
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
        if (etatAvant == JEU && m_etatActuel == JEU && m_niveauCourant)
        {
            const bool retour = m_niveauCourant->handleEvent(event, m_window);
            if (m_niveauCourant->reussi() && m_numeroNiveau > m_reussis[m_difficulte])
            {
                m_reussis[m_difficulte] = m_numeroNiveau;
            }
            if (retour)
            {
                m_etatActuel = SELECTION_NIVEAU;
            }
        }
    }
}

void Game::traiterClic(const sf::Vector2f& souris)
{
    if (m_etatActuel == MENU)
    {
        if (BOOK_PILE.contains(souris))
        {
            if (++m_bookPileClicks == 3)
            {
                m_bookPileClicks = 0;
                unlockEverything();
            }
            return;
        }
        m_bookPileClicks = 0;
        if (m_boutonJouer.contains(souris))
        {
            m_difficulte = FACILE;
            m_numeroNiveau = 0;
            m_etatActuel = SELECTION_NIVEAU;
        }
        else if (m_boutonParametres.contains(souris))
        {
            m_parametresScreen.ouvrir(m_config);
            m_etatActuel = PARAMETRES;
        }
        else if (m_boutonQuitter.contains(souris))
        {
            m_window.close();
        }
        else if (BOSS_DOOR.contains(souris) && areAllLevelsCompleted())
        {
            openBoss();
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
    if (numero > m_reussis[m_difficulte] + 1)
    {
        return;
    }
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
    // Introspection: the static type of the pointer is NiveauScreen, but typeid gives the
    // real class of the object at run time (it works because NiveauScreen is polymorphic).
    std::cout << "Level opened: " << typeid(*m_niveauCourant).name() << std::endl;
    m_niveauCourant->demarrer(m_difficulte, m_config);   // picks a new text
    m_etatActuel = JEU;
}

bool Game::areAllLevelsCompleted() const
{
    return std::all_of(m_reussis.begin(), m_reussis.end(),
        [](int n) { return n == static_cast<int>(CASES_NIVEAUX.size()); });
}

void Game::unlockEverything()
{
    m_reussis.fill(static_cast<int>(CASES_NIVEAUX.size()));
}

void Game::openBoss()
{
    // Orlando announces three attempts: his video is only shown before the first one.
    if (m_videoBossChargee && m_boss.isNewSeries())
    {
        m_videoBoss.demarrer(static_cast<float>(m_config.volumeApplique));
        m_etatActuel = VIDEO_BOSS;
        return;
    }

    startBossFight();
}

void Game::startBossFight()
{
    m_boss.start(m_config.facteurTexte());
    m_etatActuel = BOSS;
}

void Game::leaveBoss()
{
    if (m_boss.isGameOver())
    {
        m_reussis.fill(0);
    }
    m_etatActuel = MENU;
}

void Game::dessinerProgression()
{
    const sf::Color brun(69, 34, 18);
    auto badge = [&](float x, float y, float largeur, sf::String texte, sf::Color couleur)
    {
        auto fond = formeRectArrondi({x - largeur / 2.f, y - 22.f, largeur, 44.f}, 15.f);
        fond.setFillColor(couleur);
        fond.setOutlineColor(brun);
        fond.setOutlineThickness(3.f);
        m_window.draw(fond);
        sf::Text label(texte, m_font, 24);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(brun);
        const auto r = label.getLocalBounds();
        label.setOrigin(r.left + r.width / 2.f, r.top + r.height / 2.f);
        label.setPosition(x, y);
        m_window.draw(label);
    };

    const sf::Color vert(181, 224, 139), orClair(255, 202, 106), sable(245, 220, 189);
    if (m_etatActuel == MENU)
    {
        const int total = m_reussis[FACILE] + m_reussis[MOYEN] + m_reussis[DIFFICILE];
        if (areAllLevelsCompleted())
            badge(1568, 632, 224, L"Boss final", vert);
        else
            badge(1568, 632, 224, sf::String("Boss : ") + std::to_string(total) + " / 15", sable);
        return;
    }
    const int faits = m_reussis[m_difficulte];
    for (std::size_t i = 0; i < CASES_NIVEAUX.size(); ++i)
    {
        const auto& zone = CASES_NIVEAUX[i];
        const float x = zone.left + zone.width / 2.f;
        const float y = zone.top + zone.height - 25.f;
        if (static_cast<int>(i) < faits)
            badge(x, y, 168, L"Réussi", vert);
        else if (static_cast<int>(i) == faits)
            badge(x, y, 168, L"Jouer", orClair);
        else
            badge(x, y, 168, L"Verrouillé", sable);
    }
}

void Game::terminerVideo()
{
    videoCourante().arreter();
    if (m_etatActuel == VIDEO_BOSS)
    {
        startBossFight();
    }
    else
    {
        m_etatActuel = MENU;
    }
}

void Game::update()
{
    if (videoEnCours())
    {
        videoCourante().update();   // decodes the frames matching the sound position
        if (videoCourante().estFinie())
        {
            terminerVideo();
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
    else if (m_etatActuel == BOSS)
    {
        m_boss.update();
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

void Game::render()
{
    m_window.clear(sf::Color::Black);   // the black bars around the view stay black

    if (videoEnCours())
    {
        videoCourante().draw(m_window);
    }
    else if (m_etatActuel == MENU)
    {
        m_window.draw(m_menu.sprite);
        dessinerProgression();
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
            dessinerProgression();
        }
    }
    else if (m_etatActuel == JEU && m_niveauCourant != nullptr)
    {
        m_niveauCourant->draw(m_window);
    }
    else if (m_etatActuel == BOSS)
    {
        m_boss.draw(m_window);
    }
    else if (m_etatActuel == PARAMETRES)
    {
        m_parametresScreen.draw(m_window);
    }

    m_window.display();
}