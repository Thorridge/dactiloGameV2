#include "TypingTest.h"
#include <algorithm>

namespace
{
    const sf::Color COLOR_TO_TYPE(125, 100, 75);   // Letters that have not been typed yet.
    const sf::Color COLOR_CORRECT(30, 130, 50);    // Correct letter.
    const sf::Color COLOR_WRONG(200, 40, 40);      // Incorrect letter.
    const sf::Color CURSOR_COLOR(110, 60, 30);
    const int REWIND_WORDS = 2;                    // Number of words lost after a mistake.
    const float PAUSE_DURATION = 0.5f;             // Lockout duration after a mistake.
}

TypingTest::TypingTest(const sf::Font& font)
    : m_font(&font)
    , m_fontSize(40)
    , m_errors(0)
    , m_finished(false)
    , m_stopped(false)
    , m_timerStarted(false)
    , m_finalTime(0.f)
    , m_rewindEnabled(false)
    , m_paused(false)
    , m_elapsedTimeBeforeCopy(0.f)
    , m_pauseTimeBeforeCopy(0.f)
{
}

TypingTest::TypingTest(const TypingTest& other)
    : m_font(other.m_font)
    , m_fontSize(other.m_fontSize)
    , m_lineStarts()
    , m_visibleLines(other.m_visibleLines)
    , m_target(other.m_target)
    , m_typed(other.m_typed)
    , m_displayText(other.m_displayText)
    , m_letters()
    , m_wordStart(other.m_wordStart)
    , m_errors(other.m_errors)
    , m_finished(other.m_finished)
    , m_stopped(other.m_stopped)
    , m_timerStarted(other.m_timerStarted)
    , m_clock()
    , m_finalTime(other.m_finalTime)
    , m_rewindEnabled(other.m_rewindEnabled)
    , m_paused(other.m_paused)
    , m_pauseClock()
    , m_elapsedTimeBeforeCopy(other.getTime())
    , m_pauseTimeBeforeCopy(
          other.m_paused
              ? other.m_pauseTimeBeforeCopy + other.m_pauseClock.getElapsedTime().asSeconds()
              : 0.f)
{
    std::vector<std::size_t> copiedLines;
    copiedLines.reserve(std::max<std::size_t>(other.m_lineStarts.size(), std::size_t(1)));
    copiedLines.insert(copiedLines.end(), other.m_lineStarts.begin(), other.m_lineStarts.end());
    m_lineStarts.swap(copiedLines);

    std::vector<sf::Text> copiedLetters;
    copiedLetters.reserve(std::max<std::size_t>(other.m_letters.size(), std::size_t(1)));

    for (const sf::Text& sourceLetter : other.m_letters)
    {
        copiedLetters.push_back(sourceLetter);
    }

    m_letters.swap(copiedLetters);

    // Clocks belong to each instance; their elapsed values are preserved via offset.
    m_clock.restart();
    m_pauseClock.restart();

    reassociateFont();
}

TypingTest& TypingTest::operator=(const TypingTest& other)
{
    if (this == &other)
    {
        return *this;
    }

    const float elapsedTime = other.getTime();

    const float pauseTime = other.m_paused
        ? other.m_pauseTimeBeforeCopy + other.m_pauseClock.getElapsedTime().asSeconds()
        : 0.f;

    std::vector<std::size_t> copiedLines;
    copiedLines.reserve(std::max<std::size_t>(other.m_lineStarts.size(), std::size_t(1)));
    copiedLines.insert(copiedLines.end(), other.m_lineStarts.begin(), other.m_lineStarts.end());

    std::vector<sf::Text> copiedLetters;
    copiedLetters.reserve(std::max<std::size_t>(other.m_letters.size(), std::size_t(1)));

    for (const sf::Text& sourceLetter : other.m_letters)
    {
        copiedLetters.push_back(sourceLetter);
    }

    sf::String copiedTarget = other.m_target;
    sf::String copiedTyped = other.m_typed;
    sf::Text copiedDisplayText = other.m_displayText;

    m_font = other.m_font;
    m_fontSize = other.m_fontSize;

    m_lineStarts.swap(copiedLines);
    m_visibleLines = other.m_visibleLines;

    m_target = copiedTarget;
    m_typed = copiedTyped;

    m_displayText = copiedDisplayText;
    m_letters.swap(copiedLetters);

    m_wordStart = other.m_wordStart;
    m_errors = other.m_errors;
    m_finished = other.m_finished;
    m_stopped = other.m_stopped;
    m_timerStarted = other.m_timerStarted;

    m_finalTime = other.m_finalTime;
    m_rewindEnabled = other.m_rewindEnabled;
    m_paused = other.m_paused;

    m_elapsedTimeBeforeCopy = elapsedTime;
    m_pauseTimeBeforeCopy = pauseTime;

    // Destination clocks never share internal state with the source.
    m_clock.restart();
    m_pauseClock.restart();

    reassociateFont();

    return *this;
}

TypingTest::~TypingTest() = default;

void TypingTest::reassociateFont()
{
    m_displayText.setFont(*m_font);

    for (sf::Text& letter : m_letters)
    {
        letter.setFont(*m_font);
    }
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

    m_elapsedTimeBeforeCopy = 0.f;
    m_pauseTimeBeforeCopy = 0.f;

    m_clock.restart();
    m_pauseClock.restart();

    m_displayText.setFont(*m_font);
    m_displayText.setCharacterSize(m_fontSize);
    m_displayText.setFillColor(COLOR_TO_TYPE);
    m_displayText.setPosition(area.left, area.top);

    wrapText(area);
    createLetters();
}

// Splits text into lines by replacing selected spaces with line breaks.
// The displayed text length stays identical to the target text.
void TypingTest::wrapText(const sf::FloatRect& area)
{
    sf::Text measurement("", *m_font, m_fontSize);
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

        // The line is too wide: wrap at the last space encountered.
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
        if (displayText[i] == '\n')
        {
            m_lineStarts.push_back(i + 1);
        }
    }

    const float lineSpacing = m_font->getLineSpacing(m_fontSize);

    m_visibleLines = 1 + static_cast<std::size_t>(
        std::max(0.f, area.height - 1.3f * m_fontSize) / lineSpacing);
}

// Creates one sf::Text object per letter and places it over the matching grey glyph.
void TypingTest::createLetters()
{
    m_letters.clear();
    m_letters.reserve(m_target.getSize());

    for (std::size_t i = 0; i < m_target.getSize(); ++i)
    {
        sf::Text letter(sf::String(m_target[i]), *m_font, m_fontSize);
        letter.setPosition(m_displayText.findCharacterPos(i));
        m_letters.push_back(letter);
    }
}

void TypingTest::updateColors()
{
    for (std::size_t i = 0; i < m_typed.getSize(); ++i)
    {
        bool correct = (m_typed[i] == m_target[i]);

        // An error on a space would be invisible: show an underscore character.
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
    // TextEntered supplies the actual character typed, including capitals and accents.
    if (event.type != sf::Event::TextEntered || m_finished || m_stopped)
    {
        return;
    }

    // After a mistake, ignore keys already held during the short pause.
    if (m_paused)
    {
        const float pauseTime = m_pauseTimeBeforeCopy + m_pauseClock.getElapsedTime().asSeconds();

        if (pauseTime < PAUSE_DURATION)
        {
            return;
        }

        m_paused = false;
        m_pauseTimeBeforeCopy = 0.f;
    }

    sf::Uint32 c = event.text.unicode;

    if (c == 8)
    {
        if (m_typed.getSize() > m_wordStart)
        {
            m_typed.erase(m_typed.getSize() - 1);
        }
    }
    else if (c >= 32 && c != 127 && m_typed.getSize() < m_target.getSize())
    {
        // The timer starts on the first typed letter.
        if (!m_timerStarted)
        {
            m_elapsedTimeBeforeCopy = 0.f;
            m_clock.restart();
            m_timerStarted = true;
        }

        if (m_target[m_typed.getSize()] != c)
        {
            ++m_errors;

            // In rewind mode, a mistake pushes the player back and briefly locks the keyboard.
            if (m_rewindEnabled)
            {
                rewindWords(REWIND_WORDS);
                m_paused = true;
                m_pauseTimeBeforeCopy = 0.f;
                m_pauseClock.restart();
                return;
            }
        }

        m_typed += sf::String(c);

        // The test finishes on the last letter; errors have already been counted and shown.
        if (m_typed.getSize() == m_target.getSize())
        {
            m_finished = true;
            m_finalTime = getTime();
        }
    }

    updateColors();
}

// Moves back to the start of the word located "count" words before the current word.
void TypingTest::rewindWords(int count)
{
    std::size_t position = m_typed.getSize();

    // Finds the start of the current word.
    while (position > 0 && m_target[position - 1] != ' ')
    {
        --position;
    }

    for (int i = 0; i < count && position > 0; ++i)
    {
        --position;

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

    // Locks completed words so Backspace cannot validate them more than once.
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
        m_finalTime = getTime();
        m_stopped = true;
    }
}

void TypingTest::draw(sf::RenderWindow& window, bool firstLineOnly) const
{
    if (m_lineStarts.empty())
    {
        return;
    }

    // Keeps the next line visible and tracks the cursor after a forced rewind.
    const std::size_t position = m_typed.getSize();

    const auto nextLine = std::upper_bound(m_lineStarts.begin(), m_lineStarts.end(), position);
    const std::size_t lineIndex = nextLine - m_lineStarts.begin() - 1;

    const std::size_t count = firstLineOnly ? 1 : m_visibleLines;
    const std::size_t lastPage = m_lineStarts.size() - std::min(count, m_lineStarts.size());

    const std::size_t contextLines = std::min(lineIndex, count > 2 ? count - 2 : std::size_t(0));
    const std::size_t firstVisibleLine = std::min(lineIndex - contextLines, lastPage);

    const std::size_t startIndex = m_lineStarts[firstVisibleLine];

    const std::size_t endIndex = firstVisibleLine + count < m_lineStarts.size()
        ? m_lineStarts[firstVisibleLine + count] - 1
        : m_target.getSize();

    sf::Text visible = m_displayText;
    visible.setString(m_displayText.getString().substring(startIndex, endIndex - startIndex));

    window.draw(visible);

    sf::RenderStates offset;

    offset.transform.translate(
        0.f,
        -static_cast<float>(firstVisibleLine) * m_font->getLineSpacing(m_fontSize));

    for (std::size_t i = startIndex; i < position; ++i)
    {
        window.draw(m_letters[i], offset);
    }

    if (!m_finished && !m_stopped)
    {
        sf::RectangleShape cursor(
            sf::Vector2f(m_fontSize / 14.f + 1.f, m_fontSize * 1.15f));

        cursor.setPosition(
            m_displayText.findCharacterPos(position) +
            sf::Vector2f(0.f, m_fontSize * 0.1f));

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

    return (m_finished || m_stopped)
        ? m_finalTime
        : m_elapsedTimeBeforeCopy + m_clock.getElapsedTime().asSeconds();
}

float TypingTest::getProgress() const
{
    if (m_target.isEmpty())
    {
        return 0.f;
    }

    return static_cast<float>(m_typed.getSize()) /
           static_cast<float>(m_target.getSize());
}

float TypingTest::getWordsPerMinute() const
{
    const float elapsedTime = getTime();

    if (elapsedTime <= 0.f)
    {
        return 0.f;
    }

    return (m_target.getSize() / 5.f) / (elapsedTime / 60.f);
}
