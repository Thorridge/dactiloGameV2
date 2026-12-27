#ifndef TYPINGTEST_H
#define TYPINGTEST_H

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>

// =============================================================================
// TypingTest is the shared typing engine across all levels.
// It displays the text, handles input, colours letters, counts errors,
// and measures time. LevelScreen remains responsible for scenery and buttons.
// =============================================================================
class TypingTest
{
public:
    explicit TypingTest(const sf::Font& font);
    TypingTest(const TypingTest& other);
    TypingTest& operator=(const TypingTest& other);
    ~TypingTest();

    // Prepares new text within the given area, with automatic line wrapping.
    void setText(const std::string& textUtf8, const sf::FloatRect& area, unsigned int fontSize);

    // In rewind mode, a mistake moves back two words and briefly locks the keyboard.
    // Otherwise, the incorrect letter appears in red and can be corrected with Backspace.
    void setRewindEnabled(bool active) { m_rewindEnabled = active; }

    // Handles SFML events and typed characters.
    void handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window, bool firstLineOnly = false) const;

    // Stops the test and ignores subsequent keystrokes.
    void stop();

    bool hasStarted() const { return m_timerStarted; }
    // Called after a printable character in per-word scoring mode.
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

    const sf::Font* m_font; // Non-owning pointer to the shared typeface.
    unsigned int m_fontSize;
    std::vector<std::size_t> m_lineStarts;
    std::size_t m_visibleLines = 1;

    sf::String m_target;
    sf::String m_typed;

    sf::Text m_displayText;
    std::vector<sf::Text> m_letters;

    std::size_t m_wordStart = 0;
    int m_errors;
    bool m_finished;
    bool m_stopped;
    bool m_timerStarted;
    sf::Clock m_clock;
    float m_finalTime;
    bool m_rewindEnabled;
    bool m_paused;
    sf::Clock m_pauseClock;

    // Time already elapsed before restarting the clocks during a copy.
    float m_elapsedTimeBeforeCopy;
    float m_pauseTimeBeforeCopy;
};

#endif
