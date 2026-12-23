#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <string>
#include <vector>

class TypingTest
{
public:
    explicit TypingTest(const sf::Font& font);

    void definirTexte(const std::string& texteUtf8, const sf::FloatRect& zone, unsigned int taillePolice);
    void handleEvent(const sf::Event& event);
    void arreter();
    void draw(sf::RenderWindow& window) const;

    void definirRecul(bool actif) { m_reculActif = actif; }

    int consommerMotsValides();
    bool consommerErreurSurvenue();

    bool estTermine() const { return m_termine; }
    bool estArrete() const { return m_arrete; }
    int getErreurs() const { return m_erreurs; }
    float getTemps() const;
    float getProgression() const;
    float getMotsParMinute() const;
    float getHauteurTexte() const;

private:
    void retournerALaLigne(const sf::FloatRect& zone);
    void creerLettres();
    void mettreAJourCouleurs();
    void reculerDeMots(int nombre);

    const sf::Font& m_font;
    unsigned int m_taille;

    sf::String m_cible;
    sf::String m_saisie;
    sf::Text m_texteAffiche;
    std::vector<sf::Text> m_lettres;

    int m_erreurs;
    bool m_termine;
    bool m_arrete;

    sf::Clock m_horloge;
    bool m_chronoLance;
    float m_tempsFinal;

    bool m_reculActif;
    bool m_enPause;
    sf::Clock m_horlogePause;

    bool m_motEnCoursSansFaute;
    int m_motsValidesEvenement;
    bool m_erreurEvenement;
};
