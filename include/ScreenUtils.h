#ifndef SCREENUTILS_H
#define SCREENUTILS_H

#include <SFML/Graphics.hpp>
#include <cmath>

// The game works in a FIXED logical resolution of 1920 x 1080. Game::adjustView()
// stretches/letterboxes this logical screen onto the real window, so every button
// rectangle, background and text position is written once, in these coordinates,
// whatever the monitor resolution is.
const sf::Vector2f VIEW_SIZE(1920.f, 1080.f);

// Size of the level background image (fond_level.png): every position on the level
// screen (text area, boxes, Back button...) was measured on this image.
const sf::Vector2u BACKGROUND_SIZE(1672, 941);

// Converts a rectangle measured on the background image (in image pixels) into a
// rectangle in logical screen coordinates ("window" = the logical size, VIEW_SIZE).
// The background is stretched over the whole logical screen, so the rectangles are too.
inline sf::FloatRect screenRect(float x, float y, float width, float height,
                                  const sf::Vector2u& window)
{
    float scaleX = static_cast<float>(window.x) / BACKGROUND_SIZE.x;
    float scaleY = static_cast<float>(window.y) / BACKGROUND_SIZE.y;
    return sf::FloatRect(x * scaleX, y * scaleY, width * scaleX, height * scaleY);
}

// Center a rule inside its row. The same font size is used as in the typing area.
inline void drawRuleText(sf::RenderTarget& target, const sf::String& content, const sf::Font& font,
                          unsigned int size, sf::Color color, const sf::FloatRect& area)
{
    sf::Text text(content, font, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(area.left + area.width / 2.f, area.top + area.height / 2.f);
    target.draw(text);
}

// SFML has no rounded rectangle: we build it point by point (8 points per corner).
inline sf::ConvexShape roundedRect(const sf::FloatRect& area, float radius)
{
    const int pointsPerCorner = 8;
    const float pi = 3.14159265f;
    const sf::Vector2f centers[4] = {
        {area.left + area.width - radius, area.top + radius},
        {area.left + area.width - radius, area.top + area.height - radius},
        {area.left + radius, area.top + area.height - radius},
        {area.left + radius, area.top + radius}
    };

    sf::ConvexShape shape(4 * pointsPerCorner);
    for (int corner = 0; corner < 4; ++corner)
    {
        for (int i = 0; i < pointsPerCorner; ++i)
        {
            const float angle = (corner - 1 + i / float(pointsPerCorner - 1)) * pi / 2.f;
            shape.setPoint(corner * pointsPerCorner + i,
                centers[corner] + sf::Vector2f(radius * std::cos(angle), radius * std::sin(angle)));
        }
    }
    return shape;
}

#endif
