#include "PopupManager.h"
#include "ScreenUtils.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
    // ---- Settings to adjust the difficulty ----
    const std::size_t MAX_POPUPS = 3;
    const float FIRST_POPUP_MIN = 5.f, FIRST_POPUP_MAX = 8.f;        // seconds after the first letter
    const float POPUP_DELAY_MIN = 12.f, POPUP_DELAY_MAX = 20.f;          // between two popups
    const float FIRST_INSECT_MIN = 10.f, FIRST_INSECT_MAX = 15.f;
    const float INSECT_DELAY_MIN = 20.f, INSECT_DELAY_MAX = 30.f;      // after the previous one was chased away

    // ---- Sizes (logical pixels) ----
    const sf::Vector2f POPUP_SIZE(580.f, 220.f);
    const float TITLE_HEIGHT = 48.f;
    const float ICON_SIZE = 142.f;

    // Zone where the top-left corner of a popup can be. It covers the text to type, but
    // never the Back button nor the boxes at the top of the screen.
    const sf::FloatRect POPUP_AREA(220.f, 310.f, 900.f, 220.f);
    // Zone where the center of an insect can land (inside the text)
    const sf::FloatRect INSECT_AREA(450.f, 450.f, 1000.f, 200.f);

    const float APPROACH_SPEED = 650.f;   // pixels per second
    const float ESCAPE_SPEED = 1500.f;

    // ---- Images ----
    const std::string IMAGE_FOLDER = "assets/images/popUps/";
    enum Icon { ICON_WARNING, ICON_COMPUTER, ICON_EMAIL, ICON_ENVELOPE };
    const char* const ICON_FILES[] = {"warning.png", "computer.png", "email.png", "envelope.png"};
    const char* const INSECT_FILES[] = {"mouche.png", "moustique.png"};
    const float INSECT_WIDTHS[] = {300.f, 330.f};

    // ---- Messages: to add a popup, just add a line ----
    struct Message
    {
        Icon icon;
        const wchar_t* title;
        const wchar_t* text;
    };

    const Message MESSAGES[] = {
        {ICON_WARNING,  L"Antivirus",   L"Menace détectée !\nVotre PC est en danger."},
        {ICON_COMPUTER, L"Antivirus",   L"3 virus trouvés.\nAnalyse en cours..."},
        {ICON_COMPUTER, L"Mise à jour", L"Votre PC va redémarrer\ndans 2 minutes."},
        {ICON_EMAIL,    L"Teams",       L"Réunion dans 2 minutes.\nTout le monde vous attend."},
        {ICON_ENVELOPE, L"Discord",     L"Orlando vous a envoyé\nun message."},
        {ICON_ENVELOPE, L"Steam",       L"Christine vous invite\nà jouer."}
    };
    const int MESSAGE_COUNT = sizeof(MESSAGES) / sizeof(MESSAGES[0]);

    float randomRange(float min, float max)
    {
        return min + (max - min) * (static_cast<float>(std::rand()) / RAND_MAX);
    }

    bool loadTexture(sf::Texture& texture, const std::string& file)
    {
        if (!texture.loadFromFile(IMAGE_FOLDER + file))
        {
            std::cout << "Could not load " << IMAGE_FOLDER << file << std::endl;
            return false;
        }
        texture.setSmooth(true);
        texture.generateMipmap();   // the images are drawn much smaller than their real size
        return true;
    }

    // Smallest rectangle containing the visible pixels: the insect images have large
    // transparent margins, which must be neither measured nor clickable.
    sf::IntRect visibleBounds(const sf::Texture& texture)
    {
        const sf::Image image = texture.copyToImage();
        const int width = static_cast<int>(image.getSize().x);
        const int height = static_cast<int>(image.getSize().y);
        const sf::Uint8* pixels = image.getPixelsPtr();

        int left = width, top = height, right = -1, bottom = -1;
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                if (pixels[(y * width + x) * 4 + 3] > 20)
                {
                    left = std::min(left, x);
                    right = std::max(right, x);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
            }
        }

        if (right < 0)
        {
            return sf::IntRect(0, 0, width, height);
        }
        return sf::IntRect(left, top, right - left + 1, bottom - top + 1);
    }
}

PopupManager::PopupManager(const sf::Font& font, const sf::Font& boldFont)
    : m_font(font)
    , m_boldFont(boldFont)
    , m_active(false)
    , m_delayFactor(1.f)
    , m_nextPopupTime(0.f)
    , m_nextInsectTime(0.f)
    , m_insectState(ABSENT)
    , m_insectAge(0.f)
{
}

void PopupManager::loadResources()
{
    for (int i = 0; i < ICON_COUNT; ++i)
    {
        loadTexture(m_icons[i], ICON_FILES[i]);   // without its icon, a popup is still drawn
    }

    m_loadedInsects.clear();
    for (int i = 0; i < INSECT_COUNT; ++i)
    {
        if (loadTexture(m_insects[i], INSECT_FILES[i]))
        {
            m_loadedInsects.push_back(i);
        }
    }
}

void PopupManager::start(bool active, float delayFactor)
{
    clear();
    m_active = active;
    m_delayFactor = delayFactor;
    m_nextPopupTime = randomRange(FIRST_POPUP_MIN, FIRST_POPUP_MAX) * m_delayFactor;
    m_nextInsectTime = randomRange(FIRST_INSECT_MIN, FIRST_INSECT_MAX) * m_delayFactor;
    m_clock.restart();
}

void PopupManager::update(float elapsedTime)
{
    // A very long frame (window moved, PC busy) must not make the insect jump
    const float dt = std::min(m_clock.restart().asSeconds(), 0.05f);

    if (!m_active)
    {
        return;
    }

    if (elapsedTime >= m_nextPopupTime)
    {
        // When the screen is full we skip a turn: closing a popup must not
        // immediately bring another one.
        if (m_popups.size() < MAX_POPUPS)
        {
            addPopup();
        }
        m_nextPopupTime = elapsedTime + randomRange(POPUP_DELAY_MIN, POPUP_DELAY_MAX) * m_delayFactor;
    }

    if (m_insectState != ABSENT)
    {
        moveInsect(dt);
        // The delay starts when the insect is gone
        m_nextInsectTime = elapsedTime + randomRange(INSECT_DELAY_MIN, INSECT_DELAY_MAX) * m_delayFactor;
    }
    else if (elapsedTime >= m_nextInsectTime && !m_loadedInsects.empty())
    {
        addInsect();
    }
}

void PopupManager::clear()
{
    m_popups.clear();
    m_insectState = ABSENT;
}

bool PopupManager::handleClick(const sf::Vector2f& mousePosition)
{
    // The insect is drawn on top of the popups, so it receives the click first
    if ((m_insectState == APPROACHING || m_insectState == LANDED) && m_insect.getGlobalBounds().contains(mousePosition))
    {
        m_insectState = FLEEING;
        return true;
    }

    // From the last to the first: the popup on top receives the click
    for (std::size_t i = m_popups.size(); i > 0; --i)
    {
        if (m_popups[i - 1].area.contains(mousePosition))
        {
            m_popups.erase(m_popups.begin() + (i - 1));
            return true;
        }
    }

    return false;
}

bool PopupManager::isMessageVisible(int message) const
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

void PopupManager::addPopup()
{
    Popup popup;

    // Never twice the same message on the screen (there are more messages than MAX_POPUPS)
    do
    {
        popup.message = std::rand() % MESSAGE_COUNT;
    } while (isMessageVisible(popup.message));

    // Try several positions and keep the one that is the farthest from the other popups
    float bestDistance = -1.f;
    for (int attempt = 0; attempt < 12; ++attempt)
    {
        const sf::FloatRect area(randomRange(POPUP_AREA.left, POPUP_AREA.left + POPUP_AREA.width),
                                 randomRange(POPUP_AREA.top, POPUP_AREA.top + POPUP_AREA.height),
                                 POPUP_SIZE.x, POPUP_SIZE.y);

        float distance = VIEW_SIZE.x;
        for (const Popup& other : m_popups)
        {
            const float dx = area.left - other.area.left;
            const float dy = area.top - other.area.top;
            distance = std::min(distance, std::sqrt(dx * dx + dy * dy));
        }

        if (distance > bestDistance)
        {
            bestDistance = distance;
            popup.area = area;
        }
    }

    m_popups.push_back(popup);
}

void PopupManager::addInsect()
{
    const int insectIndex = m_loadedInsects[std::rand() % m_loadedInsects.size()];
    const sf::IntRect visible = visibleBounds(m_insects[insectIndex]);
    const float scale = INSECT_WIDTHS[insectIndex] / visible.width;

    m_insect = sf::Sprite(m_insects[insectIndex], visible);
    m_insect.setOrigin(visible.width / 2.f, visible.height / 2.f);
    m_insect.setScale(scale, scale);

    m_insectTarget.x = randomRange(INSECT_AREA.left, INSECT_AREA.left + INSECT_AREA.width);
    m_insectTarget.y = randomRange(INSECT_AREA.top, INSECT_AREA.top + INSECT_AREA.height);

    // Both insects look to the left on their image, so they come from the right
    m_insect.setPosition(VIEW_SIZE.x + INSECT_WIDTHS[insectIndex], m_insectTarget.y - 150.f);
    m_insectAge = 0.f;
    m_insectState = APPROACHING;
}

void PopupManager::moveInsect(float dt)
{
    m_insectAge += dt;

    if (m_insectState == APPROACHING)
    {
        const sf::Vector2f remaining = m_insectTarget - m_insect.getPosition();
        const float distance = std::sqrt(remaining.x * remaining.x + remaining.y * remaining.y);
        const float rowSpacing = APPROACH_SPEED * dt;

        if (distance <= rowSpacing)
        {
            m_insect.setPosition(m_insectTarget);
            m_insectState = LANDED;
        }
        else
        {
            m_insect.move(remaining * (rowSpacing / distance));
        }
        m_insect.setRotation(10.f * std::sin(m_insectAge * 14.f));   // it wobbles while flying
    }
    else if (m_insectState == LANDED)
    {
        m_insect.setRotation(3.f * std::sin(m_insectAge * 3.f));     // it barely moves
    }
    else if (m_insectState == FLEEING)
    {
        m_insect.move(-0.8f * ESCAPE_SPEED * dt, -0.6f * ESCAPE_SPEED * dt);

        const sf::FloatRect bounds = m_insect.getGlobalBounds();
        if (bounds.left + bounds.width < 0.f || bounds.top + bounds.height < 0.f)
        {
            m_insectState = ABSENT;
        }
    }
}

void PopupManager::draw(sf::RenderWindow& window) const
{
    for (const Popup& popup : m_popups)
    {
        drawPopup(window, popup);
    }

    // On top of the popups: hidden behind them, the insect would hardly be visible
    if (m_insectState != ABSENT)
    {
        window.draw(m_insect);
    }
}

void PopupManager::drawPopup(sf::RenderWindow& window, const Popup& popup) const
{
    const Message& message = MESSAGES[popup.message];
    const sf::Vector2f corner(popup.area.left, popup.area.top);
    const sf::Color dark(40, 44, 62);

    // Shadow, window, title bar
    sf::RectangleShape rectangle(POPUP_SIZE);
    rectangle.setPosition(corner + sf::Vector2f(8.f, 10.f));
    rectangle.setFillColor(sf::Color(0, 0, 0, 110));
    window.draw(rectangle);

    rectangle.setPosition(corner);
    rectangle.setFillColor(sf::Color(248, 248, 252));
    rectangle.setOutlineThickness(3.f);
    rectangle.setOutlineColor(dark);
    window.draw(rectangle);

    sf::RectangleShape bar(sf::Vector2f(POPUP_SIZE.x, TITLE_HEIGHT));
    bar.setPosition(corner);
    bar.setFillColor(dark);
    window.draw(bar);

    sf::Text title(message.title, m_boldFont, 25);
    title.setPosition(corner + sf::Vector2f(18.f, 8.f));
    title.setFillColor(sf::Color::White);
    window.draw(title);

    // Red cross. It is only decorative: a click anywhere on the popup closes it.
    const sf::Vector2f closeSize(36.f, 34.f);
    const sf::Vector2f closeCorner = corner + sf::Vector2f(POPUP_SIZE.x - closeSize.x - 10.f, 7.f);
    sf::RectangleShape button(closeSize);
    button.setPosition(closeCorner);
    button.setFillColor(sf::Color(210, 45, 75));
    window.draw(button);

    sf::RectangleShape stroke(sf::Vector2f(24.f, 4.f));
    stroke.setOrigin(12.f, 2.f);
    stroke.setPosition(closeCorner + closeSize / 2.f);
    stroke.setFillColor(sf::Color::White);
    stroke.setRotation(45.f);
    window.draw(stroke);
    stroke.setRotation(-45.f);
    window.draw(stroke);

    // Icon on the left, message on the right
    const sf::Texture& texture = m_icons[message.icon];
    if (texture.getSize().x > 0)
    {
        sf::Sprite icon(texture);
        icon.setScale(ICON_SIZE / texture.getSize().x, ICON_SIZE / texture.getSize().y);
        icon.setPosition(corner + sf::Vector2f(22.f, TITLE_HEIGHT + 14.f));
        window.draw(icon);
    }

    sf::Text text(message.text, m_font, 28);
    text.setPosition(corner + sf::Vector2f(185.f, 92.f));
    text.setFillColor(sf::Color(30, 30, 40));
    window.draw(text);
}
