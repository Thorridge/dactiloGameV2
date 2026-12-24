#ifndef GAMECONFIG_H
#define GAMECONFIG_H

// The screens of the game (the state machine of Game)
enum GameState
{
    INTRO,   // intro video, shown at startup
    MENU,
    SETTINGS,
    LEVEL_SELECTION,
    RULES,
    PLAYING,
    BOSS_VIDEO,   // Orlando's video, shown before the final fight
    BOSS   //Final fight, opened with the door of the menu
};

enum Difficulty
{
    EASY,
    MEDIUM,
    HARD,
    DIFFICULTY_COUNT
};

enum TextSize
{
    SMALL = 0,
    NORMAL = 1,
    LARGE = 2
};

// Settings chosen in the settings screen.
// "volume" / "textSize" are the values being edited; the "applied..." ones
// are the values validated with the "Apply" button (the ones the game should use).
struct GameConfig
{
    int volume;
    int textSize;
    int appliedVolume;
    int appliedTextSize;

    GameConfig()
        : volume(50)
        , textSize(NORMAL)
        , appliedVolume(50)
        , appliedTextSize(NORMAL)
    {
    }

    static unsigned int fontSize(int choice)
    {
        if (choice == SMALL) return 27;
        if (choice == LARGE) return 41;
        return 34;
    }

    float textScale() const
    {
        return static_cast<float>(fontSize(appliedTextSize)) / fontSize(LARGE);
    }

    void discardChanges()
    {
        volume = appliedVolume;
        textSize = appliedTextSize;
    }

    void apply()
    {
        appliedVolume = volume;
        appliedTextSize = textSize;
    }
};

#endif
