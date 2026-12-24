#ifndef OUTILS_H
#define OUTILS_H

#include <SFML/Graphics.hpp>
#include <cmath>

// The game works in a FIXED logical resolution of 1920 x 1080. Game::adapterVue()
// stretches/letterboxes this logical screen onto the real window, so every button
// rectangle, background and text position is written once, in these coordinates,
// whatever the monitor resolution is.
const sf::Vector2f TAILLE_VUE(1920.f, 1080.f);

// Size of the level background image (fond_level.png): every position on the level
// screen (text zone, boxes, Retour button...) was measured on this image.
const sf::Vector2u TAILLE_IMAGE_FOND(1672, 941);

// Converts a rectangle measured on the background image (in image pixels) into a
// rectangle in logical screen coordinates ("fenetre" = the logical size, TAILLE_VUE).
// The background is stretched over the whole logical screen, so the rectangles are too.
inline sf::FloatRect rectSurEcran(float x, float y, float largeur, float hauteur,
                                  const sf::Vector2u& fenetre)
{
    float echelleX = static_cast<float>(fenetre.x) / TAILLE_IMAGE_FOND.x;
    float echelleY = static_cast<float>(fenetre.y) / TAILLE_IMAGE_FOND.y;
    return sf::FloatRect(x * echelleX, y * echelleY, largeur * echelleX, hauteur * echelleY);
}

// Center a rule inside its row. The same font size is used as in the typing area.
inline void dessinerRegle(sf::RenderTarget& cible, const sf::String& contenu, const sf::Font& police,
                          unsigned int taille, sf::Color couleur, const sf::FloatRect& zone)
{
    sf::Text texte(contenu, police, taille);
    texte.setFillColor(couleur);
    const auto limites = texte.getLocalBounds();
    texte.setOrigin(limites.left + limites.width / 2.f, limites.top + limites.height / 2.f);
    texte.setPosition(zone.left + zone.width / 2.f, zone.top + zone.height / 2.f);
    cible.draw(texte);
}

// SFML has no rounded rectangle: we build it point by point (8 points per corner).
inline sf::ConvexShape formeRectArrondi(const sf::FloatRect& zone, float rayon)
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

#endif
