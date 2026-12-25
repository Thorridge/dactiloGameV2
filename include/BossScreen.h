#ifndef BOSSSCREEN_H
#define BOSSSCREEN_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "ResourceFactory.h"

// =============================================================================
// BossScreen = the final fight against Orlando O.
//
// The player must type a piece of Angular code before the end of the countdown:
//   - the code is picked at random in assets/boss.json
//   - a panel explains the rules until the first letter is typed
//   - Enter goes to the next line, the indentation is written automatically
//   - a wrong letter is written in red and must be corrected with Backspace:
//     the fight is won only when the whole code is correct
//   - leaving the fight with Escape counts as a lost attempt
//   - when there is no attempt left, the player must restart the whole game
//
// It does not inherit from LevelScreen: the boss has none of the constraints of the
// levels (hair, popups, buzzer, going back) and its text has several lines.
// All the positions were measured on fond_boss_final.png (see screenRect in ScreenUtils.h).
// =============================================================================
class BossScreen
{
public:
    BossScreen(const sf::Font& font, const sf::Vector2u& windowSize);

    // Loads the background, the bold font and the codes. To be called once, at startup.
    // The bold font is shared with the levels (Flyweight, see ResourceFactory.h).
    bool loadResources(ResourceFactory& resources);

    // To be called every time the player enters the boss room: starts a new fight.
    void start(float textScale);

    // To be called every frame: watches the countdown.
    void update();

    // Returns true when the player leaves the boss room.
    bool handleEvent(const sf::Event& event);

    void draw(sf::RenderWindow& window) const;

    bool isWon() const { return m_state == WON; }
    bool isGameOver() const { return m_state == GAME_OVER; }   // no attempt left

    // True when the next fight is the first of a series (all the attempts are available)
    bool isNewSeries() const;

private:
    enum State { FIGHTING, WON, LOST, GAME_OVER };

    bool loadCodes(const std::string& path);
    void pickCode();
    void loseAttempt();

    // Typing
    void typeCharacter(sf::Uint32 character);
    void eraseCharacter();
    void writeIndentation();
    int countMistakes() const;   // red letters still on the screen
    float remainingTime() const;

    // Drawing
    void drawCode(sf::RenderWindow& window) const;
    void drawRules(sf::RenderWindow& window) const;   // panel shown before the first letter
    void drawStatusBar(sf::RenderWindow& window) const;
    void drawCentered(sf::RenderWindow& window, const sf::String& text, const sf::Font& font,
                      float imageSize, const sf::Color& color, const sf::FloatRect& area) const;
    unsigned int fontSize(float imageSize) const;   // size on the image -> size on the screen

    const sf::Font& m_font;   // owned by Game, shared by all the screens
    sf::Vector2u m_windowSize;
    const sf::Font* m_boldFont;   // shared, owned by ResourceFactory
    sf::Sprite m_backgroundSprite;

    std::vector<std::string> m_codes;
    std::vector<int> m_remainingCodes;   // codes not used yet, so that two attempts differ

    sf::String m_target;                 // the code to type
    sf::String m_typed;                  // what the player has typed so far
    std::vector<bool> m_isIndentation;   // true = space written automatically
    sf::Text m_codeText;                 // the whole code, also used to place each letter

    bool isWaiting() const { return m_state == FIGHTING && !m_timerStarted; }

    float m_textScale = 1.f;
    State m_state;
    int m_attemptsLeft;
    bool m_timerStarted;                 // the countdown starts at the first typed letter
    sf::Clock m_clock;
};

#endif
