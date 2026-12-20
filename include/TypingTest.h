#ifndef TYPINGTEST_H
#define TYPINGTEST_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// =============================================================================
// TypingTest = le "moteur" de saisie. Il est identique pour TOUS les niveaux.
//
// Il s'occupe de :
//   - afficher un texte à taper, avec retour à la ligne automatique
//   - lire les touches tapées par le joueur (événement TextEntered de SFML)
//   - colorer chaque lettre : vert = bonne, rouge = fausse
//   - compter les erreurs et mesurer le temps
//
// Il ne dessine PAS le décor, le titre ni les boutons : c'est le rôle de
// NiveauScreen (le fond et les boutons changent d'un niveau à l'autre).
// =============================================================================
class TypingTest
{
public:
    explicit TypingTest(const sf::Font& font);

    // Prépare un nouveau texte. "zone" = rectangle de l'écran où le texte est dessiné
    // (les lignes sont coupées pour ne pas dépasser sa largeur).
    void definirTexte(const std::string& texteUtf8, const sf::FloatRect& zone, unsigned int taillePolice);

    // À appeler pour chaque événement SFML : s'occupe des touches tapées.
    void handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window) const;

    bool  estTermine() const { return m_termine; }
    int   getErreurs() const { return m_erreurs; }
    float getTemps() const;           // secondes (le chrono démarre à la 1re lettre)
    float getProgression() const;     // de 0.0 (rien tapé) à 1.0 (texte complet)
    float getMotsParMinute() const;   // 1 mot = 5 caractères (règle habituelle)

private:
    void retournerALaLigne(const sf::FloatRect& zone);
    void creerLettres();
    void mettreAJourCouleurs();

    const sf::Font& m_font;
    unsigned int m_taille;

    sf::String m_cible;   // le texte à taper
    sf::String m_saisie;  // ce que le joueur a tapé jusqu'ici

    sf::Text m_texteAffiche;          // tout le texte, en gris
    std::vector<sf::Text> m_lettres;  // une lettre = un sf::Text, repeinte en vert/rouge une fois tapée

    int m_erreurs;
    bool m_termine;
    bool m_chronoLance;
    sf::Clock m_horloge;
    float m_tempsFinal;
};

#endif
