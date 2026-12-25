#ifndef LEVELSCREEN_H
#define LEVELSCREEN_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "GameConfig.h"
#include "PopupManager.h"
#include "ResourceFactory.h"
#include "TypingTest.h"

// =============================================================================
// LevelScreen = the BASE of every level.
//
// A level is a screen with:
//   - the decor assets/images/fond_level.png, which contains three boxes at the top
//     ("Time remaining", "Current combo", "Current score"), a big frame for the text
//     to type, and a lower frame used as a status bar
//   - a "Back" button (assets/images/bouton_retour.png) to go back to level selection
//   - a text to type, picked at random in assets/textes.json among the texts of THIS level
//   - a countdown in the "Time remaining" box (the level ends when it reaches 0)
//   - All levels: a timed score challenge with a start and result panel
//   - in the lower frame: the errors and a progress bar, then the result at the end
//   - the constraints of the difficulty, which add up (see start()):
//       EASY    : a hair on the screen
//       MEDIUM     : popups and insects (PopupManager) + a buzzer at every mistake
//       HARD : all constraints, and a mistake sends the player two words back
//
// All of this is already done here. To create a new level we rewrite nothing: we copy
// Level1Screen.h (see that file) and add texts in the JSON. The particularities of a
// level go into the "extension points" (virtual methods) of the protected section.
//
// Coordinates: the screen is the logical 1920 x 1080 view (see ScreenUtils.h). The positions
// of the boxes were measured on the 1672 x 941 background image and converted with
// screenRect().
// =============================================================================
class LevelScreen
{
public:
    // levelNumber = level number (1, 2, 3...). It determines the time limit.
    // windowSize = size of the logical screen (VIEW_SIZE converted to integers).
    LevelScreen(int levelNumber, const sf::Font& font, const sf::Vector2u& windowSize);
    virtual ~LevelScreen() {}

    // Asks the factory for the background, the Back button, the bold font, the texts...
    // The five levels share the same objects (Flyweight, see ResourceFactory.h).
    // To be called once, at startup.
    bool loadResources(ResourceFactory& resources);

    // To be called every time the player ENTERS the level: picks a new text.
    void start(Difficulty difficulty, const GameConfig& config);


    // To be called every frame: watches the countdown and moves the popups.
    void update();

    // Returns true if the player clicked on "Back".
    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    void draw(sf::RenderWindow& window) const;

    bool hasWon() const { return m_phase == Phase::Won; }

protected:
    // ---- Extension points: override them in a special level ----

    // Time limit of the level, in seconds. Shown in the "Time remaining" box.
    virtual float timeLimit() const { return 100.f - 10.f * m_levelNumber; }

    // Called at the start of every game (after the text has been chosen).
    virtual void onStart() {}

    // Called once on victory.
    virtual void onFinish() {}

    // To draw an extra element (decor, lives...). Drawn last.
    virtual void drawExtras(sf::RenderWindow& window) const { (void)window; }

    // Read access for special levels
    int levelNumber() const { return m_levelNumber; }
    const TypingTest& typing() const { return m_typing; }
    unsigned int scaledFontSize(float imageSize) const;       // font size adapted to the screen
    sf::Vector2f screenPosition(float x, float y) const; // position measured on the image -> screen

private:
    enum class Phase { Waiting, Running, Won, TextExhausted, TimeUp };
    bool isResultVisible() const { return m_phase != Phase::Waiting && m_phase != Phase::Running; }
    void finishChallenge(Phase result);
    void drawPanel(sf::RenderWindow& window) const;
    sf::FloatRect levelSelectionButton() const;

    void drawFields(sf::RenderWindow& window) const;      // time / combo / score boxes
    void drawFieldText(sf::RenderWindow& window, const std::string& value,
                                const sf::FloatRect& field) const;
    void drawStatusBar(sf::RenderWindow& window) const;   // lower frame
    void drawCenteredMessage(sf::RenderWindow& window, const sf::String& message,
                               const sf::Font& font, float imageSize, const sf::Color& color,
                               float imageY) const;
    float remainingTime() const;

    int m_levelNumber;
    const sf::Font& m_font;
    sf::Vector2u m_windowSize;

    // Extrinsic state: each level has its own sprites and sound (position, scale, volume...).
    // They only point to the textures and to the sound buffer shared by the factory.
    const sf::Font* m_boldFont;   // shared, owned by ResourceFactory
    sf::Sprite m_backgroundSprite;
    sf::Sprite m_backSprite;
    sf::Sprite m_hairSprite;
    sf::Sound m_buzzer;

    sf::FloatRect m_backButton;
    sf::FloatRect m_textArea;
    sf::FloatRect m_timeField;
    sf::FloatRect m_comboField;
    sf::FloatRect m_scoreField;

    const std::vector<std::string>* m_texts[DIFFICULTY_COUNT];   // one list per difficulty, shared (ResourceFactory)
    int m_lastTextIndex;
    Difficulty m_difficulty;

    Phase m_phase = Phase::Waiting;
    float m_score = 0.f;
    float m_combo = 1.f;

    TypingTest m_typing;
    PopupManager m_popups;
};

#endif
