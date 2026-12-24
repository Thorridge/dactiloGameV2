#include "TypingTest.h"
#include <algorithm>

namespace
{
    const sf::Color COLOR_TO_TYPE(125, 100, 75);   // letters not typed yet
    const sf::Color COLOR_CORRECT(30, 130, 50);      // correct letter
    const sf::Color COLOR_WRONG(200, 40, 40);     // wrong letter
    const sf::Color CURSOR_COLOR(110, 60, 30);
    const int REWIND_WORDS = 2;         // number of words lost after a mistake
    const float PAUSE_DURATION = 0.5f;   // seconds during which the keyboard is ignored after a mistake
}

TypingTest::TypingTest(const sf::Font& font)
    : m_font(font)
    , m_fontSize(40)
    , m_errors(0)
    , m_finished(false)
    , m_stopped(false)
    , m_timerStarted(false)
    , m_finalTime(0.f)
    , m_rewindEnabled(false)
    , m_paused(false)
{
}

void TypingTest::setText(const std::string& textUtf8, const sf::FloatRect& area, unsigned int fontSize)
{
    m_fontSize = fontSize;
    m_target = sf::String::fromUtf8(textUtf8.begin(), textUtf8.end());
    m_typed.clear();
    m_wordStart = 0;

    m_errors = 0;
    m_finished = false;
    m_stopped = false;
    m_timerStarted = false;
    m_finalTime = 0.f;
    m_paused = false;

    m_displayText.setFont(m_font);
    m_displayText.setCharacterSize(m_fontSize);
    m_displayText.setFillColor(COLOR_TO_TYPE);
    m_displayText.setPosition(area.left, area.top);

    wrapText(area);
    createLetters();
}

// Splits the text into lines: we replace some spaces with a '\n'.
// The displayed text therefore has EXACTLY the same length as m_target, which lets us
// find the position of letter number i with findCharacterPos(i).
void TypingTest::wrapText(const sf::FloatRect& area)
{
    sf::Text measurement("", m_font, m_fontSize);   // only used to measure widths
    sf::String displayText = m_target;

    std::size_t lineStart = 0;
    int lastSpace = -1;

    for (std::size_t i = 0; i < m_target.getSize(); ++i)
    {
        if (m_target[i] == ' ')
        {
            lastSpace = static_cast<int>(i);
        }

        measurement.setString(displayText.substring(lineStart, i - lineStart + 1));

        // The line is too wide: cut at the last space we met
        if (measurement.getLocalBounds().width > area.width - 0.5f * m_fontSize && lastSpace > static_cast<int>(lineStart))
        {
            displayText[lastSpace] = '\n';
            lineStart = lastSpace + 1;
            lastSpace = -1;
        }
    }

    m_displayText.setString(displayText);
    m_lineStarts = {0};
    for (std::size_t i = 0; i < displayText.getSize(); ++i)
    {
        if (displayText[i] == '\n') m_lineStarts.push_back(i + 1);
    }
    const float lineSpacing = m_font.getLineSpacing(m_fontSize);
    m_visibleLines = 1 + static_cast<std::size_t>(
        std::max(0.f, area.height - 1.3f * m_fontSize) / lineSpacing);
}

// Creates one small sf::Text per letter, placed exactly on top of the gray letter.
// When the player types, these letters are drawn over it in green or red.
void TypingTest::createLetters()
{
    m_letters.clear();
    m_letters.reserve(m_target.getSize());

    for (std::size_t i = 0; i < m_target.getSize(); ++i)
    {
        sf::Text letter(sf::String(m_target[i]), m_font, m_fontSize);
        letter.setPosition(m_displayText.findCharacterPos(i));
        m_letters.push_back(letter);
    }
}

void TypingTest::updateColors()
{
    for (std::size_t i = 0; i < m_typed.getSize(); ++i)
    {
        bool correct = (m_typed[i] == m_target[i]);

        // A mistake on a space would be invisible: show a red "_" instead
        if (!correct && m_target[i] == ' ')
        {
            m_letters[i].setString("_");
        }
        else
        {
            m_letters[i].setString(sf::String(m_target[i]));
        }

        m_letters[i].setFillColor(correct ? COLOR_CORRECT : COLOR_WRONG);
    }
}

void TypingTest::handleEvent(const sf::Event& event)
{
    // TextEntered = the character really typed (capitals, accents...)
    if (event.type != sf::Event::TextEntered || m_finished || m_stopped)
    {
        return;
    }

    // Just after a mistake: ignore the keys the player was already pressing
    if (m_paused)
    {
        if (m_pauseClock.getElapsedTime().asSeconds() < PAUSE_DURATION)
        {
            return;
        }
        m_paused = false;
    }

    sf::Uint32 c = event.text.unicode;

    if (c == 8) // Backspace
    {
        if (m_typed.getSize() > m_wordStart)
        {
            m_typed.erase(m_typed.getSize() - 1);
        }
    }
    else if (c >= 32 && c != 127 && m_typed.getSize() < m_target.getSize())
    {
        // The timer starts at the first typed letter
        if (!m_timerStarted)
        {
            m_clock.restart();
            m_timerStarted = true;
        }

        if (m_target[m_typed.getSize()] != c)
        {
            ++m_errors;

            // The wrong letter is not written and the player goes back
            if (m_rewindEnabled)
            {
                rewindWords(REWIND_WORDS);
                m_paused = true;
                m_pauseClock.restart();
                return;
            }
        }

        m_typed += sf::String(c);

        // Finished = the last letter has been typed. Wrong letters do not block the end:
        // they are already counted in m_errors (and shown in red).
        if (m_typed.getSize() == m_target.getSize())
        {
            m_finished = true;
            m_finalTime = m_clock.getElapsedTime().asSeconds();
        }
    }

    updateColors();
}

// Goes back to the start of the word located "count" words before the current one
// (or to the start of the text if there are not enough words).
void TypingTest::rewindWords(int count)
{
    std::size_t position = m_typed.getSize();

    // Start of the current word
    while (position > 0 && m_target[position - 1] != ' ')
    {
        --position;
    }

    for (int i = 0; i < count && position > 0; ++i)
    {
        --position;   // the space before the word
        while (position > 0 && m_target[position - 1] != ' ')
        {
            --position;
        }
    }

    m_typed = m_typed.substring(0, position);
}

bool TypingTest::validateWord()
{
    const std::size_t endIndex = m_typed.getSize();
    if (endIndex <= m_wordStart || (!m_finished && m_target[endIndex - 1] != ' '))
    {
        return false;
    }

    // Lock completed words so Backspace cannot score the same word twice.
    const std::size_t startIndex = m_wordStart;
    m_wordStart = endIndex;
    bool containsLetter = false;
    for (std::size_t i = startIndex; i < endIndex; ++i)
    {
        if (m_typed[i] != m_target[i])
        {
            return false;
        }
        const sf::Uint32 c = m_target[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || (c >= 0xC0 && c <= 0x2AF))
        {
            containsLetter = true;
        }
    }
    return containsLetter;
}

void TypingTest::stop()
{
    if (!m_finished && !m_stopped)
    {
        m_finalTime = getTime();   // read the time BEFORE setting the flag (getTime uses it)
        m_stopped = true;
    }
}

void TypingTest::draw(sf::RenderWindow& window, bool firstLineOnly) const
{
    if (m_lineStarts.empty()) return;

    // Keep the next line visible and follow the cursor after a forced rewind.
    const std::size_t position = m_typed.getSize();
    const auto nextLine = std::upper_bound(m_lineStarts.begin(), m_lineStarts.end(), position);
    const std::size_t lineIndex = nextLine - m_lineStarts.begin() - 1;
    const std::size_t count = firstLineOnly ? 1 : m_visibleLines;
    const std::size_t lastPage = m_lineStarts.size() - std::min(count, m_lineStarts.size());
    const std::size_t contextLines = std::min(lineIndex, count > 2 ? count - 2 : std::size_t(0));
    const std::size_t firstVisibleLine = std::min(lineIndex - contextLines, lastPage);
    const std::size_t startIndex = m_lineStarts[firstVisibleLine];
    const std::size_t endIndex = firstVisibleLine + count < m_lineStarts.size()
        ? m_lineStarts[firstVisibleLine + count] - 1 : m_target.getSize();

    sf::Text visible = m_displayText;
    visible.setString(m_displayText.getString().substring(startIndex, endIndex - startIndex));
    window.draw(visible);

    sf::RenderStates offset;
    offset.transform.translate(0.f, -static_cast<float>(firstVisibleLine) * m_font.getLineSpacing(m_fontSize));
    for (std::size_t i = startIndex; i < position; ++i)
    {
        window.draw(m_letters[i], offset);
    }

    if (!m_finished && !m_stopped)
    {
        sf::RectangleShape cursor(sf::Vector2f(m_fontSize / 14.f + 1.f, m_fontSize * 1.15f));
        cursor.setPosition(m_displayText.findCharacterPos(position) + sf::Vector2f(0.f, m_fontSize * 0.1f));
        cursor.setFillColor(CURSOR_COLOR);
        window.draw(cursor, offset);
    }
}

float TypingTest::getTime() const
{
    if (!m_timerStarted)
    {
        return 0.f;
    }
    return (m_finished || m_stopped) ? m_finalTime : m_clock.getElapsedTime().asSeconds();
}

float TypingTest::getProgress() const
{
    if (m_target.isEmpty())
    {
        return 0.f;
    }
    return static_cast<float>(m_typed.getSize()) / static_cast<float>(m_target.getSize());
}

float TypingTest::getWordsPerMinute() const
{
    float elapsedTime = getTime();
    if (elapsedTime <= 0.f)
    {
        return 0.f;
    }
    return (m_target.getSize() / 5.f) / (elapsedTime / 60.f);
}
