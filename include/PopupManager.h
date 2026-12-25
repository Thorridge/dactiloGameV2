#ifndef POPUPMANAGER_H
#define POPUPMANAGER_H

#include <SFML/Graphics.hpp>
#include <vector>
#include "ResourceFactory.h"

// =============================================================================
// PopupManager = the distractions that hide the text: fake notifications and insects.
//
//   - they appear one after the other while the player is typing
//   - they stay on the screen until the player CLICKS on them
//   - they are all removed when the game ends or restarts
//
// The sizes, the delays and the messages are at the top of PopupManager.cpp.
// All the positions are in logical coordinates (see VIEW_SIZE in ScreenUtils.h).
// =============================================================================
class PopupManager
{
public:
    explicit PopupManager(const sf::Font& font);

    // Asks the factory for the images of assets/images/popUps/ (shared by all the levels).
    // A missing image is reported in the console, but the game stays playable.
    void loadResources(ResourceFactory& resources);

    // To be called at the start of every game. "active" = false: nothing ever appears.
    // "delayFactor" > 1 makes the distractions rarer.
    void start(bool active, float delayFactor);

    // To be called every frame. "elapsedTime" = seconds since the first typed letter.
    void update(float elapsedTime);

    // Removes everything at once (end of the game).
    void clear();

    // Returns true if the click closed something.
    bool handleClick(const sf::Vector2f& mousePosition);

    void draw(sf::RenderWindow& window) const;

private:
    enum { ICON_COUNT = 4, INSECT_COUNT = 2 };

    enum InsectState { ABSENT, APPROACHING, LANDED, FLEEING };

    struct Popup
    {
        int message;             // index in the list of messages
        sf::FloatRect area;      // clickable rectangle = the whole window
    };

    void addPopup();
    void addInsect();
    void moveInsect(float dt);
    void drawPopup(sf::RenderWindow& window, const Popup& popup) const;
    bool isMessageVisible(int message) const;

    const sf::Font& m_font;

    // Shared resources, owned by ResourceFactory (nullptr = file not found)
    const sf::Font* m_boldFont;
    const sf::Texture* m_icons[ICON_COUNT];
    const sf::Texture* m_insects[INSECT_COUNT];
    std::vector<int> m_loadedInsects;   // indexes of the insects whose image was found

    bool m_active;
    float m_delayFactor;
    float m_nextPopupTime;     // time (see update) of the next popup
    float m_nextInsectTime;   // same thing for the next insect

    std::vector<Popup> m_popups;   // the last one is drawn on top

    InsectState m_insectState;     // only one insect at a time
    sf::Sprite m_insect;
    sf::Vector2f m_insectTarget;   // where it lands
    float m_insectAge;            // seconds since it appeared (used to animate it)
    sf::Clock m_clock;           // time between two frames
};

#endif
