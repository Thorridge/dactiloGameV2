#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <array>
#include "BossScreen.h"
#include "GameConfig.h"
#include "IntroVideo.h"
#include "Niveau1Screen.h"
#include "Niveau2Screen.h"
#include "Niveau3Screen.h"
#include "Niveau4Screen.h"
#include "Niveau5Screen.h"
#include "ParametresScreen.h"

// The game: owns the window and switches between the screens (see enum GameState).
class Game
{
public:
    Game();
    bool init();
    void run();

private:
    void adjustView();                                  // keeps the 1920 x 1080 view on any window size
    void processEvents();
    void handleClick(const sf::Vector2f& mousePosition);       // click in logical coordinates
    void handleLevelSelection(const sf::Vector2f& mousePosition);  // clicks on the level selection screen
    void openLevel(int levelNumber);
    bool areAllLevelsCompleted() const;                 // opens the door of the final boss
    std::array<int, DIFFICULTY_COUNT> m_completedLevels{};
    int m_bookPileClicks = 0;                           // see BOOK_PILE in Game.cpp
    void drawProgress();
    void unlockEverything();                            // shortcut of the presentation, see BOOK_PILE
    void openBoss();                                    // plays Orlando's video first, if needed
    void startBossFight();
    void leaveBoss();
    void loadRules();
    void drawRules();
    bool isVideoPlaying() const { return m_currentState == INTRO || m_currentState == BOSS_VIDEO; }
    IntroVideo& currentVideo() { return m_currentState == BOSS_VIDEO ? m_bossVideo : m_intro; }
    void finishVideo();                               // intro -> menu, Orlando's video -> boss fight
    void update();
    void render();

    sf::RenderWindow m_window;
    GameState m_currentState;
    Difficulty m_difficulty;
    int m_levelNumber;
    GameConfig m_config;
    sf::Font m_font;

    // A full-screen background image
    struct Background
    {
        sf::Texture texture;
        sf::Sprite sprite;

        bool load(const char* path);
    };

    Background m_menu;
    Background m_rules;
    Background m_selections[DIFFICULTY_COUNT];   // one level selection background per difficulty

    sf::FloatRect m_playButton;
    sf::FloatRect m_settingsButton;
    sf::FloatRect m_quitButton;
    sf::FloatRect m_backButton;

    IntroVideo m_intro;
    IntroVideo m_bossVideo;
    bool m_bossVideoLoaded = false;                    // false = no file: the fight starts directly
    bool m_ignoreTextInput = false;                        // the key that skips the video must not be typed in the fight
    SettingsScreen m_settingsScreen;

    // The five levels (see Niveau1Screen.h to add one more)
    Level1Screen m_level1;
    Level2Screen m_level2;
    Level3Screen m_level3;
    Level4Screen m_level4;
    Level5Screen m_level5;
    LevelScreen* m_currentLevel;   // level being played (nullptr outside the PLAYING state)
    BossScreen m_boss;
};

#endif