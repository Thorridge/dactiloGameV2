#ifndef OUTILS_H
#define OUTILS_H

#include <SFML/Graphics.hpp>

// Taille des images de fond (fond_level.png, fond_niveau.png) :
// toutes les positions de boutons ont été mesurées sur ces images.
const sf::Vector2u TAILLE_IMAGE_FOND(1672, 941);

// Convertit un rectangle mesuré sur l'image de fond (en pixels de l'image)
// en rectangle à l'écran, quelle que soit la résolution de la fenêtre.
// Le fond est étiré sur toute la fenêtre, les rectangles le sont donc aussi.
inline sf::FloatRect rectSurEcran(float x, float y, float largeur, float hauteur,
                                  const sf::Vector2u& fenetre)
{
    float echelleX = static_cast<float>(fenetre.x) / TAILLE_IMAGE_FOND.x;
    float echelleY = static_cast<float>(fenetre.y) / TAILLE_IMAGE_FOND.y;
    return sf::FloatRect(x * echelleX, y * echelleY, largeur * echelleX, hauteur * echelleY);
}

#endif
