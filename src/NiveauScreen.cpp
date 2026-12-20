#include "NiveauScreen.h"
#include "Outils.h"
#include "TextLoader.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <iomanip>

namespace
{
    // Toutes les positions ci-dessous sont mesurées sur l'image de fond (1672 x 941).
    // Elles sont converties automatiquement pour la résolution réelle de la fenêtre.
    const float RETOUR_X = 198.f, RETOUR_Y = 94.f, RETOUR_L = 214.f, RETOUR_H = 76.f;   // bouton Retour (dessiné dans le fond)
    const float TEXTE_X = 250.f, TEXTE_Y = 290.f, TEXTE_L = 1172.f, TEXTE_H = 330.f;     // zone du texte à taper
    const float TITRE_X = 836.f, TITRE_Y = 140.f;                                        // centre du bandeau de titre
    const float STATS_X = 1300.f, STATS_Y = 100.f;                                       // erreurs / temps (en haut à droite)
    const float BARRE_Y = 645.f, BARRE_H = 16.f;                                         // barre de progression
    const float RESULTAT_X = 836.f, RESULTAT_Y = 690.f;                                  // message de fin (centré)

    const sf::Color COULEUR_BRUN(95, 50, 20);

    // 12.3456 -> "12.3"
    std::string formater(float valeur, int decimales)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(decimales) << valeur;
        return oss.str();
    }
}

NiveauScreen::NiveauScreen(int numero, const sf::Font& font, const sf::Vector2u& windowSize)
    : m_numero(numero)
    , m_font(font)
    , m_windowSize(windowSize)
    , m_boutonRetour(rectSurEcran(RETOUR_X, RETOUR_Y, RETOUR_L, RETOUR_H, windowSize))
    , m_zoneTexte(rectSurEcran(TEXTE_X, TEXTE_Y, TEXTE_L, TEXTE_H, windowSize))
    , m_dernierTexte(-1)
    , m_typing(font)
{
}

bool NiveauScreen::chargerRessources()
{
    if (!m_fondTexture.loadFromFile("assets/images/fond_niveau.png"))
    {
        std::cout << "Impossible de charger fond_niveau.png" << std::endl;
        return false;
    }
    m_fondSprite.setTexture(m_fondTexture);
    m_fondSprite.setScale(
        static_cast<float>(m_windowSize.x) / m_fondTexture.getSize().x,
        static_cast<float>(m_windowSize.y) / m_fondTexture.getSize().y
    );

    if (!m_fontTitre.loadFromFile("assets/fonts/arialbd.ttf"))
    {
        std::cout << "Impossible de charger arialbd.ttf" << std::endl;
        return false;
    }

    // Titre centré sur le bandeau
    std::string texteTitre = titre();
    m_titre.setFont(m_fontTitre);
    m_titre.setString(sf::String::fromUtf8(texteTitre.begin(), texteTitre.end()));
    m_titre.setCharacterSize(taille(62.f));
    m_titre.setFillColor(COULEUR_BRUN);
    sf::FloatRect limites = m_titre.getLocalBounds();
    m_titre.setOrigin(limites.left + limites.width / 2.f, limites.top + limites.height / 2.f);
    m_titre.setPosition(positionSurEcran(TITRE_X, TITRE_Y));

    // Textes de ce niveau (assets/texts.json)
    return chargerTextesDuNiveau("assets/texts.json", m_numero, m_textes);
}

void NiveauScreen::demarrer()
{
    if (m_textes.empty())
    {
        return;
    }

    // Choisit un texte au hasard, différent du précédent s'il y en a plusieurs
    int index;
    do
    {
        index = std::rand() % static_cast<int>(m_textes.size());
    } while (m_textes.size() > 1 && index == m_dernierTexte);
    m_dernierTexte = index;

    m_typing.definirTexte(m_textes[index], m_zoneTexte, taille(38.f));
    onDemarrage();
}

bool NiveauScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    // Clic sur "Retour" : on prévient Game, qui change d'écran
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        sf::Vector2f souris = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        if (m_boutonRetour.contains(souris))
        {
            return true;
        }
    }

    // Texte terminé : la touche Entrée lance un nouveau texte
    if (event.type == sf::Event::TextEntered && event.text.unicode == 13 && m_typing.estTermine())
    {
        demarrer();
        return false;
    }

    // Tout le reste (les lettres tapées) est géré par le moteur de saisie
    bool etaitTermine = m_typing.estTermine();
    m_typing.handleEvent(event);
    if (!etaitTermine && m_typing.estTermine())
    {
        onTermine();
    }

    return false;
}

void NiveauScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_fondSprite);
    window.draw(m_titre);

    dessinerStats(window);
    m_typing.draw(window);
    dessinerProgression(window);

    if (m_typing.estTermine())
    {
        dessinerResultat(window);
    }

    dessinerSpecifique(window);
}

std::string NiveauScreen::titre() const
{
    return "Niveau " + std::to_string(m_numero);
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

// Erreurs et temps, en haut à droite
void NiveauScreen::dessinerStats(sf::RenderWindow& window) const
{
    sf::Text stats;
    stats.setFont(m_font);
    stats.setCharacterSize(taille(30.f));
    stats.setFillColor(COULEUR_BRUN);
    stats.setString("Erreurs : " + std::to_string(m_typing.getErreurs())
                    + "\nTemps : " + formater(m_typing.getTemps(), 1) + " s");
    stats.setPosition(positionSurEcran(STATS_X, STATS_Y));
    window.draw(stats);
}

// Barre sous le texte : se remplit au fur et à mesure de la saisie
void NiveauScreen::dessinerProgression(sf::RenderWindow& window) const
{
    sf::FloatRect zone = rectSurEcran(TEXTE_X, BARRE_Y, TEXTE_L, BARRE_H, m_windowSize);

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

// Message affiché quand le texte est terminé
void NiveauScreen::dessinerResultat(sf::RenderWindow& window) const
{
    sf::Text bravo;
    bravo.setFont(m_fontTitre);
    bravo.setCharacterSize(taille(44.f));
    bravo.setFillColor(sf::Color(30, 130, 50));
    bravo.setString(sf::String(L"Bravo !   ")
                    + std::to_string(static_cast<int>(m_typing.getMotsParMinute() + 0.5f)) + " mots/min   -   "
                    + std::to_string(m_typing.getErreurs()) + " erreur(s)");
    sf::FloatRect l1 = bravo.getLocalBounds();
    bravo.setOrigin(l1.left + l1.width / 2.f, 0.f);
    bravo.setPosition(positionSurEcran(RESULTAT_X, RESULTAT_Y));
    window.draw(bravo);

    sf::Text aide;
    aide.setFont(m_font);
    aide.setCharacterSize(taille(28.f));
    aide.setFillColor(COULEUR_BRUN);
    aide.setString(L"Entrée : nouveau texte   -   Échap : retour à la sélection");
    sf::FloatRect l2 = aide.getLocalBounds();
    aide.setOrigin(l2.left + l2.width / 2.f, 0.f);
    aide.setPosition(positionSurEcran(RESULTAT_X, RESULTAT_Y + 70.f));
    window.draw(aide);
}
