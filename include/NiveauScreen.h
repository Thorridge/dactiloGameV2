#include "NiveauScreen.h"
#include "Outils.h"
#include "TextLoader.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
    const float RETOUR_X = 731.f, RETOUR_Y = 106.f;
    const float TEXTE_X = 250.f, TEXTE_Y = 342.f, TEXTE_L = 1175.f, TEXTE_H = 285.f;
    const float TEMPS_X = 517.f, TEMPS_Y = 121.f, TEMPS_L = 173.f, TEMPS_H = 60.f;
    const float COMBO_X = 1278.f, COMBO_Y = 93.f, COMBO_L = 155.f, COMBO_H = 54.f;
    const float SCORE_X = 1278.f, SCORE_Y = 158.f, SCORE_L = 155.f, SCORE_H = 53.f;

    const float BARRE_X = 480.f, BARRE_Y = 751.f, BARRE_L = 940.f, BARRE_H = 18.f;
    const float ERREURS_X = 250.f, ERREURS_Y = 740.f;
    const float MESSAGE_CENTRE_X = 836.f;

    const float CHEVEU_X = 290.f, CHEVEU_Y = 350.f, CHEVEU_L = 1340.f;
    const float DELAI_POPUPS_DIFFICILE = 1.3f;

    const int POINTS_BASE_MOT = 10;
    const float DUREE_POPUP_COMBO = 1.6f;

    const sf::Color COULEUR_BRUN(95, 50, 20);
    const float TAILLE_TEXTE_MAX = 38.f;
    const float TAILLE_TEXTE_MIN = 18.f;

    // Indices correspondant à Game::Difficulte (FACILE=0, MOYEN=1, DIFFICILE=2)
    constexpr int DIFF_FACILE = 0;
    constexpr int DIFF_MOYEN = 1;
    constexpr int DIFF_DIFFICILE = 2;

    int calculerMultiplicateurCombo(int motsConsecutifs)
    {
        if (motsConsecutifs >= 8) return 5;
        if (motsConsecutifs >= 6) return 4;
        if (motsConsecutifs >= 4) return 3;
        if (motsConsecutifs >= 2) return 2;
        return 1;
    }

    float calculerFacteurMalus(int difficulte, int niveau)
    {
        float malusTotal = 0.f;
        if (difficulte == DIFF_MOYEN)
        {
            malusTotal += 0.10f;
        }
        else if (difficulte == DIFF_DIFFICILE)
        {
            malusTotal += 0.25f;
        }

        if (niveau > 1)
        {
            malusTotal += std::min(0.15f, (niveau - 1) * 0.03f);
        }

        return std::max(0.50f, 1.f - malusTotal);
    }
}

NiveauScreen::NiveauScreen(int numero, const sf::Font& font, const sf::Vector2u& windowSize)
    : m_numero(numero)
    , m_font(font)
    , m_windowSize(windowSize)
    , m_boutonRetour(0.f, 0.f, 0.f, 0.f)
    , m_zoneTexte(rectSurEcran(TEXTE_X, TEXTE_Y, TEXTE_L, TEXTE_H, windowSize))
    , m_champTemps(rectSurEcran(TEMPS_X, TEMPS_Y, TEMPS_L, TEMPS_H, windowSize))
    , m_champCombo(rectSurEcran(COMBO_X, COMBO_Y, COMBO_L, COMBO_H, windowSize))
    , m_champScore(rectSurEcran(SCORE_X, SCORE_Y, SCORE_L, SCORE_H, windowSize))
    , m_dernierTexte(-1)
    , m_difficulte(DIFF_MOYEN)
    , m_score(0)
    , m_combo(0)
    , m_typing(font)
    , m_popups(font, m_fontGras)
    , m_motsConsecutifs(0)
    , m_multiplicateurActuel(1)
    , m_popupComboActif(false)
    , m_popupComboEstPerte(false)
{
}

void NiveauScreen::definirVolume(float volume)
{
    m_buzzer.setVolume(volume);
}

bool NiveauScreen::chargerRessources()
{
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

    return chargerTextes("assets/textes.json", "facile", m_textes[DIFF_FACILE])
        && chargerTextes("assets/textes.json", "moyen", m_textes[DIFF_MOYEN])
        && chargerTextes("assets/textes.json", "difficile", m_textes[DIFF_DIFFICILE]);
}

void NiveauScreen::demarrer(int difficulte)
{
    m_difficulte = std::clamp(difficulte, DIFF_FACILE, DIFF_DIFFICILE);
    const std::vector<std::string>& textes = m_textes[m_difficulte];

    if (textes.empty())
    {
        return;
    }

    int index;
    do
    {
        index = std::rand() % static_cast<int>(textes.size());
    } while (textes.size() > 1 && index == m_dernierTexte);
    m_dernierTexte = index;

    float tailleImage = TAILLE_TEXTE_MAX;
    m_typing.definirTexte(textes[index], m_zoneTexte, taille(tailleImage));
    while (m_typing.getHauteurTexte() > m_zoneTexte.height && tailleImage > TAILLE_TEXTE_MIN)
    {
        tailleImage -= 2.f;
        m_typing.definirTexte(textes[index], m_zoneTexte, taille(tailleImage));
    }

    m_score = 0;
    m_combo = 0;
    m_motsConsecutifs = 0;
    m_multiplicateurActuel = 1;
    m_popupComboActif = false;

    m_typing.definirRecul(m_difficulte == DIFF_DIFFICILE);
    m_popups.demarrer(m_difficulte != DIFF_FACILE,
                      m_difficulte == DIFF_DIFFICILE ? DELAI_POPUPS_DIFFICILE : 1.f);

    onDemarrage();
}

void NiveauScreen::declencherPopupCombo(const sf::String& texte, bool estPerte)
{
    m_popupComboTexte = texte;
    m_popupComboEstPerte = estPerte;
    m_popupComboActif = true;
    m_horlogePopupCombo.restart();
}

void NiveauScreen::mettreAJourComboEtScore()
{
    const bool erreur = m_typing.consommerErreurSurvenue();
    const int motsValides = m_typing.consommerMotsValides();
    const float facteurMalus = calculerFacteurMalus(m_difficulte, m_numero);

    if (erreur)
    {
        const int ancienMult = m_multiplicateurActuel;
        m_motsConsecutifs = 0;
        m_combo = 0;
        m_multiplicateurActuel = 1;

        if (ancienMult > 1)
        {
            declencherPopupCombo(L"COMBO PERDU !", true);
        }
    }

    if (motsValides > 0)
    {
        for (int i = 0; i < motsValides; ++i)
        {
            ++m_motsConsecutifs;
            const int nouveauMult = calculerMultiplicateurCombo(m_motsConsecutifs);
            const int gainMot = static_cast<int>(std::round(POINTS_BASE_MOT * nouveauMult * facteurMalus));

            m_score += std::max(1, gainMot);
            m_combo = m_motsConsecutifs;

            if (nouveauMult > m_multiplicateurActuel)
            {
                m_multiplicateurActuel = nouveauMult;
                declencherPopupCombo(L"COMBO x" + std::to_wstring(m_multiplicateurActuel) + L" !", false);
            }
        }
    }
}

void NiveauScreen::update()
{
    if (!m_typing.estTermine() && !m_typing.estArrete() && tempsRestant() <= 0.f)
    {
        m_typing.arreter();
    }

    if (m_typing.estTermine() || m_typing.estArrete())
    {
        m_popups.vider();
    }
    else
    {
        m_popups.update(m_typing.getTemps());
    }

    if (m_popupComboActif && m_horlogePopupCombo.getElapsedTime().asSeconds() >= DUREE_POPUP_COMBO)
    {
        m_popupComboActif = false;
    }
}

bool NiveauScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        sf::Vector2f souris = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        if (m_popups.traiterClic(souris))
        {
            return false;
        }
        if (m_boutonRetour.contains(souris))
        {
            return true;
        }
    }

    if (event.type == sf::Event::TextEntered && event.text.unicode == 13
        && (m_typing.estTermine() || m_typing.estArrete()))
    {
        demarrer(m_difficulte);
        return false;
    }

    bool etaitTermine = m_typing.estTermine();
    const int erreursAvant = m_typing.getErreurs();
    m_typing.handleEvent(event);

    if (m_difficulte != DIFF_FACILE && m_typing.getErreurs() > erreursAvant)
    {
        m_buzzer.play();
    }

    mettreAJourComboEtScore();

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

    window.draw(m_cheveuSprite);
    m_popups.draw(window);
    dessinerPopupCombo(window);
}

void NiveauScreen::dessinerPopupCombo(sf::RenderWindow& window) const
{
    if (!m_popupComboActif)
    {
        return;
    }

    const sf::FloatRect cadre = rectSurEcran(1160.f, 232.f, 310.f, 76.f, m_windowSize);
    sf::RectangleShape fond(sf::Vector2f(cadre.width, cadre.height));
    fond.setPosition(cadre.left, cadre.top);
    fond.setFillColor(m_popupComboEstPerte ? sf::Color(175, 45, 45, 230) : sf::Color(45, 135, 65, 230));
    fond.setOutlineThickness(3.f);
    fond.setOutlineColor(sf::Color(255, 230, 170));
    window.draw(fond);

    sf::Text texte(m_popupComboTexte, m_fontGras, taille(30.f));
    texte.setFillColor(sf::Color::White);
    const sf::FloatRect bornes = texte.getLocalBounds();
    texte.setOrigin(bornes.left + bornes.width / 2.f, bornes.top + bornes.height / 2.f);
    texte.setPosition(cadre.left + cadre.width / 2.f, cadre.top + cadre.height / 2.f);
    window.draw(texte);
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

float NiveauScreen::tempsRestant() const
{
    float reste = tempsLimite() - m_typing.getTemps();
    return reste > 0.f ? reste : 0.f;
}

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

void NiveauScreen::dessinerChamps(sf::RenderWindow& window) const
{
    int secondes = static_cast<int>(std::ceil(tempsRestant()));
    dessinerTexteDansChamp(window, std::to_string(secondes) + " s", m_champTemps);

    const std::string comboLabel = std::to_string(m_combo) + " (x" + std::to_string(m_multiplicateurActuel) + ")";
    dessinerTexteDansChamp(window, comboLabel, m_champCombo);
    dessinerTexteDansChamp(window, std::to_string(m_score), m_champScore);
}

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

    sf::Text erreurs;
    erreurs.setFont(m_font);
    erreurs.setCharacterSize(taille(30.f));
    erreurs.setFillColor(COULEUR_BRUN);
    erreurs.setString("Erreurs : " + std::to_string(m_typing.getErreurs()));
    erreurs.setPosition(positionSurEcran(ERREURS_X, ERREURS_Y));
    window.draw(erreurs);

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
