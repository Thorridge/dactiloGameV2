#include "TypingTest.h"

namespace
{
    const sf::Color COULEUR_A_TAPER(125, 100, 75);   // letters not typed yet
    const sf::Color COULEUR_BONNE(30, 130, 50);      // correct letter
    const sf::Color COULEUR_FAUSSE(200, 40, 40);     // wrong letter
    const sf::Color COULEUR_CURSEUR(110, 60, 30);
}

TypingTest::TypingTest(const sf::Font& font)
    : m_font(font)
    , m_taille(40)
    , m_erreurs(0)
    , m_termine(false)
    , m_arrete(false)
    , m_chronoLance(false)
    , m_tempsFinal(0.f)
{
}

void TypingTest::definirTexte(const std::string& texteUtf8, const sf::FloatRect& zone, unsigned int taillePolice)
{
    m_taille = taillePolice;
    m_cible = sf::String::fromUtf8(texteUtf8.begin(), texteUtf8.end());
    m_saisie.clear();

    m_erreurs = 0;
    m_termine = false;
    m_arrete = false;
    m_chronoLance = false;
    m_tempsFinal = 0.f;

    m_texteAffiche.setFont(m_font);
    m_texteAffiche.setCharacterSize(m_taille);
    m_texteAffiche.setFillColor(COULEUR_A_TAPER);
    m_texteAffiche.setPosition(zone.left, zone.top);

    retournerALaLigne(zone);
    creerLettres();
}

// Splits the text into lines: we replace some spaces with a '\n'.
// The displayed text therefore has EXACTLY the same length as m_cible, which lets us
// find the position of letter number i with findCharacterPos(i).
void TypingTest::retournerALaLigne(const sf::FloatRect& zone)
{
    sf::Text mesure("", m_font, m_taille);   // only used to measure widths
    sf::String affiche = m_cible;

    std::size_t debutLigne = 0;
    int dernierEspace = -1;

    for (std::size_t i = 0; i < m_cible.getSize(); ++i)
    {
        if (m_cible[i] == ' ')
        {
            dernierEspace = static_cast<int>(i);
        }

        mesure.setString(affiche.substring(debutLigne, i - debutLigne + 1));

        // The line is too wide: cut at the last space we met
        if (mesure.getLocalBounds().width > zone.width && dernierEspace > static_cast<int>(debutLigne))
        {
            affiche[dernierEspace] = '\n';
            debutLigne = dernierEspace + 1;
            dernierEspace = -1;
        }
    }

    m_texteAffiche.setString(affiche);
}

// Creates one small sf::Text per letter, placed exactly on top of the gray letter.
// When the player types, these letters are drawn over it in green or red.
void TypingTest::creerLettres()
{
    m_lettres.clear();
    m_lettres.reserve(m_cible.getSize());

    for (std::size_t i = 0; i < m_cible.getSize(); ++i)
    {
        sf::Text lettre(sf::String(m_cible[i]), m_font, m_taille);
        lettre.setPosition(m_texteAffiche.findCharacterPos(i));
        m_lettres.push_back(lettre);
    }
}

void TypingTest::mettreAJourCouleurs()
{
    for (std::size_t i = 0; i < m_saisie.getSize(); ++i)
    {
        bool bonne = (m_saisie[i] == m_cible[i]);

        // A mistake on a space would be invisible: show a red "_" instead
        if (!bonne && m_cible[i] == ' ')
        {
            m_lettres[i].setString("_");
        }
        else
        {
            m_lettres[i].setString(sf::String(m_cible[i]));
        }

        m_lettres[i].setFillColor(bonne ? COULEUR_BONNE : COULEUR_FAUSSE);
    }
}

void TypingTest::handleEvent(const sf::Event& event)
{
    // TextEntered = the character really typed (capitals, accents...)
    if (event.type != sf::Event::TextEntered || m_termine || m_arrete)
    {
        return;
    }

    sf::Uint32 c = event.text.unicode;

    if (c == 8) // Backspace
    {
        if (!m_saisie.isEmpty())
        {
            m_saisie.erase(m_saisie.getSize() - 1);
        }
    }
    else if (c >= 32 && c != 127 && m_saisie.getSize() < m_cible.getSize())
    {
        // The timer starts at the first typed letter
        if (!m_chronoLance)
        {
            m_horloge.restart();
            m_chronoLance = true;
        }

        if (m_cible[m_saisie.getSize()] != c)
        {
            ++m_erreurs;
        }

        m_saisie += sf::String(c);

        // Finished = the last letter has been typed. Wrong letters do not block the end:
        // they are already counted in m_erreurs (and shown in red).
        if (m_saisie.getSize() == m_cible.getSize())
        {
            m_termine = true;
            m_tempsFinal = m_horloge.getElapsedTime().asSeconds();
        }
    }

    mettreAJourCouleurs();
}

void TypingTest::arreter()
{
    if (!m_termine && !m_arrete)
    {
        m_tempsFinal = getTemps();   // read the time BEFORE setting the flag (getTemps uses it)
        m_arrete = true;
    }
}

float TypingTest::getHauteurTexte() const
{
    sf::FloatRect limites = m_texteAffiche.getLocalBounds();
    return limites.top + limites.height;
}

void TypingTest::draw(sf::RenderWindow& window) const
{
    window.draw(m_texteAffiche);

    for (std::size_t i = 0; i < m_saisie.getSize(); ++i)
    {
        window.draw(m_lettres[i]);
    }

    // Small cursor in front of the next letter to type
    if (!m_termine && !m_arrete)
    {
        sf::RectangleShape curseur(sf::Vector2f(m_taille / 14.f + 1.f, m_taille * 1.15f));
        curseur.setPosition(m_texteAffiche.findCharacterPos(m_saisie.getSize()) + sf::Vector2f(0.f, m_taille * 0.1f));
        curseur.setFillColor(COULEUR_CURSEUR);
        window.draw(curseur);
    }
}

float TypingTest::getTemps() const
{
    if (!m_chronoLance)
    {
        return 0.f;
    }
    return (m_termine || m_arrete) ? m_tempsFinal : m_horloge.getElapsedTime().asSeconds();
}

float TypingTest::getProgression() const
{
    if (m_cible.isEmpty())
    {
        return 0.f;
    }
    return static_cast<float>(m_saisie.getSize()) / static_cast<float>(m_cible.getSize());
}

float TypingTest::getMotsParMinute() const
{
    float temps = getTemps();
    if (temps <= 0.f)
    {
        return 0.f;
    }
    return (m_cible.getSize() / 5.f) / (temps / 60.f);
}
