#include "PopupManager.h"
#include "Outils.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
    // ---- Settings to adjust the difficulty ----
    const std::size_t MAX_POPUPS = 3;
    const float PREMIER_POPUP_MIN = 5.f, PREMIER_POPUP_MAX = 8.f;        // seconds after the first letter
    const float DELAI_POPUP_MIN = 12.f, DELAI_POPUP_MAX = 20.f;          // between two popups
    const float PREMIER_INSECTE_MIN = 10.f, PREMIER_INSECTE_MAX = 15.f;
    const float DELAI_INSECTE_MIN = 20.f, DELAI_INSECTE_MAX = 30.f;      // after the previous one was chased away

    // ---- Sizes (logical pixels) ----
    const sf::Vector2f TAILLE_POPUP(580.f, 220.f);
    const float HAUTEUR_TITRE = 48.f;
    const float TAILLE_ICONE = 142.f;

    // Zone where the top-left corner of a popup can be. It covers the text to type, but
    // never the Retour button nor the boxes at the top of the screen.
    const sf::FloatRect ZONE_POPUPS(220.f, 310.f, 900.f, 220.f);
    // Zone where the center of an insect can land (inside the text)
    const sf::FloatRect ZONE_INSECTES(450.f, 450.f, 1000.f, 200.f);

    const float VITESSE_ARRIVEE = 650.f;   // pixels per second
    const float VITESSE_FUITE = 1500.f;

    // ---- Images ----
    const std::string DOSSIER = "assets/images/popUps/";
    enum Icone { ICONE_WARNING, ICONE_COMPUTER, ICONE_EMAIL, ICONE_ENVELOPE };
    const char* const FICHIERS_ICONES[] = {"warning.png", "computer.png", "email.png", "envelope.png"};
    const char* const FICHIERS_INSECTES[] = {"mouche.png", "moustique.png"};
    const float LARGEURS_INSECTES[] = {300.f, 330.f};

    // ---- Messages: to add a popup, just add a line ----
    struct Message
    {
        Icone icone;
        const wchar_t* titre;
        const wchar_t* texte;
    };

    const Message MESSAGES[] = {
        {ICONE_WARNING,  L"Antivirus",   L"Menace détectée !\nVotre PC est en danger."},
        {ICONE_COMPUTER, L"Antivirus",   L"3 virus trouvés.\nAnalyse en cours..."},
        {ICONE_COMPUTER, L"Mise à jour", L"Votre PC va redémarrer\ndans 2 minutes."},
        {ICONE_EMAIL,    L"Teams",       L"Réunion dans 2 minutes.\nTout le monde vous attend."},
        {ICONE_ENVELOPE, L"Discord",     L"Orlando vous a envoyé\nun message."},
        {ICONE_ENVELOPE, L"Steam",       L"Christine vous invite\nà jouer."}
    };
    const int NB_MESSAGES = sizeof(MESSAGES) / sizeof(MESSAGES[0]);

    float hasard(float min, float max)
    {
        return min + (max - min) * (static_cast<float>(std::rand()) / RAND_MAX);
    }

    bool chargerTexture(sf::Texture& texture, const std::string& fichier)
    {
        if (!texture.loadFromFile(DOSSIER + fichier))
        {
            std::cout << "Impossible de charger " << DOSSIER << fichier << std::endl;
            return false;
        }
        texture.setSmooth(true);
        texture.generateMipmap();   // the images are drawn much smaller than their real size
        return true;
    }

    // Smallest rectangle containing the visible pixels: the insect images have large
    // transparent margins, which must be neither measured nor clickable.
    sf::IntRect zoneVisible(const sf::Texture& texture)
    {
        const sf::Image image = texture.copyToImage();
        const int largeur = static_cast<int>(image.getSize().x);
        const int hauteur = static_cast<int>(image.getSize().y);
        const sf::Uint8* pixels = image.getPixelsPtr();

        int gauche = largeur, haut = hauteur, droite = -1, bas = -1;
        for (int y = 0; y < hauteur; ++y)
        {
            for (int x = 0; x < largeur; ++x)
            {
                if (pixels[(y * largeur + x) * 4 + 3] > 20)
                {
                    gauche = std::min(gauche, x);
                    droite = std::max(droite, x);
                    haut = std::min(haut, y);
                    bas = std::max(bas, y);
                }
            }
        }

        if (droite < 0)
        {
            return sf::IntRect(0, 0, largeur, hauteur);
        }
        return sf::IntRect(gauche, haut, droite - gauche + 1, bas - haut + 1);
    }
}

PopupManager::PopupManager(const sf::Font& font, const sf::Font& fontGras)
    : m_font(font)
    , m_fontGras(fontGras)
    , m_actif(false)
    , m_facteurDelai(1.f)
    , m_prochainPopup(0.f)
    , m_prochainInsecte(0.f)
    , m_etatInsecte(ABSENT)
    , m_ageInsecte(0.f)
{
}

void PopupManager::chargerRessources()
{
    for (int i = 0; i < NB_ICONES; ++i)
    {
        chargerTexture(m_icones[i], FICHIERS_ICONES[i]);   // without its icon, a popup is still drawn
    }

    m_insectesCharges.clear();
    for (int i = 0; i < NB_INSECTES; ++i)
    {
        if (chargerTexture(m_insectes[i], FICHIERS_INSECTES[i]))
        {
            m_insectesCharges.push_back(i);
        }
    }
}

void PopupManager::demarrer(bool actif, float facteurDelai)
{
    vider();
    m_actif = actif;
    m_facteurDelai = facteurDelai;
    m_prochainPopup = hasard(PREMIER_POPUP_MIN, PREMIER_POPUP_MAX) * m_facteurDelai;
    m_prochainInsecte = hasard(PREMIER_INSECTE_MIN, PREMIER_INSECTE_MAX) * m_facteurDelai;
    m_horloge.restart();
}

void PopupManager::update(float temps)
{
    // A very long frame (window moved, PC busy) must not make the insect jump
    const float dt = std::min(m_horloge.restart().asSeconds(), 0.05f);

    if (!m_actif)
    {
        return;
    }

    if (temps >= m_prochainPopup)
    {
        // When the screen is full we skip a turn: closing a popup must not
        // immediately bring another one.
        if (m_popups.size() < MAX_POPUPS)
        {
            ajouterPopup();
        }
        m_prochainPopup = temps + hasard(DELAI_POPUP_MIN, DELAI_POPUP_MAX) * m_facteurDelai;
    }

    if (m_etatInsecte != ABSENT)
    {
        deplacerInsecte(dt);
        // The delay starts when the insect is gone
        m_prochainInsecte = temps + hasard(DELAI_INSECTE_MIN, DELAI_INSECTE_MAX) * m_facteurDelai;
    }
    else if (temps >= m_prochainInsecte && !m_insectesCharges.empty())
    {
        ajouterInsecte();
    }
}

void PopupManager::vider()
{
    m_popups.clear();
    m_etatInsecte = ABSENT;
}

bool PopupManager::traiterClic(const sf::Vector2f& souris)
{
    // The insect is drawn on top of the popups, so it receives the click first
    if ((m_etatInsecte == ARRIVE || m_etatInsecte == POSE) && m_insecte.getGlobalBounds().contains(souris))
    {
        m_etatInsecte = FUITE;
        return true;
    }

    // From the last to the first: the popup on top receives the click
    for (std::size_t i = m_popups.size(); i > 0; --i)
    {
        if (m_popups[i - 1].zone.contains(souris))
        {
            m_popups.erase(m_popups.begin() + (i - 1));
            return true;
        }
    }

    return false;
}

bool PopupManager::messageAffiche(int message) const
{
    for (const Popup& popup : m_popups)
    {
        if (popup.message == message)
        {
            return true;
        }
    }
    return false;
}

void PopupManager::ajouterPopup()
{
    Popup popup;

    // Never twice the same message on the screen (there are more messages than MAX_POPUPS)
    do
    {
        popup.message = std::rand() % NB_MESSAGES;
    } while (messageAffiche(popup.message));

    // Try several positions and keep the one that is the farthest from the other popups
    float meilleureDistance = -1.f;
    for (int essai = 0; essai < 12; ++essai)
    {
        const sf::FloatRect zone(hasard(ZONE_POPUPS.left, ZONE_POPUPS.left + ZONE_POPUPS.width),
                                 hasard(ZONE_POPUPS.top, ZONE_POPUPS.top + ZONE_POPUPS.height),
                                 TAILLE_POPUP.x, TAILLE_POPUP.y);

        float distance = TAILLE_VUE.x;
        for (const Popup& autre : m_popups)
        {
            const float dx = zone.left - autre.zone.left;
            const float dy = zone.top - autre.zone.top;
            distance = std::min(distance, std::sqrt(dx * dx + dy * dy));
        }

        if (distance > meilleureDistance)
        {
            meilleureDistance = distance;
            popup.zone = zone;
        }
    }

    m_popups.push_back(popup);
}

void PopupManager::ajouterInsecte()
{
    const int numero = m_insectesCharges[std::rand() % m_insectesCharges.size()];
    const sf::IntRect visible = zoneVisible(m_insectes[numero]);
    const float echelle = LARGEURS_INSECTES[numero] / visible.width;

    m_insecte = sf::Sprite(m_insectes[numero], visible);
    m_insecte.setOrigin(visible.width / 2.f, visible.height / 2.f);
    m_insecte.setScale(echelle, echelle);

    m_cibleInsecte.x = hasard(ZONE_INSECTES.left, ZONE_INSECTES.left + ZONE_INSECTES.width);
    m_cibleInsecte.y = hasard(ZONE_INSECTES.top, ZONE_INSECTES.top + ZONE_INSECTES.height);

    // Both insects look to the left on their image, so they come from the right
    m_insecte.setPosition(TAILLE_VUE.x + LARGEURS_INSECTES[numero], m_cibleInsecte.y - 150.f);
    m_ageInsecte = 0.f;
    m_etatInsecte = ARRIVE;
}

void PopupManager::deplacerInsecte(float dt)
{
    m_ageInsecte += dt;

    if (m_etatInsecte == ARRIVE)
    {
        const sf::Vector2f reste = m_cibleInsecte - m_insecte.getPosition();
        const float distance = std::sqrt(reste.x * reste.x + reste.y * reste.y);
        const float pas = VITESSE_ARRIVEE * dt;

        if (distance <= pas)
        {
            m_insecte.setPosition(m_cibleInsecte);
            m_etatInsecte = POSE;
        }
        else
        {
            m_insecte.move(reste * (pas / distance));
        }
        m_insecte.setRotation(10.f * std::sin(m_ageInsecte * 14.f));   // it wobbles while flying
    }
    else if (m_etatInsecte == POSE)
    {
        m_insecte.setRotation(3.f * std::sin(m_ageInsecte * 3.f));     // it barely moves
    }
    else if (m_etatInsecte == FUITE)
    {
        m_insecte.move(-0.8f * VITESSE_FUITE * dt, -0.6f * VITESSE_FUITE * dt);

        const sf::FloatRect limites = m_insecte.getGlobalBounds();
        if (limites.left + limites.width < 0.f || limites.top + limites.height < 0.f)
        {
            m_etatInsecte = ABSENT;
        }
    }
}

void PopupManager::draw(sf::RenderWindow& window) const
{
    for (const Popup& popup : m_popups)
    {
        dessinerPopup(window, popup);
    }

    // On top of the popups: hidden behind them, the insect would hardly be visible
    if (m_etatInsecte != ABSENT)
    {
        window.draw(m_insecte);
    }
}

void PopupManager::dessinerPopup(sf::RenderWindow& window, const Popup& popup) const
{
    const Message& message = MESSAGES[popup.message];
    const sf::Vector2f coin(popup.zone.left, popup.zone.top);
    const sf::Color fonce(40, 44, 62);

    // Shadow, window, title bar
    sf::RectangleShape rectangle(TAILLE_POPUP);
    rectangle.setPosition(coin + sf::Vector2f(8.f, 10.f));
    rectangle.setFillColor(sf::Color(0, 0, 0, 110));
    window.draw(rectangle);

    rectangle.setPosition(coin);
    rectangle.setFillColor(sf::Color(248, 248, 252));
    rectangle.setOutlineThickness(3.f);
    rectangle.setOutlineColor(fonce);
    window.draw(rectangle);

    sf::RectangleShape barre(sf::Vector2f(TAILLE_POPUP.x, HAUTEUR_TITRE));
    barre.setPosition(coin);
    barre.setFillColor(fonce);
    window.draw(barre);

    sf::Text titre(message.titre, m_fontGras, 25);
    titre.setPosition(coin + sf::Vector2f(18.f, 8.f));
    titre.setFillColor(sf::Color::White);
    window.draw(titre);

    // Red cross. It is only decorative: a click anywhere on the popup closes it.
    const sf::Vector2f tailleCroix(36.f, 34.f);
    const sf::Vector2f coinCroix = coin + sf::Vector2f(TAILLE_POPUP.x - tailleCroix.x - 10.f, 7.f);
    sf::RectangleShape bouton(tailleCroix);
    bouton.setPosition(coinCroix);
    bouton.setFillColor(sf::Color(210, 45, 75));
    window.draw(bouton);

    sf::RectangleShape trait(sf::Vector2f(24.f, 4.f));
    trait.setOrigin(12.f, 2.f);
    trait.setPosition(coinCroix + tailleCroix / 2.f);
    trait.setFillColor(sf::Color::White);
    trait.setRotation(45.f);
    window.draw(trait);
    trait.setRotation(-45.f);
    window.draw(trait);

    // Icon on the left, message on the right
    const sf::Texture& texture = m_icones[message.icone];
    if (texture.getSize().x > 0)
    {
        sf::Sprite icone(texture);
        icone.setScale(TAILLE_ICONE / texture.getSize().x, TAILLE_ICONE / texture.getSize().y);
        icone.setPosition(coin + sf::Vector2f(22.f, HAUTEUR_TITRE + 14.f));
        window.draw(icone);
    }

    sf::Text texte(message.texte, m_font, 28);
    texte.setPosition(coin + sf::Vector2f(185.f, 92.f));
    texte.setFillColor(sf::Color(30, 30, 40));
    window.draw(texte);
}
