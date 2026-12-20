#ifndef NIVEAUSCREEN_H
#define NIVEAUSCREEN_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "TypingTest.h"

// =============================================================================
// NiveauScreen = la BASE de tous les niveaux.
//
// Un niveau, c'est un écran avec :
//   - un décor (assets/images/fond_niveau.png) et un titre "Niveau N"
//   - un bouton "Retour" (dessiné dans l'image de fond) pour revenir à la sélection
//   - un texte à taper, tiré au hasard dans assets/texts.json parmi les textes de CE niveau
//   - les stats : erreurs, temps, barre de progression, puis résultat à la fin
//
// Tout ça est déjà fait ici. Pour créer un nouveau niveau, on ne réécrit rien :
// on copie Niveau1Screen.h (voir ce fichier) et on ajoute des textes dans le JSON.
// Les particularités d'un niveau se mettent dans les "points d'extension" (virtual)
// de la section protected.
// =============================================================================
class NiveauScreen
{
public:
    // numero = numéro du niveau (1, 2, 3...). Il sert à choisir les textes dans le JSON.
    NiveauScreen(int numero, const sf::Font& font, const sf::Vector2u& windowSize);
    virtual ~NiveauScreen() {}

    // Charge le fond, la police du titre et les textes. À appeler une fois, au lancement.
    bool chargerRessources();

    // À appeler à chaque fois que le joueur ENTRE dans le niveau : choisit un nouveau texte.
    void demarrer();

    // Retourne true si le joueur a cliqué sur "Retour".
    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    void draw(sf::RenderWindow& window) const;

protected:
    // ---- Points d'extension : à redéfinir (override) dans un niveau spécial ----

    // Titre affiché sur le bandeau. Par défaut : "Niveau N".
    virtual std::string titre() const;

    // Appelé au début de chaque partie (après le choix du texte).
    virtual void onDemarrage() {}

    // Appelé une seule fois, au moment où le joueur finit le texte.
    virtual void onTermine() {}

    // Pour dessiner un élément en plus (décor, compte à rebours, vies...). Dessiné en dernier.
    virtual void dessinerSpecifique(sf::RenderWindow& window) const { (void)window; }

    // Accès en lecture pour les niveaux spéciaux
    int numero() const { return m_numero; }
    const TypingTest& typing() const { return m_typing; }
    unsigned int taille(float tailleSurImage) const;  // taille de police adaptée à la fenêtre
    sf::Vector2f positionSurEcran(float x, float y) const; // position mesurée sur l'image -> écran

private:
    void dessinerStats(sf::RenderWindow& window) const;
    void dessinerProgression(sf::RenderWindow& window) const;
    void dessinerResultat(sf::RenderWindow& window) const;

    int m_numero;
    const sf::Font& m_font;
    sf::Vector2u m_windowSize;

    sf::Font m_fontTitre;
    sf::Texture m_fondTexture;
    sf::Sprite m_fondSprite;
    sf::Text m_titre;

    sf::FloatRect m_boutonRetour;
    sf::FloatRect m_zoneTexte;

    std::vector<std::string> m_textes;
    int m_dernierTexte;

    TypingTest m_typing;
};

#endif
