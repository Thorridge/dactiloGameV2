#ifndef TYPINGTEST_H
#define TYPINGTEST_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// =============================================================================
// TypingTest = the typing "engine". It is the same for ALL levels.
//
// It takes care of:
//   - displaying a text to type, with automatic line wrapping
//   - reading the keys typed by the player (SFML TextEntered event)
//   - coloring each letter: green = correct, red = wrong
//   - counting the errors and measuring the time
//
// It does NOT draw the background, the boxes or the buttons: that is the job of
// NiveauScreen (the decor changes from one level to another).
// =============================================================================
class TypingTest
{
public:
    explicit TypingTest(const sf::Font& font);

    // Prepares a new text. "zone" = rectangle of the screen where the text is drawn
    // (lines are wrapped so they do not exceed its width).
    void definirTexte(const std::string& texteUtf8, const sf::FloatRect& zone, unsigned int taillePolice);

    // true = a mistake sends the player two words back and blocks the keyboard for a moment.
    // false (default) = the wrong letter is written in red and Backspace corrects it.
    void definirRecul(bool actif) { m_reculActif = actif; }

    // To be called for every SFML event: handles the typed keys.
    void handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window, bool premiereLigneSeule = false) const;

    // Stops the test (typing is ignored from now on). Used when the time runs out.
    void arreter();

    bool aCommence() const { return m_chronoLance; }
    // Called after a printable character in word-scoring mode only.
    bool validerMot();

    bool  estTermine() const { return m_termine; }   // last letter reached (errors are counted)
    bool  estArrete() const { return m_arrete; }     // stopped by arreter()
    unsigned int taillePolice() const { return m_taille; }
    int   getErreurs() const { return m_erreurs; }
    float getTemps() const;           // seconds (the timer starts at the 1st letter)
    float getProgression() const;     // from 0.0 (nothing typed) to 1.0 (complete text)
    float getMotsParMinute() const;   // 1 word = 5 characters (usual convention)

private:
    void retournerALaLigne(const sf::FloatRect& zone);
    void creerLettres();
    void mettreAJourCouleurs();
    void reculerDeMots(int nombre);  //Called after a mistake, only if m_reculActif

    const sf::Font& m_font;
    unsigned int m_taille;
    std::vector<std::size_t> m_debutsLignes;
    std::size_t m_lignesVisibles = 1;

    sf::String m_cible;   // the text to type
    sf::String m_saisie;  // what the player has typed so far

    sf::Text m_texteAffiche;          // the whole text, in gray
    std::vector<sf::Text> m_lettres;  // one letter = one sf::Text, repainted green/red once typed

    std::size_t m_debutMot = 0;
    int m_erreurs;
    bool m_termine;
    bool m_arrete;
    bool m_chronoLance;
    sf::Clock m_horloge;
    float m_tempsFinal;
    bool m_reculActif;         // see definirRecul()
    bool m_enPause;            // true just after a mistake: the keyboard is ignored
    sf::Clock m_horlogePause;
};

#endif
