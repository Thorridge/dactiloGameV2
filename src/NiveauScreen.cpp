#include "NiveauScreen.h"
#include "Outils.h"
#include "TextLoader.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
    // All the positions below were measured on the background image (1672 x 941).
    // They are converted automatically to the logical screen (see rectSurEcran).
    const int OBJECTIF = 400;
    const int POINTS_MOT = 5;
    const float COMBO_MAX = 3.f;

    std::string afficherNombre(float valeur)
    {
        const int entier = static_cast<int>(valeur);
        return std::to_string(entier) + (valeur > entier ? ",5" : "");
    }

    const float RETOUR_X = 731.f, RETOUR_Y = 106.f;                                       // top-left corner of the Retour button
    const float TEXTE_X = 250.f, TEXTE_Y = 342.f, TEXTE_L = 1175.f, TEXTE_H = 285.f;     // zone of the text to type (inside the big frame)
    const float TEMPS_X = 517.f, TEMPS_Y = 121.f, TEMPS_L = 173.f, TEMPS_H = 60.f;       // "Temps restant" field
    const float COMBO_X = 1278.f, COMBO_Y = 93.f, COMBO_L = 155.f, COMBO_H = 54.f;       // "Combo actuel" field
    const float SCORE_X = 1278.f, SCORE_Y = 158.f, SCORE_L = 155.f, SCORE_H = 53.f;      // "Score actuel" field

    // Lower frame (status bar): inside it x = 215..1458, y = 713..806
    const float BARRE_X = 480.f, BARRE_Y = 751.f, BARRE_L = 940.f, BARRE_H = 18.f;       // progress bar
    const float ERREURS_X = 250.f, ERREURS_Y = 740.f;                                    // "Erreurs : N"
    const float MESSAGE_CENTRE_X = 836.f;                                                // center of the frame (result message)

    // Hair, in logical coordinates: it crosses the whole text
    const float CHEVEU_X = 290.f, CHEVEU_Y = 350.f, CHEVEU_L = 1340.f;

    // The popups are a bit rarer in DIFFICILE, because going back two words is added to them
    const float DELAI_POPUPS_DIFFICILE = 1.3f;

    const sf::Color COULEUR_BRUN(95, 50, 20);

}

NiveauScreen::NiveauScreen(int numero, const sf::Font& font, const sf::Vector2u& windowSize)
    : m_numero(numero)
    , m_font(font)
    , m_windowSize(windowSize)
    , m_boutonRetour(0.f, 0.f, 0.f, 0.f)   // set in chargerRessources(), once the image size is known
    , m_zoneTexte(rectSurEcran(TEXTE_X, TEXTE_Y, TEXTE_L, TEXTE_H, windowSize))
    , m_champTemps(rectSurEcran(TEMPS_X, TEMPS_Y, TEMPS_L, TEMPS_H, windowSize))
    , m_champCombo(rectSurEcran(COMBO_X, COMBO_Y, COMBO_L, COMBO_H, windowSize))
    , m_champScore(rectSurEcran(SCORE_X, SCORE_Y, SCORE_L, SCORE_H, windowSize))
    , m_dernierTexte(-1)
    , m_difficulte(MOYEN)
    , m_typing(font)
    , m_popups(font, m_fontGras)
{
}

bool NiveauScreen::chargerRessources()
{
    // Background: stretched over the whole logical screen
    if (!m_fondTexture.loadFromFile("assets/images/fond_level.png"))
    {
        std::cout << "Impossible de charger fond_level.png" << std::endl;
        return false;
    }
    m_fondSprite.setTexture(m_fondTexture);
    m_fondSprite.setScale(
        static_cast<float>(m_windowSize.x) / m_fondTexture.getSize().x,
        static_cast<float>(m_windowSize.y) / m_fondTexture.getSize().y
    );

    // Retour button: a transparent PNG placed between the time box and the combo box.
    // The clickable rectangle is exactly the one covered by the image.
    if (!m_retourTexture.loadFromFile("assets/images/bouton_retour.png"))
    {
        std::cout << "Impossible de charger bouton_retour.png" << std::endl;
        return false;
    }
    m_boutonRetour = rectSurEcran(RETOUR_X, RETOUR_Y,
                                  static_cast<float>(m_retourTexture.getSize().x),
                                  static_cast<float>(m_retourTexture.getSize().y), m_windowSize);
    m_retourSprite.setTexture(m_retourTexture);
    m_retourSprite.setPosition(m_boutonRetour.left, m_boutonRetour.top);
    m_retourSprite.setScale(
        m_boutonRetour.width / m_retourTexture.getSize().x,
        m_boutonRetour.height / m_retourTexture.getSize().y
    );

    if (!m_fontGras.loadFromFile("assets/fonts/arialbd.ttf"))
    {
        std::cout << "Impossible de charger arialbd.ttf" << std::endl;
        return false;
    }

    // Constraints. The game stays playable if one of these files is missing.
    if (m_cheveuTexture.loadFromFile("assets/images/popUps/popUp_cheuveux.png"))
    {
        m_cheveuTexture.setSmooth(true);
        const float echelle = CHEVEU_L / m_cheveuTexture.getSize().x;
        m_cheveuSprite.setTexture(m_cheveuTexture, true);
        m_cheveuSprite.setScale(echelle, echelle);
        m_cheveuSprite.setPosition(CHEVEU_X, CHEVEU_Y);
    }
    else
    {
        std::cout << "Impossible de charger popUp_cheuveux.png" << std::endl;
    }

    if (m_buzzerSon.loadFromFile("assets/sounds/buzzer.wav"))
    {
        m_buzzer.setBuffer(m_buzzerSon);
    }
    else
    {
        std::cout << "Impossible de charger buzzer.wav" << std::endl;
    }

    m_popups.chargerRessources();

    // Texts of each difficulty (assets/textes.json)
    return chargerTextes("assets/textes.json", "facile", m_textes[FACILE])
        && chargerTextes("assets/textes.json", "moyen", m_textes[MOYEN])
        && chargerTextes("assets/textes.json", "difficile", m_textes[DIFFICILE]);
}

void NiveauScreen::demarrer(Difficulte difficulte, const GameConfig& config)
{
    m_difficulte = difficulte;
    const std::vector<std::string>& textes = m_textes[m_difficulte];

    if (textes.empty())
    {
        return;
    }

    // Pick a random text, different from the previous one when there are several
    int index;
    do
    {
        index = std::rand() % static_cast<int>(textes.size());
    } while (textes.size() > 1 && index == m_dernierTexte);
    m_dernierTexte = index;

    m_buzzer.setVolume(static_cast<float>(config.volumeApplique));
    m_typing.definirTexte(textes[index], m_zoneTexte, GameConfig::taillePolice(config.tailleAppliquee));

    m_score = 0.f;
    m_combo = 1.f;
    m_phase = Phase::Attente;


    m_typing.definirRecul(m_difficulte == DIFFICILE);
    m_popups.vider();
    m_buzzer.stop();

    onDemarrage();
}

void NiveauScreen::terminerDefi(Phase resultat)
{
    m_phase = resultat;
    m_typing.arreter();
    m_popups.vider();
    m_buzzer.stop();
    if (resultat == Phase::Reussi)
    {
        onTermine();
    }
}

void NiveauScreen::update()
{
    if (m_phase != Phase::EnCours)
    {
        return;
    }
    const float temps = m_typing.getTemps();
    if (temps >= tempsLimite())
    {
        terminerDefi(Phase::TempsEcoule);
        return;
    }
    m_popups.update(temps);
}

bool NiveauScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (m_phase == Phase::EnCours && tempsRestant() <= 0.f)
    {
        terminerDefi(Phase::TempsEcoule);
        return false;
    }
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        const auto souris = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        if (resultatVisible())
        {
            return boutonChoix().contains(souris);
        }
        return !m_popups.traiterClic(souris) && m_boutonRetour.contains(souris);
    }
    if (resultatVisible() || event.type != sf::Event::TextEntered)
    {
        return false;
    }

    const int erreursAvant = m_typing.getErreurs();
    m_typing.handleEvent(event);
    if (m_phase == Phase::Attente && m_typing.aCommence())
    {
        m_phase = Phase::EnCours;
        m_popups.demarrer(m_difficulte != FACILE,
                          m_difficulte == DIFFICILE ? DELAI_POPUPS_DIFFICILE : 1.f);
    }
    if (m_typing.getErreurs() > erreursAvant)
    {
        m_combo = 1.f;
        if (m_difficulte != FACILE && m_buzzer.getBuffer())
        {
            m_buzzer.play();
        }
    }
    if (event.text.unicode >= 32 && event.text.unicode != 127 && m_typing.validerMot())
    {
        m_score += POINTS_MOT * m_combo;
        m_combo = std::min(COMBO_MAX, m_combo + 0.5f);
    }

    if (m_score >= OBJECTIF)
    {
        terminerDefi(Phase::Reussi);
    }
    else if (m_typing.estTermine())
    {
        terminerDefi(Phase::TexteEpuise);
    }
    return false;
}

void NiveauScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_fondSprite);
    if (!resultatVisible())
    {
        window.draw(m_retourSprite);
    }

    dessinerChamps(window);
    m_typing.draw(window, m_phase == Phase::Attente);
    dessinerBarreEtat(window);

    dessinerSpecifique(window);

    if (m_phase != Phase::EnCours)
    {
        dessinerPanneau(window);
        return;
    }
    // Constraints, on top of everything
    if (m_difficulte != MOYEN)
    {
        window.draw(m_cheveuSprite);
    }
    m_popups.draw(window);
}

unsigned int NiveauScreen::taille(float tailleSurImage) const
{
    return static_cast<unsigned int>(tailleSurImage * m_windowSize.y / static_cast<float>(TAILLE_IMAGE_FOND.y));
}

sf::Vector2f NiveauScreen::positionSurEcran(float x, float y) const
{
    sf::FloatRect r = rectSurEcran(x, y, 0.f, 0.f, m_windowSize);
    return sf::Vector2f(r.left, r.top);
}

// Seconds left before the time limit (the timer starts at the first typed letter)
float NiveauScreen::tempsRestant() const
{
    float reste = tempsLimite() - m_typing.getTemps();
    return reste > 0.f ? reste : 0.f;
}

// Writes a value centered inside one of the empty fields of the background image
void NiveauScreen::dessinerTexteDansChamp(sf::RenderWindow& window, const std::string& valeur,
                                          const sf::FloatRect& champ) const
{
    sf::Text texte;
    texte.setFont(m_fontGras);
    texte.setCharacterSize(taille(38.f));
    texte.setFillColor(COULEUR_BRUN);
    texte.setString(valeur);

    sf::FloatRect limites = texte.getLocalBounds();
    texte.setOrigin(limites.left + limites.width / 2.f, limites.top + limites.height / 2.f);
    texte.setPosition(champ.left + champ.width / 2.f, champ.top + champ.height / 2.f);
    window.draw(texte);
}

// The three boxes at the top of the screen
void NiveauScreen::dessinerChamps(sf::RenderWindow& window) const
{
    // ceil: "90" is shown until one full second has passed, and "0" only when time is up
    int secondes = static_cast<int>(std::ceil(tempsRestant()));
    dessinerTexteDansChamp(window, std::to_string(secondes) + " s", m_champTemps);

    dessinerTexteDansChamp(window, "x" + afficherNombre(m_combo), m_champCombo);
    dessinerTexteDansChamp(window, afficherNombre(m_score), m_champScore);
}

// Writes a message centered horizontally in the lower frame
void NiveauScreen::dessinerMessageCentre(sf::RenderWindow& window, const sf::String& message,
                                         const sf::Font& font, float tailleImage, const sf::Color& couleur,
                                         float yImage) const
{
    sf::Text texte;
    texte.setFont(font);
    texte.setCharacterSize(taille(tailleImage));
    texte.setFillColor(couleur);
    texte.setString(message);
    sf::FloatRect limites = texte.getLocalBounds();
    texte.setOrigin(limites.left + limites.width / 2.f, 0.f);
    texte.setPosition(positionSurEcran(MESSAGE_CENTRE_X, yImage));
    window.draw(texte);
}

// Lower frame: errors + progress bar while playing, a message once the game is over
void NiveauScreen::dessinerBarreEtat(sf::RenderWindow& window) const
{
    // Errors on the left
    sf::Text erreurs;
    erreurs.setFont(m_font);
    erreurs.setCharacterSize(taille(30.f));
    erreurs.setFillColor(COULEUR_BRUN);
    erreurs.setString("Erreurs : " + std::to_string(m_typing.getErreurs()));
    erreurs.setPosition(positionSurEcran(ERREURS_X, ERREURS_Y));
    window.draw(erreurs);

    // Progress bar: fills up as the player types
    sf::FloatRect zone = rectSurEcran(BARRE_X, BARRE_Y, BARRE_L, BARRE_H, m_windowSize);

    sf::RectangleShape fond(sf::Vector2f(zone.width, zone.height));
    fond.setPosition(zone.left, zone.top);
    fond.setFillColor(sf::Color(225, 205, 170));
    fond.setOutlineThickness(2.f);
    fond.setOutlineColor(COULEUR_BRUN);
    window.draw(fond);

    const float progression = std::min(1.f, m_score / OBJECTIF);
    sf::RectangleShape rempli(sf::Vector2f(zone.width * progression, zone.height));
    rempli.setPosition(zone.left, zone.top);
    rempli.setFillColor(sf::Color(90, 160, 90));
    window.draw(rempli);
}

sf::FloatRect NiveauScreen::boutonChoix() const
{
    return rectSurEcran(600.f, 551.f, 472.f, 64.f, m_windowSize);
}

void NiveauScreen::dessinerPanneau(sf::RenderWindow& window) const
{
    const sf::Color encre(72, 36, 20);
    const sf::Color orClair(255, 195, 89);
    const sf::Color papier(255, 233, 190);
    const auto cadre = [&](sf::FloatRect zone, sf::Color couleur, float bord)
    {
        sf::RectangleShape forme({zone.width, zone.height});
        forme.setPosition(zone.left, zone.top);
        forme.setFillColor(couleur);
        forme.setOutlineColor(encre);
        forme.setOutlineThickness(bord);
        window.draw(forme);
    };
    const auto boite = [&](float x, float y, float l, float h, sf::Color couleur, float bord)
    {
        cadre(rectSurEcran(x, y, l, h, m_windowSize), couleur, bord);
    };
    const auto ligne = [&](const sf::String& texte, float y, float tailleTexte, bool gras)
    {
        dessinerMessageCentre(window, texte, gras ? m_fontGras : m_font,
                              tailleTexte, encre, y);
    };

    if (m_phase == Phase::Attente)
    {
        // Below the first line of the passage and above the progress bar.
        const unsigned int police = m_typing.taillePolice();
        const float pas = (police + 9.f) / (m_windowSize.y / float(TAILLE_IMAGE_FOND.y));
        const float haut = 402.f;
        const float titre = pas + 10.f;
        boite(245, haut, 1185, titre + 4 * pas + 14, papier, 4);
        boite(245, haut, 1185, titre, orClair, 3);

        const char* noms[] = {"Facile", "Moyen", "Difficile"};
        const wchar_t* langues[] = {
            L"Anglais. Un cheveu gêne la lecture.",
            L"Français. Clique sur les fenêtres et les insectes.",
            L"Latin. Attention au cheveu, aux fenêtres et aux insectes."
        };
        const wchar_t* erreurs[] = {
            L"Une erreur remet le combo à x1.",
            L"Une erreur déclenche le buzzer et remet le combo à x1.",
            L"Erreur : buzzer, recul de 2 mots et combo à x1."
        };
        dessinerRegle(window, sf::String("Niveau ") + std::to_string(m_numero) + " - " + noms[m_difficulte]
                      + L"    |    Objectif : " + std::to_string(OBJECTIF) + L" points    |    " + afficherNombre(tempsLimite()) + L" s",
                      m_fontGras, police + 4, encre, rectSurEcran(245, haut, 1185, titre, m_windowSize));
        const auto regle = [&](int rang, const sf::String& contenu, bool gras)
        {
            dessinerRegle(window, contenu, gras ? m_fontGras : m_font, police, encre,
                          rectSurEcran(245, haut + titre + 7 + rang * pas, 1185, pas, m_windowSize));
        };
        regle(0, langues[m_difficulte], false);
        regle(1, sf::String(std::to_string(POINTS_MOT)) + L" points par mot. Combo +0,5 jusqu'à x"
              + afficherNombre(COMBO_MAX) + L".", false);
        regle(2, erreurs[m_difficulte], false);
        regle(3, L"Écris pour démarrer ! Bats le chrono avant la fin du texte.", true);
        return;
    }

    const bool victoire = m_phase == Phase::Reussi;
    boite(0, 0, 1672, 941, sf::Color(30, 13, 5, 155), 0);
    boite(413, 291, 846, 359, papier, 5);
    boite(413, 291, 846, 82, victoire ? sf::Color(173, 219, 139) : sf::Color(255, 163, 126), 4);
    ligne(victoire ? L"Niveau réussi !" : L"Niveau perdu", 308, 38, true);
    if (victoire)
    {
        ligne(L"Bravo, tu as atteint l’objectif !", 405, 29, false);
    }
    else
    {
        ligne(m_phase == Phase::TempsEcoule ? L"Le temps s’est écoulé."
              : L"Fin du texte. Objectif non atteint.", 405, 29, false);
    }
    ligne(sf::String(L"Score : ") + afficherNombre(m_score) + " / " + std::to_string(OBJECTIF), 465, 34, true);
    cadre(boutonChoix(), orClair, 3);
    ligne(L"Retour au choix du niveau", 564, 27, true);
}
