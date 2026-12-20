#include "TypingTest.h"

namespace
{
    const sf::Color COULEUR_A_TAPER(125, 100, 75);   // lettres pas encore tapées
    const sf::Color COULEUR_BONNE(30, 130, 50);      // lettre juste
    const sf::Color COULEUR_FAUSSE(200, 40, 40);     // lettre fausse
    const sf::Color COULEUR_CURSEUR(110, 60, 30);
}

TypingTest::TypingTest(const sf::Font& font)
    : m_font(font)
    , m_taille(40)
    , m_erreurs(0)
    , m_termine(false)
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
    m_chronoLance = false;
    m_tempsFinal = 0.f;

    m_texteAffiche.setFont(m_font);
    m_texteAffiche.setCharacterSize(m_taille);
    m_texteAffiche.setFillColor(COULEUR_A_TAPER);
    m_texteAffiche.setPosition(zone.left, zone.top);

    retournerALaLigne(zone);
    creerLettres();
}

// Coupe le texte en lignes : on remplace certains espaces par un '\n'.
// Le texte affiché a donc EXACTEMENT la même longueur que m_cible, ce qui permet
// de retrouver la position de la lettre numéro i avec findCharacterPos(i).
void TypingTest::retournerALaLigne(const sf::FloatRect& zone)
{
    sf::Text mesure("", m_font, m_taille);   // sert uniquement à mesurer des largeurs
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

        // La ligne est trop large : on coupe au dernier espace rencontré
        if (mesure.getLocalBounds().width > zone.width && dernierEspace > static_cast<int>(debutLigne))
        {
            affiche[dernierEspace] = '\n';
            debutLigne = dernierEspace + 1;
            dernierEspace = -1;
        }
    }

    m_texteAffiche.setString(affiche);
}

// Crée un petit sf::Text par lettre, placé exactement sur la lettre grise.
// Quand le joueur tape, on dessine ces lettres par-dessus en vert ou en rouge.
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

        // Une erreur sur un espace serait invisible : on affiche un "_" rouge à la place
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
    // TextEntered = le caractère réellement tapé (majuscules, accents...)
    if (event.type != sf::Event::TextEntered || m_termine)
    {
        return;
    }

    sf::Uint32 c = event.text.unicode;

    if (c == 8) // Retour arrière
    {
        if (!m_saisie.isEmpty())
        {
            m_saisie.erase(m_saisie.getSize() - 1);
        }
    }
    else if (c >= 32 && c != 127 && m_saisie.getSize() < m_cible.getSize())
    {
        // Le chrono démarre à la première lettre tapée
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

        // Terminé = tout le texte est tapé, sans aucune lettre fausse
        if (m_saisie == m_cible)
        {
            m_termine = true;
            m_tempsFinal = m_horloge.getElapsedTime().asSeconds();
        }
    }

    mettreAJourCouleurs();
}

void TypingTest::draw(sf::RenderWindow& window) const
{
    window.draw(m_texteAffiche);

    for (std::size_t i = 0; i < m_saisie.getSize(); ++i)
    {
        window.draw(m_lettres[i]);
    }

    // Petit curseur devant la prochaine lettre à taper
    if (!m_termine)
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
    return m_termine ? m_tempsFinal : m_horloge.getElapsedTime().asSeconds();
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
