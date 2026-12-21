#ifndef OUTILS_H
#define OUTILS_H

#include <SFML/Graphics.hpp>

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

#endif
