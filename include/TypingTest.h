#ifndef TYPINGTEST_H
#define TYPINGTEST_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// =============================================================================
// TypingTest = the typing "engine". It is the same for ALL levels.
//
// It takes care of:
//   - displaying a text to type, with automatic line wrapping
//   - reading the keys typed by the player (SFML TextEntered event)
//   - coloring each letter: green = correct, red = wrong
//   - counting the errors and measuring the time
//
// It does NOT draw the background, the boxes or the buttons: that is the job of
// LevelScreen (the decor changes from one level to another).
// =============================================================================
class TypingTest
{
public:
    explicit TypingTest(const sf::Font& font);

    // Prepares a new text. "area" = rectangle of the screen where the text is drawn
    // (lines are wrapped so they do not exceed its width).
    void setText(const std::string& textUtf8, const sf::FloatRect& area, unsigned int fontSize);

    // true = a mistake sends the player two words back and blocks the keyboard for a moment.
    // false (default) = the wrong letter is written in red and Backspace corrects it.
    void setRewindEnabled(bool active) { m_rewindEnabled = active; }

    // To be called for every SFML event: handles the typed keys.
    void handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window, bool firstLineOnly = false) const;

    // Stops the test (typing is ignored from now on). Used when the time runs out.
    void stop();

    bool hasStarted() const { return m_timerStarted; }
    // Called after a printable character in word-scoring mode only.
    bool validateWord();

    bool  isFinished() const { return m_finished; }   // last letter reached (errors are counted)
    bool  isStopped() const { return m_stopped; }     // stopped by stop()
    unsigned int fontSize() const { return m_fontSize; }
    int   getErrors() const { return m_errors; }
    float getTime() const;           // seconds (the timer starts at the 1st letter)
    float getProgress() const;     // from 0.0 (nothing typed) to 1.0 (complete text)
    float getWordsPerMinute() const;   // 1 word = 5 characters (usual convention)

private:
    void wrapText(const sf::FloatRect& area);
    void createLetters();
    void updateColors();
    void rewindWords(int count);  //Called after a mistake, only if m_rewindEnabled

    const sf::Font& m_font;
    unsigned int m_fontSize;
    std::vector<std::size_t> m_lineStarts;
    std::size_t m_visibleLines = 1;

    sf::String m_target;   // the text to type
    sf::String m_typed;  // what the player has typed so far

    sf::Text m_displayText;          // the whole text, in gray
    std::vector<sf::Text> m_letters;  // one letter = one sf::Text, repainted green/red once typed

    std::size_t m_wordStart = 0;
    int m_errors;
    bool m_finished;
    bool m_stopped;
    bool m_timerStarted;
    sf::Clock m_clock;
    float m_finalTime;
    bool m_rewindEnabled;         // see setRewindEnabled()
    bool m_paused;            // true just after a mistake: the keyboard is ignored
    sf::Clock m_pauseClock;
};

#endif
