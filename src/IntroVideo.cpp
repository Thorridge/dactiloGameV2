// Decoding video without optimization takes ~21 ms per frame (30 frames per second are
// needed): we optimize this file even in Debug, which brings it down to ~8 ms.
// (The pragma works the same in Code::Blocks and in CLion.)
#pragma GCC optimize("O2")

// The pl_mpeg code must be compiled in a single file: this one.
// pl_mpeg.h uses FILE without including <cstdio> itself.
#include <cstdio>
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"

#include "IntroVideo.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
    const double FRAME_DURATION = 1.0 / 30.0; // the video runs at 30 frames per second

    // The button fades in so it does not spoil the beginning of the intro.
    const float BUTTON_FADE_START = 1.5f;
    const float BUTTON_FADE_DURATION = 1.0f;

    // Same tints as the wooden boards of the menu.
    const sf::Color WOOD(217, 160, 90);
    const sf::Color HOVERED_WOOD(240, 194, 123);
    const sf::Color WOOD_BORDER(90, 46, 16);
    const sf::Color BUTTON_TEXT(58, 26, 8);
    const sf::Color HINT_TEXT(233, 220, 192);

    sf::Color withAlpha(sf::Color color, float opacity)
    {
        color.a = static_cast<sf::Uint8>(color.a * opacity);
        return color;
    }

    // SFML has no rounded rectangle: we build it point by point.
    sf::ConvexShape roundedRectangle(const sf::FloatRect& area, float radius)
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
}

IntroVideo::IntroVideo()
    : m_font(nullptr)
    , m_skipButton(1680.f, 960.f, 210.f, 76.f)
    , m_hovered(false)
    , m_plm(nullptr)
    , m_nextFrameTime(0.0)
    , m_finished(true)
{
}

IntroVideo::~IntroVideo()
{
    if (m_plm)
    {
        plm_destroy(m_plm);
    }
}

bool IntroVideo::load(const char* videoPath, const char* audioPath, const sf::Vector2f& viewSize,
                         const sf::Font& font)
{
    m_font = &font;
    m_plm = plm_create_with_filename(videoPath);
    if (!m_plm)
    {
        std::cerr << "Could not load " << videoPath << std::endl;
        return false;
    }

    // The sound comes from the .ogg file, not from the video.
    plm_set_audio_enabled(m_plm, 0);

    const int width = plm_get_width(m_plm);
    const int height = plm_get_height(m_plm);
    if (width <= 0 || height <= 0 || !m_texture.create(width, height))
    {
        std::cerr << "Invalid video: " << videoPath << std::endl;
        return false;
    }

    if (!m_audio.openFromFile(audioPath))
    {
        std::cerr << "Could not load " << audioPath << std::endl;
        return false;
    }

    // pl_mpeg does not touch the transparency: we set it to 255 once and for all.
    m_pixels.assign(static_cast<std::size_t>(width) * height * 4, 255);
    m_texture.update(m_pixels.data());
    m_texture.setSmooth(true);

    m_sprite.setTexture(m_texture, true);
    m_sprite.setScale(viewSize.x / width, viewSize.y / height);
    return true;
}

void IntroVideo::start(float volume)
{
    if (!m_plm)
    {
        return;
    }

    plm_rewind(m_plm);   // the video can be played several times
    m_nextFrameTime = 0.0;
    m_finished = false;
    m_hovered = false;
    m_audio.setVolume(volume);
    m_audio.play();
}

void IntroVideo::update()
{
    if (m_finished)
    {
        return;
    }

    const double audioTime = m_audio.getPlayingOffset().asSeconds();

    // We decode until we catch up with the sound. If the PC is slow, some frames
    // are skipped but the video stays in sync with the voice.
    plm_frame_t* image = nullptr;
    while (m_nextFrameTime <= audioTime)
    {
        plm_frame_t* nextLine = plm_decode_video(m_plm);
        if (!nextLine)
        {
            m_finished = true;
            break;
        }

        image = nextLine;
        m_nextFrameTime = image->time + FRAME_DURATION;
    }

    // The decoder reuses its memory: we convert the frame right away.
    if (image)
    {
        plm_frame_to_rgba(image, m_pixels.data(), static_cast<int>(image->width) * 4);
        m_texture.update(m_pixels.data());
    }

    if (m_audio.getStatus() == sf::Music::Stopped)
    {
        m_finished = true;
    }
}

void IntroVideo::stop()
{
    m_audio.stop();
    m_finished = true;
}

bool IntroVideo::isFinished() const
{
    return m_finished;
}

void IntroVideo::draw(sf::RenderWindow& window) const
{
    window.draw(m_sprite);
    drawButton(window);
}

void IntroVideo::updateHover(const sf::Vector2f& mousePosition)
{
    m_hovered = m_skipButton.contains(mousePosition);
}

bool IntroVideo::isSkipClicked(const sf::Vector2f& mousePosition) const
{
    // While the button is almost invisible, it cannot be clicked.
    return buttonOpacity() > 0.3f && m_skipButton.contains(mousePosition);
}

float IntroVideo::buttonOpacity() const
{
    const float elapsedTime = m_audio.getPlayingOffset().asSeconds();
    return std::min(1.f, std::max(0.f, (elapsedTime - BUTTON_FADE_START) / BUTTON_FADE_DURATION));
}

void IntroVideo::drawButton(sf::RenderWindow& window) const
{
    const float opacity = buttonOpacity();
    if (opacity <= 0.f || !m_font)
    {
        return;
    }

    const bool hovered = m_hovered && opacity > 0.3f;

    // Shadow, then wooden board.
    sf::FloatRect shadow = m_skipButton;
    shadow.left += 5.f;
    shadow.top += 7.f;
    sf::ConvexShape shadowShape = roundedRectangle(shadow, 16.f);
    shadowShape.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(110 * opacity)));
    window.draw(shadowShape);

    sf::ConvexShape board = roundedRectangle(m_skipButton, 16.f);
    board.setFillColor(withAlpha(hovered ? HOVERED_WOOD : WOOD, opacity));
    board.setOutlineColor(withAlpha(WOOD_BORDER, opacity));
    board.setOutlineThickness(4.f);
    window.draw(board);

    // "Skip" followed by a drawn double arrow (the font does not have the symbol).
    sf::Text text("Passer", *m_font, 38);
    text.setStyle(sf::Text::Bold);
    text.setFillColor(withAlpha(BUTTON_TEXT, opacity));
    const sf::FloatRect bounds = text.getLocalBounds();
    const float arrowWidth = 34.f;
    const float totalWidth = bounds.width + 14.f + arrowWidth;
    const float left = m_skipButton.left + (m_skipButton.width - totalWidth) / 2.f;
    const float centerY = m_skipButton.top + m_skipButton.height / 2.f;
    text.setPosition(left - bounds.left, centerY - bounds.top - bounds.height / 2.f);
    window.draw(text);

    for (int i = 0; i < 2; ++i)
    {
        const float x = left + bounds.width + 14.f + i * 16.f;
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, sf::Vector2f(x, centerY - 13.f));
        arrow.setPoint(1, sf::Vector2f(x + 18.f, centerY));
        arrow.setPoint(2, sf::Vector2f(x, centerY + 13.f));
        arrow.setFillColor(withAlpha(BUTTON_TEXT, opacity));
        window.draw(arrow);
    }

    // Reminder of the keyboard shortcut above the button.
    sf::Text hint("Espace pour passer", *m_font, 24);
    hint.setFillColor(withAlpha(HINT_TEXT, opacity * 0.8f));
    const sf::FloatRect hintBounds = hint.getLocalBounds();
    hint.setPosition(m_skipButton.left + m_skipButton.width - hintBounds.width - hintBounds.left,
                     m_skipButton.top - 38.f);
    window.draw(hint);
}
