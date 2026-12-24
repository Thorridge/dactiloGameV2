#include "BossScreen.h"
#include "GameConfig.h"
#include "Outils.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace
{
    // ---- Rules of the fight ----
    const int MAX_ATTEMPTS = 3;
    const float TIME_LIMIT = 100.f;   // seconds

    // ---- Boxes measured on fond_boss_final.png (1672 x 941) ----
    const sf::FloatRect TIME_BOX(517.f, 121.f, 173.f, 60.f);
    const sf::FloatRect ATTEMPTS_BOX(576.f, 217.f, 116.f, 45.f);
    const sf::FloatRect CODE_BOX(275.f, 325.f, 1130.f, 312.f);
    const sf::FloatRect BAR_BOX(560.f, 751.f, 860.f, 18.f);       // progress bar
    const sf::FloatRect MISTAKES_BOX(240.f, 735.f, 300.f, 50.f);
    const sf::FloatRect TITLE_BOX(215.f, 718.f, 1243.f, 44.f);    // result, first line
    const sf::FloatRect HELP_BOX(215.f, 766.f, 1243.f, 34.f);     // result, second line

    // Panel with the rules. It leaves the first line of the code visible.
    const sf::FloatRect RULES_BOX(245.f, 374.f, 1185.f, 262.f);
    const float RULES_TITLE_HEIGHT = 50.f;

    const float BASE_FONT_SIZE = 30.f;
    const float MIN_FONT_SIZE = 14.f;

    const sf::Color BROWN(95, 50, 20);
    const sf::Color PAPER(255, 233, 190);
    const sf::Color GOLD(255, 195, 89);
    const sf::Color COLOR_TO_TYPE(125, 100, 75);
    const sf::Color COLOR_CORRECT(30, 130, 50);
    const sf::Color COLOR_WRONG(200, 40, 40);

    // Values of sf::Event::TextEntered
    const sf::Uint32 KEY_BACKSPACE = 8;
    const sf::Uint32 KEY_ENTER = 13;

    sf::FloatRect toScreen(const sf::FloatRect& box, const sf::Vector2u& windowSize)
    {
        return rectSurEcran(box.left, box.top, box.width, box.height, windowSize);
    }
}

BossScreen::BossScreen(const sf::Font& font, const sf::Vector2u& windowSize)
    : m_font(font)
    , m_windowSize(windowSize)
    , m_state(FIGHTING)
    , m_attemptsLeft(MAX_ATTEMPTS)
    , m_timerStarted(false)
{
}

bool BossScreen::loadResources()
{
    if (!m_backgroundTexture.loadFromFile("assets/images/fond_boss_final.png"))
    {
        std::cout << "Impossible de charger fond_boss_final.png" << std::endl;
        return false;
    }
    m_backgroundSprite.setTexture(m_backgroundTexture);
    m_backgroundSprite.setScale(
        static_cast<float>(m_windowSize.x) / m_backgroundTexture.getSize().x,
        static_cast<float>(m_windowSize.y) / m_backgroundTexture.getSize().y
    );

    if (!m_boldFont.loadFromFile("assets/fonts/arialbd.ttf"))
    {
        std::cout << "Impossible de charger arialbd.ttf" << std::endl;
        return false;
    }

    return loadCodes("assets/boss.json");
}

// Expected file format:
//   { "boss": { "extraits": [ { "lignes": [ "line 1", "  line 2" ] }, ... ] } }
bool BossScreen::loadCodes(const std::string& path)
{
    m_codes.clear();

    std::ifstream file(path);
    if (!file)
    {
        std::cout << "Impossible d'ouvrir " << path << std::endl;
        return false;
    }

    // allow_exceptions = false: a broken JSON gives a "discarded" value instead of a crash
    const nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
    if (data.is_discarded() || !data.is_object() || !data.contains("boss")
        || !data["boss"].is_object() || !data["boss"].contains("extraits"))
    {
        std::cout << "Fichier JSON invalide : " << path << std::endl;
        return false;
    }

    for (const auto& entry : data["boss"]["extraits"])
    {
        if (!entry.is_object() || !entry.contains("lignes") || !entry["lignes"].is_array())
        {
            continue;
        }

        // The lines are joined with a '\n', which the player types with Enter
        std::string code;
        for (const auto& line : entry["lignes"])
        {
            if (line.is_string())
            {
                code += (code.empty() ? "" : "\n") + line.get<std::string>();
            }
        }

        if (!code.empty())
        {
            m_codes.push_back(code);
        }
    }

    if (m_codes.empty())
    {
        std::cout << "Aucun code pour le boss dans " << path << std::endl;
        return false;
    }
    return true;
}

bool BossScreen::isNewSeries() const
{
    return isWon() || isGameOver() || m_attemptsLeft == MAX_ATTEMPTS;
}

void BossScreen::start(float textScale)
{
    m_textScale = textScale;
    // The previous series is over (won or lost): the player gets all the attempts back.
    // Otherwise the attempts already lost stay lost, even after leaving the room.
    if (m_state == WON || m_state == GAME_OVER)
    {
        m_attemptsLeft = MAX_ATTEMPTS;
    }

    m_state = FIGHTING;
    m_timerStarted = false;
    m_typed.clear();
    pickCode();
}

// Picks a random code among those that have not been used yet
void BossScreen::pickCode()
{
    if (m_codes.empty())
    {
        return;
    }

    if (m_remainingCodes.empty())
    {
        for (std::size_t i = 0; i < m_codes.size(); ++i)
        {
            m_remainingCodes.push_back(static_cast<int>(i));
        }
    }

    const std::size_t position = std::rand() % m_remainingCodes.size();
    const std::string& code = m_codes[m_remainingCodes[position]];
    m_remainingCodes.erase(m_remainingCodes.begin() + position);

    m_target = sf::String::fromUtf8(code.begin(), code.end());

    // The spaces at the beginning of a line are the indentation
    m_isIndentation.assign(m_target.getSize(), false);
    bool startOfLine = true;
    for (std::size_t i = 0; i < m_target.getSize(); ++i)
    {
        m_isIndentation[i] = startOfLine && m_target[i] == ' ';
        startOfLine = m_target[i] == '\n' || m_isIndentation[i];
    }
    writeIndentation();

    // Fit the largest setting first, then scale down for the two smaller sizes.
    const sf::FloatRect box = toScreen(CODE_BOX, m_windowSize);
    m_codeText.setFont(m_font);
    m_codeText.setString(m_target);
    m_codeText.setFillColor(COLOR_TO_TYPE);
    m_codeText.setPosition(box.left, box.top);

    float size = BASE_FONT_SIZE * 1.2f;
    m_codeText.setCharacterSize(fontSize(size));
    while (size > MIN_FONT_SIZE
           && (m_codeText.getLocalBounds().top + m_codeText.getLocalBounds().height > box.height
               || m_codeText.getLocalBounds().width > box.width))
    {
        size -= 1.f;
        m_codeText.setCharacterSize(fontSize(size));
    }
    m_codeText.setCharacterSize(fontSize(size * m_textScale));
}

void BossScreen::loseAttempt()
{
    --m_attemptsLeft;
    m_state = (m_attemptsLeft > 0) ? LOST : GAME_OVER;
}

void BossScreen::update()
{
    if (m_state == FIGHTING && remainingTime() <= 0.f)
    {
        loseAttempt();
    }
}

bool BossScreen::handleEvent(const sf::Event& event)
{
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
    {
        if (m_state == FIGHTING)
        {
            loseAttempt();
            return m_state != GAME_OVER;   // the last attempt: stay to show the message
        }
        return true;
    }

    if (event.type != sf::Event::TextEntered)
    {
        return false;
    }

    const sf::Uint32 character = event.text.unicode;
    if (m_state == FIGHTING)
    {
        if (character == KEY_BACKSPACE)
        {
            eraseCharacter();
        }
        else if (character == KEY_ENTER)
        {
            typeCharacter('\n');
        }
        else if (character >= 32 && character != 127)
        {
            typeCharacter(character);
        }
    }
    else if (character == KEY_ENTER)
    {
        if (m_state != LOST)
        {
            return true;   // won or game over: back to the menu
        }
        start(m_textScale);   // next attempt
    }

    return false;
}

void BossScreen::typeCharacter(sf::Uint32 character)
{
    if (m_typed.getSize() >= m_target.getSize())
    {
        return;   // everything is typed: only Backspace is useful now
    }

    if (!m_timerStarted)
    {
        m_clock.restart();
        m_timerStarted = true;
    }

    m_typed += sf::String(character);
    writeIndentation();

    // Won only if every letter is correct
    if (m_typed == m_target)
    {
        m_state = WON;
    }
}

// Writes the spaces of the indentation for the player
void BossScreen::writeIndentation()
{
    while (m_typed.getSize() < m_target.getSize() && m_isIndentation[m_typed.getSize()])
    {
        m_typed += ' ';
    }
}

// Erases the last letter, and the indentation that was written after it
void BossScreen::eraseCharacter()
{
    while (!m_typed.isEmpty() && m_isIndentation[m_typed.getSize() - 1])
    {
        m_typed.erase(m_typed.getSize() - 1);
    }

    if (!m_typed.isEmpty())
    {
        m_typed.erase(m_typed.getSize() - 1);
    }
}

int BossScreen::countMistakes() const
{
    int mistakes = 0;
    for (std::size_t i = 0; i < m_typed.getSize(); ++i)
    {
        if (m_typed[i] != m_target[i])
        {
            ++mistakes;
        }
    }
    return mistakes;
}

float BossScreen::remainingTime() const
{
    if (!m_timerStarted)
    {
        return TIME_LIMIT;
    }
    const float remaining = TIME_LIMIT - m_clock.getElapsedTime().asSeconds();
    return remaining > 0.f ? remaining : 0.f;
}

void BossScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_backgroundSprite);

    // ceil: "100" is shown until one full second has passed
    if (m_state == FIGHTING)
    {
        const int seconds = static_cast<int>(std::ceil(remainingTime()));
        drawCentered(window, std::to_string(seconds) + " s", m_boldFont, 38.f,
                     seconds <= 10 ? COLOR_WRONG : BROWN, TIME_BOX);
    }
    drawCentered(window, std::to_string(m_attemptsLeft), m_boldFont, 34.f, BROWN, ATTEMPTS_BOX);

    drawCode(window);
    drawStatusBar(window);
    if (isWaiting())
    {
        drawRules(window);
    }
}

void BossScreen::drawCode(sf::RenderWindow& window) const
{
    if (isWaiting())
    {
        // The rules hide the code, except the first line
        sf::Text firstLine = m_codeText;
        firstLine.setString(m_target.substring(0, m_target.find("\n")));
        window.draw(firstLine);
    }
    else
    {
        window.draw(m_codeText);
    }

    // The typed letters are drawn again on top of the code, in green or in red
    sf::Text letter;
    letter.setFont(m_font);
    letter.setCharacterSize(m_codeText.getCharacterSize());
    for (std::size_t i = 0; i < m_typed.getSize(); ++i)
    {
        const bool correct = m_typed[i] == m_target[i];
        const bool invisible = m_target[i] == ' ' || m_target[i] == '\n';
        if (correct && invisible)
        {
            continue;
        }

        // A mistake on a space or on a line break would be invisible: show a red "_"
        letter.setString(invisible ? sf::String("_") : sf::String(m_target[i]));
        letter.setFillColor(correct ? COLOR_CORRECT : COLOR_WRONG);
        letter.setPosition(m_codeText.findCharacterPos(i));
        window.draw(letter);
    }

    if (m_state == FIGHTING)
    {
        const float size = static_cast<float>(m_codeText.getCharacterSize());
        sf::RectangleShape cursor(sf::Vector2f(3.f, size * 1.15f));
        cursor.setPosition(m_codeText.findCharacterPos(m_typed.getSize()));
        cursor.setFillColor(BROWN);
        window.draw(cursor);
    }
}

void BossScreen::drawRules(sf::RenderWindow& window) const
{
    const auto drawFrame = [&](const sf::FloatRect& area, const sf::Color& color)
    {
        const sf::FloatRect box = toScreen(area, m_windowSize);
        sf::RectangleShape frame(sf::Vector2f(box.width, box.height));
        frame.setPosition(box.left, box.top);
        frame.setFillColor(color);
        frame.setOutlineColor(BROWN);
        frame.setOutlineThickness(4.f);
        window.draw(frame);
    };
    const unsigned int size = static_cast<unsigned int>(std::round(GameConfig::taillePolice(GRANDE) * m_textScale));
    const auto drawLine = [&](int row, const sf::String& text, bool bold, sf::Color color)
    {
        const sf::FloatRect area(RULES_BOX.left, RULES_BOX.top + RULES_TITLE_HEIGHT + 5.f + row * 41.f,
                                 RULES_BOX.width, 41.f);
        dessinerRegle(window, text, bold ? m_boldFont : m_font, size, color, toScreen(area, m_windowSize));
    };

    drawFrame(RULES_BOX, PAPER);
    const sf::FloatRect title(RULES_BOX.left, RULES_BOX.top, RULES_BOX.width, RULES_TITLE_HEIGHT);
    drawFrame(title, GOLD);
    dessinerRegle(window, L"L'examen d'Orlando O.", m_boldFont, size + 4, BROWN, toScreen(title, m_windowSize));
    drawLine(0, L"Recopie le code sans faute en " + std::to_wstring(static_cast<int>(TIME_LIMIT))
             + L" secondes.", true, BROWN);
    const bool last = m_attemptsLeft == 1;
    const std::wstring attempts = last ? L"Dernier essai !" : std::to_wstring(m_attemptsLeft) + L" essais restants.";
    drawLine(1, attempts + L" Après, tu devras repasser tout le cours.", last, last ? COLOR_WRONG : BROWN);
    drawLine(2, L"Entrée : ligne suivante     |     Retour arrière : corriger", false, BROWN);
    drawLine(3, L"Échap : abandonner et perdre un essai.", false, BROWN);
    drawLine(4, L"Écris pour démarrer !", true, COLOR_CORRECT);
}

// Lower frame: mistakes + progress during the fight, then the result
void BossScreen::drawStatusBar(sf::RenderWindow& window) const
{
    if (m_state == WON)
    {
        drawCentered(window, L"Bravo ! Tu as battu Orlando O. !", m_boldFont, 34.f, COLOR_CORRECT, TITLE_BOX);
        drawCentered(window, L"Entrée : retour au menu", m_font, 24.f, BROWN, HELP_BOX);
        return;
    }
    if (m_state == LOST)
    {
        drawCentered(window, L"Temps écoulé ! Orlando O. t'attend...", m_boldFont, 34.f, COLOR_WRONG, TITLE_BOX);
        drawCentered(window, L"Entrée : essai suivant   -   Échap : retour au menu", m_font, 24.f, BROWN, HELP_BOX);
        return;
    }
    if (m_state == GAME_OVER)
    {
        drawCentered(window, L"Orlando O. a gagné ! Tu dois recommencer tout le jeu.", m_boldFont, 34.f, COLOR_WRONG, TITLE_BOX);
        drawCentered(window, L"Entrée : retour au menu", m_font, 24.f, BROWN, HELP_BOX);
        return;
    }

    const int mistakes = countMistakes();
    drawCentered(window, L"À corriger : " + std::to_wstring(mistakes), m_font, 30.f,
                 mistakes > 0 ? COLOR_WRONG : BROWN, MISTAKES_BOX);

    const sf::FloatRect bar = toScreen(BAR_BOX, m_windowSize);
    sf::RectangleShape empty(sf::Vector2f(bar.width, bar.height));
    empty.setPosition(bar.left, bar.top);
    empty.setFillColor(sf::Color(225, 205, 170));
    empty.setOutlineThickness(2.f);
    empty.setOutlineColor(BROWN);
    window.draw(empty);

    const float progress = m_target.isEmpty() ? 0.f
        : static_cast<float>(m_typed.getSize()) / static_cast<float>(m_target.getSize());
    sf::RectangleShape filled(sf::Vector2f(bar.width * progress, bar.height));
    filled.setPosition(bar.left, bar.top);
    filled.setFillColor(sf::Color(90, 160, 90));
    window.draw(filled);
}

void BossScreen::drawCentered(sf::RenderWindow& window, const sf::String& text, const sf::Font& font,
                              float imageSize, const sf::Color& color, const sf::FloatRect& area) const
{
    const sf::FloatRect box = toScreen(area, m_windowSize);
    sf::Text label(text, font, fontSize(imageSize));
    label.setFillColor(color);
    const sf::FloatRect bounds = label.getLocalBounds();
    label.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    label.setPosition(box.left + box.width / 2.f, box.top + box.height / 2.f);
    window.draw(label);
}

unsigned int BossScreen::fontSize(float imageSize) const
{
    return static_cast<unsigned int>(imageSize * m_windowSize.y / static_cast<float>(TAILLE_IMAGE_FOND.y));
}
