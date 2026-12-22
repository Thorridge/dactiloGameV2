#include "NiveauScreen.h"
#include "Outils.h"
#include "TextLoader.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
    // All the positions below were measured on the background image (1672 x 941).
    // They are converted automatically to the logical screen (see rectSurEcran).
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

    const float TAILLE_TEXTE_MAX = 38.f;   // font size (image pixels) tried first for the text
    const float TAILLE_TEXTE_MIN = 18.f;   // we never go below this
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
    , m_score(0)
    , m_combo(0)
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

void NiveauScreen::demarrer(Difficulte difficulte)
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

    // Try the biggest font first; if the wrapped text is taller than the frame,
    // make the font smaller until it fits (a long text must never leave the frame).
    float tailleImage = TAILLE_TEXTE_MAX;
    m_typing.definirTexte(textes[index], m_zoneTexte, taille(tailleImage));
    while (m_typing.getHauteurTexte() > m_zoneTexte.height && tailleImage > TAILLE_TEXTE_MIN)
    {
        tailleImage -= 2.f;
        m_typing.definirTexte(textes[index], m_zoneTexte, taille(tailleImage));
    }

    // The score and the combo restart from zero with every new text.
    // (Placeholder: when the real rules exist, decide here what must be kept.)
    m_score = 0;
    m_combo = 0;

    // Constraints of the difficulty (the hair is always there, see draw())
    m_typing.definirRecul(m_difficulte == DIFFICILE);
    m_popups.demarrer(m_difficulte != FACILE, m_difficulte == DIFFICILE ? DELAI_POPUPS_DIFFICILE : 1.f);

    onDemarrage();
}

void NiveauScreen::update()
{
    // Time is up: freeze the typing. The player must press Enter to try again.
    if (!m_typing.estTermine() && !m_typing.estArrete() && tempsRestant() <= 0.f)
    {
        m_typing.arreter();
    }

    if (m_typing.estTermine() || m_typing.estArrete())
    {
        m_popups.vider();   // the result must be readable
    }
    else
    {
        m_popups.update(m_typing.getTemps());
    }
}

bool NiveauScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    // Click on "Retour": we tell Game, which changes the screen
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        // mapPixelToCoords takes the view (letterboxing) into account
        sf::Vector2f souris = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        // The popups are drawn on top of everything, so they receive the click first
        if (m_popups.traiterClic(souris))
        {
            return false;
        }
        if (m_boutonRetour.contains(souris))
        {
            return true;
        }
    }

    // Text finished or time over: the Enter key starts a new text
    if (event.type == sf::Event::TextEntered && event.text.unicode == 13
        && (m_typing.estTermine() || m_typing.estArrete()))
    {
        demarrer(m_difficulte);
        return false;
    }

    // Everything else (the typed letters) is handled by the typing engine
    bool etaitTermine = m_typing.estTermine();
    const int erreursAvant = m_typing.getErreurs();
    m_typing.handleEvent(event);
    if (m_difficulte != FACILE && m_typing.getErreurs() > erreursAvant)
    {
        m_buzzer.play();   // restarts from the beginning if it was already playing
    }
    if (!etaitTermine && m_typing.estTermine())
    {
        onTermine();
    }

    return false;
}

void NiveauScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_fondSprite);
    window.draw(m_retourSprite);

    dessinerChamps(window);
    m_typing.draw(window);
    dessinerBarreEtat(window);

    dessinerSpecifique(window);

    // Constraints, on top of everything
    window.draw(m_cheveuSprite);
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

    // Placeholders: they only show m_combo and m_score (always 0 for now)
    dessinerTexteDansChamp(window, std::to_string(m_combo), m_champCombo);
    dessinerTexteDansChamp(window, std::to_string(m_score), m_champScore);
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
    if (m_typing.estTermine())
    {
        dessinerMessageCentre(window,
            sf::String(L"Bravo !   ")
                + std::to_string(static_cast<int>(m_typing.getMotsParMinute() + 0.5f)) + " mots/min   -   "
                + std::to_string(m_typing.getErreurs()) + " erreur(s)",
            m_fontGras, 34.f, sf::Color(30, 130, 50), 722.f);
        dessinerMessageCentre(window, L"Entrée : nouveau texte   -   Échap : retour à la sélection",
            m_font, 24.f, COULEUR_BRUN, 770.f);
        return;
    }

    if (m_typing.estArrete())
    {
        dessinerMessageCentre(window, L"Temps écoulé !", m_fontGras, 34.f, sf::Color(200, 40, 40), 722.f);
        dessinerMessageCentre(window, L"Entrée : réessayer   -   Échap : retour à la sélection",
            m_font, 24.f, COULEUR_BRUN, 770.f);
        return;
    }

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

    sf::RectangleShape rempli(sf::Vector2f(zone.width * m_typing.getProgression(), zone.height));
    rempli.setPosition(zone.left, zone.top);
    rempli.setFillColor(sf::Color(90, 160, 90));
    window.draw(rempli);
}
