#ifndef TYPINGTEST_H
#define TYPINGTEST_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>

// =============================================================================
// TypingTest is the common typing engine across all levels.
// It displays the text, handles input, colors letters, counts errors,
// and measures time. LevelScreen remains responsible for scenery and buttons.
// =============================================================================
class TypingTest
{
public:
    TypingTest();
    explicit TypingTest(const sf::Font& font);
    TypingTest(const TypingTest& other);
    TypingTest& operator=(const TypingTest& other);
    ~TypingTest();

    // Associates a font with an object constructed without a font.
    // Must be called before setText() when the default constructor is used.
    void setFont(const sf::Font& font);

    void setText(const std::string& textUtf8, const sf::FloatRect& area, unsigned int fontSize);

    void setRewindEnabled(bool active) { m_rewindEnabled = active; }

    void handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window, bool firstLineOnly = false) const;

    void stop();

    bool hasStarted() const { return m_timerStarted; }
    bool validateWord();

    bool isFinished() const { return m_finished; }
    bool isStopped() const { return m_stopped; }
    unsigned int fontSize() const { return m_fontSize; }
    int getErrors() const { return m_errors; }
    float getTime() const;
    float getProgress() const;
    float getWordsPerMinute() const;

private:
    void wrapText(const sf::FloatRect& area);
    void createLetters();
    void updateColors();
    void rewindWords(int count);
    void reassociateFont();

    const sf::Font* m_font = nullptr;
    unsigned int m_fontSize = 40;
    std::vector<std::size_t> m_lineStarts;
    std::size_t m_visibleLines = 1;

    sf::String m_target;
    sf::String m_typed;

    sf::Text m_displayText;
    std::vector<sf::Text> m_letters;

    std::size_t m_wordStart = 0;
    int m_errors = 0;
    bool m_finished = false;
    bool m_stopped = false;
    bool m_timerStarted = false;
    sf::Clock m_clock;
    float m_finalTime = 0.f;
    bool m_rewindEnabled = false;
    bool m_paused = false;
    sf::Clock m_pauseClock;

    float m_elapsedTimeBeforeCopy = 0.f;
    float m_pauseTimeBeforeCopy = 0.f;
};

#endif