// Le code de pl_mpeg doit etre compile dans un seul fichier : celui-ci.
// pl_mpeg.h utilise FILE sans inclure <cstdio> lui-meme.
#include <cstdio>
#define PL_MPEG_IMPLEMENTATION
#include "../include/pl_mpeg.h"

#include "../include/IntroVideo.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
    const double DUREE_IMAGE = 1.0 / 30.0; // la video est en 30 images par seconde

    // Le bouton apparait en fondu pour ne pas gacher le debut de l'intro.
    const float DEBUT_FONDU_BOUTON = 1.5f;
    const float DUREE_FONDU_BOUTON = 1.0f;

    // Memes teintes que les planches de bois du menu.
    const sf::Color BOIS(217, 160, 90);
    const sf::Color BOIS_SURVOL(240, 194, 123);
    const sf::Color BORD_BOIS(90, 46, 16);
    const sf::Color TEXTE_BOIS(58, 26, 8);
    const sf::Color TEXTE_AIDE(233, 220, 192);

    sf::Color avecAlpha(sf::Color couleur, float opacite)
    {
        couleur.a = static_cast<sf::Uint8>(couleur.a * opacite);
        return couleur;
    }

    // SFML n'a pas de rectangle a coins arrondis : on le construit point par point.
    sf::ConvexShape rectangleArrondi(const sf::FloatRect& zone, float rayon)
    {
        const int pointsParCoin = 8;
        const float pi = 3.14159265f;
        const sf::Vector2f centres[4] = {
            {zone.left + zone.width - rayon, zone.top + rayon},
            {zone.left + zone.width - rayon, zone.top + zone.height - rayon},
            {zone.left + rayon, zone.top + zone.height - rayon},
            {zone.left + rayon, zone.top + rayon}
        };

        sf::ConvexShape forme(4 * pointsParCoin);
        for (int coin = 0; coin < 4; ++coin)
        {
            for (int i = 0; i < pointsParCoin; ++i)
            {
                const float angle = (coin - 1 + i / float(pointsParCoin - 1)) * pi / 2.f;
                forme.setPoint(coin * pointsParCoin + i,
                    centres[coin] + sf::Vector2f(rayon * std::cos(angle), rayon * std::sin(angle)));
            }
        }
        return forme;
    }
}

IntroVideo::IntroVideo()
    : m_police(nullptr)
    , m_boutonPasser(1680.f, 960.f, 210.f, 76.f)
    , m_survol(false)
    , m_plm(nullptr)
    , m_tempsImageSuivante(0.0)
    , m_finie(true)
{
}

IntroVideo::~IntroVideo()
{
    if (m_plm)
    {
        plm_destroy(m_plm);
    }
}

bool IntroVideo::charger(const char* cheminVideo, const char* cheminSon, const sf::Vector2f& tailleVue,
                         const sf::Font& police)
{
    m_police = &police;
    m_plm = plm_create_with_filename(cheminVideo);
    if (!m_plm)
    {
        std::cerr << "Impossible de charger " << cheminVideo << std::endl;
        return false;
    }

    // Le son vient du fichier .ogg, pas de la video.
    plm_set_audio_enabled(m_plm, 0);

    const int largeur = plm_get_width(m_plm);
    const int hauteur = plm_get_height(m_plm);
    if (largeur <= 0 || hauteur <= 0 || !m_texture.create(largeur, hauteur))
    {
        std::cerr << "Video invalide : " << cheminVideo << std::endl;
        return false;
    }

    if (!m_son.openFromFile(cheminSon))
    {
        std::cerr << "Impossible de charger " << cheminSon << std::endl;
        return false;
    }

    // pl_mpeg ne touche pas a la transparence : on la met a 255 une fois pour toutes.
    m_pixels.assign(static_cast<std::size_t>(largeur) * hauteur * 4, 255);
    m_texture.update(m_pixels.data());
    m_texture.setSmooth(true);

    m_sprite.setTexture(m_texture, true);
    m_sprite.setScale(tailleVue.x / largeur, tailleVue.y / hauteur);
    return true;
}

void IntroVideo::demarrer(float volume)
{
    if (!m_plm)
    {
        return;
    }

    m_tempsImageSuivante = 0.0;
    m_finie = false;
    m_son.setVolume(volume);
    m_son.play();
}

void IntroVideo::update()
{
    if (m_finie)
    {
        return;
    }

    const double tempsSon = m_son.getPlayingOffset().asSeconds();

    // On decode jusqu'a rattraper le son. Si le PC rame, des images sont
    // sautees mais la video reste calee sur la voix.
    plm_frame_t* image = nullptr;
    while (m_tempsImageSuivante <= tempsSon)
    {
        plm_frame_t* suivante = plm_decode_video(m_plm);
        if (!suivante)
        {
            m_finie = true;
            break;
        }

        image = suivante;
        m_tempsImageSuivante = image->time + DUREE_IMAGE;
    }

    // Le decodeur reutilise sa memoire : on convertit l'image tout de suite.
    if (image)
    {
        plm_frame_to_rgba(image, m_pixels.data(), static_cast<int>(image->width) * 4);
        m_texture.update(m_pixels.data());
    }

    if (m_son.getStatus() == sf::Music::Stopped)
    {
        m_finie = true;
    }
}

void IntroVideo::arreter()
{
    m_son.stop();
    m_finie = true;
}

bool IntroVideo::estFinie() const
{
    return m_finie;
}

void IntroVideo::draw(sf::RenderWindow& window) const
{
    window.draw(m_sprite);
    dessinerBouton(window);
}

void IntroVideo::survoler(const sf::Vector2f& souris)
{
    m_survol = m_boutonPasser.contains(souris);
}

bool IntroVideo::clicSurPasser(const sf::Vector2f& souris) const
{
    // Tant que le bouton est presque invisible, on ne peut pas cliquer dessus.
    return opaciteBouton() > 0.3f && m_boutonPasser.contains(souris);
}

float IntroVideo::opaciteBouton() const
{
    const float temps = m_son.getPlayingOffset().asSeconds();
    return std::min(1.f, std::max(0.f, (temps - DEBUT_FONDU_BOUTON) / DUREE_FONDU_BOUTON));
}

void IntroVideo::dessinerBouton(sf::RenderWindow& window) const
{
    const float opacite = opaciteBouton();
    if (opacite <= 0.f || !m_police)
    {
        return;
    }

    const bool survol = m_survol && opacite > 0.3f;

    // Ombre, puis planche de bois.
    sf::FloatRect ombre = m_boutonPasser;
    ombre.left += 5.f;
    ombre.top += 7.f;
    sf::ConvexShape formeOmbre = rectangleArrondi(ombre, 16.f);
    formeOmbre.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(110 * opacite)));
    window.draw(formeOmbre);

    sf::ConvexShape planche = rectangleArrondi(m_boutonPasser, 16.f);
    planche.setFillColor(avecAlpha(survol ? BOIS_SURVOL : BOIS, opacite));
    planche.setOutlineColor(avecAlpha(BORD_BOIS, opacite));
    planche.setOutlineThickness(4.f);
    window.draw(planche);

    // "Passer" suivi d'une double fleche dessinee (la police n'a pas le symbole).
    sf::Text texte("Passer", *m_police, 38);
    texte.setStyle(sf::Text::Bold);
    texte.setFillColor(avecAlpha(TEXTE_BOIS, opacite));
    const sf::FloatRect bornes = texte.getLocalBounds();
    const float largeurFleches = 34.f;
    const float largeurTotale = bornes.width + 14.f + largeurFleches;
    const float gauche = m_boutonPasser.left + (m_boutonPasser.width - largeurTotale) / 2.f;
    const float milieuY = m_boutonPasser.top + m_boutonPasser.height / 2.f;
    texte.setPosition(gauche - bornes.left, milieuY - bornes.top - bornes.height / 2.f);
    window.draw(texte);

    for (int i = 0; i < 2; ++i)
    {
        const float x = gauche + bornes.width + 14.f + i * 16.f;
        sf::ConvexShape fleche(3);
        fleche.setPoint(0, sf::Vector2f(x, milieuY - 13.f));
        fleche.setPoint(1, sf::Vector2f(x + 18.f, milieuY));
        fleche.setPoint(2, sf::Vector2f(x, milieuY + 13.f));
        fleche.setFillColor(avecAlpha(TEXTE_BOIS, opacite));
        window.draw(fleche);
    }

    // Rappel du raccourci clavier au-dessus du bouton.
    sf::Text aide("Espace pour passer", *m_police, 24);
    aide.setFillColor(avecAlpha(TEXTE_AIDE, opacite * 0.8f));
    const sf::FloatRect bornesAide = aide.getLocalBounds();
    aide.setPosition(m_boutonPasser.left + m_boutonPasser.width - bornesAide.width - bornesAide.left,
                     m_boutonPasser.top - 38.f);
    window.draw(aide);
}
