#include "Game.h"
#include "ScreenUtils.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>
#include <typeinfo>

namespace
{
    // Door on the right of the menu (logical coordinates): entrance of the final boss
    const sf::FloatRect BOSS_DOOR(1450.f, 170.f, 235.f, 520.f);

    // Shortcut for the presentation: 3 clicks on the pile of books unlock the 15 levels
    // and the door of the final boss (nothing is started: the player chooses where to go)
    const sf::FloatRect BOOK_PILE(1062.f, 722.f, 240.f, 166.f);

    const sf::FloatRect RULES_BUTTON(1483.f, 106.f, 228.f, 89.f);
    // Coordinates in the original 1448 x 1086 artwork.
    const sf::FloatRect RULES_BACK_BUTTON(540.f, 882.f, 366.f, 122.f);

    // Clickable zones of the level selection screen (logical 1920 x 1080 coordinates,
    // see VIEW_SIZE in ScreenUtils.h): the two arrows that change the difficulty, then the
    // five level boxes (box number i opens level i + 1).
    const sf::FloatRect LEFT_ARROW(247.f, 556.f, 98.f, 151.f);
    const sf::FloatRect RIGHT_ARROW(1594.f, 556.f, 97.f, 151.f);
    // ...and the five level boxes (box number i opens level i + 1)
    const std::array<sf::FloatRect, 5> LEVEL_BUTTONS = {{
        {398.f, 374.f, 321.f, 216.f},
        {795.f, 374.f, 339.f, 216.f},
        {1207.f, 374.f, 340.f, 216.f},
        {592.f, 664.f, 339.f, 216.f},
        {1007.f, 664.f, 340.f, 216.f}
    }};
}

Game::Game()
    : m_window(sf::VideoMode::getDesktopMode(), "Dactylo Speed Simulator", sf::Style::Fullscreen)
    , m_currentState(INTRO)   // the game starts with the intro video
    , m_difficulty(EASY)
    , m_levelNumber(0)
    // Menu buttons (logical coordinates)
    , m_playButton(783.f, 250.f, 330.f, 95.f)
    , m_settingsButton(783.f, 370.f, 330.f, 95.f)
    , m_quitButton(783.f, 490.f, 330.f, 95.f)
    , m_backButton(228.f, 108.f, 240.f, 90.f)
    , m_settingsScreen(m_font, VIEW_SIZE)
    , m_level1(m_font, sf::Vector2u(VIEW_SIZE))
    , m_level2(m_font, sf::Vector2u(VIEW_SIZE))
    , m_level3(m_font, sf::Vector2u(VIEW_SIZE))
    , m_level4(m_font, sf::Vector2u(VIEW_SIZE))
    , m_level5(m_font, sf::Vector2u(VIEW_SIZE))
    , m_currentLevel(nullptr)
    , m_boss(m_font, sf::Vector2u(VIEW_SIZE))
{
}

void Game::adjustView()
{
    const sf::Vector2u size = m_window.getSize();
    if (size.x == 0 || size.y == 0)
    {
        return;
    }

    // Keep the 16:9 ratio of the logical screen
    const float screenRatio = static_cast<float>(size.x) / size.y;
    const float viewRatio = VIEW_SIZE.x / VIEW_SIZE.y;
    sf::FloatRect area(0.f, 0.f, 1.f, 1.f);

    // Center the game without stretching the buttons on screens that are not 16:9.
    if (screenRatio > viewRatio)
    {
        area.width = viewRatio / screenRatio;
        area.left = (1.f - area.width) / 2.f;
    }
    else
    {
        area.height = screenRatio / viewRatio;
        area.top = (1.f - area.height) / 2.f;
    }

    // The view always covers 1920 x 1080 logical units; the viewport is the part of the
    // window where it is drawn (black bars around it when the ratio differs).
    sf::View view(sf::FloatRect(0.f, 0.f, VIEW_SIZE.x, VIEW_SIZE.y));
    view.setViewport(area);
    m_window.setView(view);
}

bool Game::Background::load(const char* path)
{
    if (!texture.loadFromFile(path))
    {
        std::cerr << "Could not load " << path << std::endl;
        return false;
    }

    sprite.setTexture(texture);
    // Stretch the image over the whole logical screen
    sprite.setScale(
        VIEW_SIZE.x / texture.getSize().x,
        VIEW_SIZE.y / texture.getSize().y
    );
    return true;
}

bool Game::init()
{
    adjustView();
    m_window.setKeyRepeatEnabled(false);   // holding a key must not type the same letter again and again
    m_window.setFramerateLimit(60);
    std::srand(static_cast<unsigned int>(std::time(nullptr)));   // random texts differ at every launch

    if (!m_menu.load("assets/images/fond.png") ||
        !m_selections[EASY].load("assets/images/fond_level_facile.png") ||
        !m_selections[MEDIUM].load("assets/images/fond_level_moyen.png") ||
        !m_selections[HARD].load("assets/images/fond_level_difficile.png"))
    {
        return false;
    }

    loadRules();

    if (!m_font.loadFromFile("assets/fonts/arial.ttf"))
    {
        std::cout << "Could not load the font" << std::endl;
        return false;
    }

    // The levels and the boss share their resources through the factory (Flyweight)
    if (!m_settingsScreen.loadResources() ||
        !m_level1.loadResources(m_resources) || !m_level2.loadResources(m_resources) ||
        !m_level3.loadResources(m_resources) || !m_level4.loadResources(m_resources) ||
        !m_level5.loadResources(m_resources) || !m_boss.loadResources(m_resources))
    {
        return false;
    }
    m_resources.printStatistics();   // shows the effect of the Flyweight in the console

    // Without the intro the game is still playable: we go straight to the menu.
    if (m_intro.load("assets/video/intro.mpg", "assets/video/intro.ogg", VIEW_SIZE, m_font))
    {
        m_intro.start(static_cast<float>(m_config.appliedVolume));
    }
    else
    {
        m_currentState = MENU;
    }

    // Same for Orlando's video: without it, the boss fight starts directly.
    m_bossVideoLoaded = m_bossVideo.load("assets/video/boss.mpg", "assets/video/boss.ogg", VIEW_SIZE, m_font);

    return true;
}

void Game::run()
{
    while (m_window.isOpen())
    {
        processEvents();
        if (!m_window.isOpen())
        {
            break;
        }

        update();
        render();
    }
}

void Game::processEvents()
{
    sf::Event event;
    while (m_window.pollEvent(event))
    {
        // State at the start of the event: a click that OPENS a level must not also
        // be sent to that level.
        const GameState previousState = m_currentState;

        if (event.type == sf::Event::Closed)
        {
            m_window.close();
            return;
        }

        if (event.type == sf::Event::Resized)
        {
            adjustView();
        }
        else if (isVideoPlaying())
        {
            // Escape, Space, Enter or a click on the "Skip" button skip the video.
            const bool skipKey = event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Escape ||
                 event.key.code == sf::Keyboard::Space ||
                 event.key.code == sf::Keyboard::Enter);

            if (event.type == sf::Event::MouseMoved)
            {
                const sf::Vector2i pixel(event.mouseMove.x, event.mouseMove.y);
                currentVideo().updateHover(m_window.mapPixelToCoords(pixel));   // hover effect on the button
            }
            else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
            {
                const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
                if (currentVideo().isSkipClicked(m_window.mapPixelToCoords(pixel)))
                {
                    finishVideo();
                }
            }
            else if (skipKey)
            {
                m_ignoreTextInput = true;
                finishVideo();
            }
        }
        else if (m_currentState == BOSS && m_ignoreTextInput && event.type == sf::Event::TextEntered)
        {
            // Character of the Space or Enter key that has just skipped the video
            m_ignoreTextInput = false;
        }
        else if (m_currentState == BOSS)
        {
            if (event.type == sf::Event::KeyPressed || event.type == sf::Event::KeyReleased)
            {
                m_ignoreTextInput = false;
            }

            // The boss handles Escape itself: leaving the fight costs an attempt
            if (m_boss.handleEvent(event))
            {
                leaveBoss();
            }
        }
        else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
        {
            if (m_currentState == MENU)
            {
                m_window.close();
                return;
            }

            const bool returnToSelection = m_currentState == PLAYING || m_currentState == RULES;
            m_currentState = returnToSelection ? LEVEL_SELECTION : MENU;
        }
        else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
        {
            const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
            // Ignore clicks in the black bars, then convert to logical coordinates
            if (m_window.getViewport(m_window.getView()).contains(pixel))
            {
                handleClick(m_window.mapPixelToCoords(pixel));
                if (!m_window.isOpen())
                {
                    return;
                }
            }
        }

        // While playing, the level receives the events (typed letters, click on Back).
        // It returns true when the player clicked on "Back".
        if (previousState == PLAYING && m_currentState == PLAYING && m_currentLevel)
        {
            const bool goBack = m_currentLevel->handleEvent(event, m_window);
            if (m_currentLevel->hasWon() && m_levelNumber > m_completedLevels[m_difficulty])
            {
                m_completedLevels[m_difficulty] = m_levelNumber;
            }
            if (goBack)
            {
                m_currentState = LEVEL_SELECTION;
            }
        }
    }
}

void Game::handleClick(const sf::Vector2f& mousePosition)
{
    if (m_currentState == MENU)
    {
        if (BOOK_PILE.contains(mousePosition))
        {
            if (++m_bookPileClicks == 3)
            {
                m_bookPileClicks = 0;
                unlockEverything();
            }
            return;
        }
        m_bookPileClicks = 0;
        if (m_playButton.contains(mousePosition))
        {
            m_difficulty = EASY;
            m_levelNumber = 0;
            m_currentState = LEVEL_SELECTION;
        }
        else if (m_settingsButton.contains(mousePosition))
        {
            m_settingsScreen.open(m_config);
            m_currentState = SETTINGS;
        }
        else if (m_quitButton.contains(mousePosition))
        {
            m_window.close();
        }
        else if (BOSS_DOOR.contains(mousePosition) && areAllLevelsCompleted())
        {
            openBoss();
        }
    }
    else if (m_currentState == LEVEL_SELECTION)
    {
        handleLevelSelection(mousePosition);
    }
    else if (m_currentState == RULES)
    {
        const sf::Vector2f point = m_rules.sprite.getInverseTransform().transformPoint(mousePosition);
        if (RULES_BACK_BUTTON.contains(point))
        {
            m_currentState = LEVEL_SELECTION;
        }
    }
    else if (m_currentState == SETTINGS && m_settingsScreen.handleClick(mousePosition, m_config))
    {
        m_currentState = MENU;
    }
}

void Game::handleLevelSelection(const sf::Vector2f& mousePosition)
{
    if (m_backButton.contains(mousePosition))
    {
        m_currentState = MENU;
        return;
    }

    if (RULES_BUTTON.contains(mousePosition))
    {
        m_currentState = RULES;
        return;
    }

    if (m_difficulty != EASY && LEFT_ARROW.contains(mousePosition))
    {
        m_difficulty = (m_difficulty == MEDIUM) ? EASY : MEDIUM;
        return;
    }

    if (m_difficulty != HARD && RIGHT_ARROW.contains(mousePosition))
    {
        m_difficulty = (m_difficulty == MEDIUM) ? HARD : MEDIUM;
        return;
    }

    for (std::size_t i = 0; i < LEVEL_BUTTONS.size(); ++i)
    {
        if (LEVEL_BUTTONS[i].contains(mousePosition))
        {
            openLevel(static_cast<int>(i) + 1);
            return;
        }
    }
}

// Starts level "levelNumber". To add a level, add a case here (see Level1Screen.h).
// The difficulty (m_difficulty) chooses the texts and the constraints (see LevelScreen.h).
void Game::openLevel(int levelNumber)
{
    if (levelNumber > m_completedLevels[m_difficulty] + 1)
    {
        return;
    }
    switch (levelNumber)
    {
    case 1:
        m_currentLevel = &m_level1;
        break;
    case 2:
        m_currentLevel = &m_level2;
        break;
    case 3:
        m_currentLevel = &m_level3;
        break;
    case 4:
        m_currentLevel = &m_level4;
        break;
    case 5:
        m_currentLevel = &m_level5;
        break;
    default:
        std::cout << "Level " << levelNumber << " is not available yet" << std::endl;
        return;   // stay on the selection screen
    }

    m_levelNumber = levelNumber;
    // Introspection: the static type of the pointer is LevelScreen, but typeid gives the
    // real class of the object at run time (it works because LevelScreen is polymorphic).
    std::cout << "Level opened: " << typeid(*m_currentLevel).name() << std::endl;
    m_currentLevel->start(m_difficulty, m_config);   // picks a new text
    m_currentState = PLAYING;
}

bool Game::areAllLevelsCompleted() const
{
    return std::all_of(m_completedLevels.begin(), m_completedLevels.end(),
        [](int n) { return n == static_cast<int>(LEVEL_BUTTONS.size()); });
}

void Game::unlockEverything()
{
    m_completedLevels.fill(static_cast<int>(LEVEL_BUTTONS.size()));
}

void Game::openBoss()
{
    // Orlando announces three attempts: his video is only shown before the first one.
    if (m_bossVideoLoaded && m_boss.isNewSeries())
    {
        m_bossVideo.start(static_cast<float>(m_config.appliedVolume));
        m_currentState = BOSS_VIDEO;
        return;
    }

    startBossFight();
}

void Game::startBossFight()
{
    m_boss.start(m_config.textScale());
    m_currentState = BOSS;
}

void Game::leaveBoss()
{
    if (m_boss.isGameOver())
    {
        m_completedLevels.fill(0);
    }
    m_currentState = MENU;
}

void Game::drawProgress()
{
    const sf::Color brown(69, 34, 18);
    auto badge = [&](float x, float y, float width, sf::String labelText, sf::Color color)
    {
        auto background = roundedRect({x - width / 2.f, y - 22.f, width, 44.f}, 15.f);
        background.setFillColor(color);
        background.setOutlineColor(brown);
        background.setOutlineThickness(3.f);
        m_window.draw(background);
        sf::Text label(labelText, m_font, 24);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(brown);
        const auto r = label.getLocalBounds();
        label.setOrigin(r.left + r.width / 2.f, r.top + r.height / 2.f);
        label.setPosition(x, y);
        m_window.draw(label);
    };

    const sf::Color green(181, 224, 139), lightGold(255, 202, 106), sand(245, 220, 189);
    if (m_currentState == MENU)
    {
        const int total = m_completedLevels[EASY] + m_completedLevels[MEDIUM] + m_completedLevels[HARD];
        if (areAllLevelsCompleted())
            badge(1568, 632, 224, L"Boss final", green);
        else
            badge(1568, 632, 224, sf::String("Boss : ") + std::to_string(total) + " / 15", sand);
        return;
    }
    const int completed = m_completedLevels[m_difficulty];
    for (std::size_t i = 0; i < LEVEL_BUTTONS.size(); ++i)
    {
        const auto& area = LEVEL_BUTTONS[i];
        const float x = area.left + area.width / 2.f;
        const float y = area.top + area.height - 25.f;
        if (static_cast<int>(i) < completed)
            badge(x, y, 168, L"Réussi", green);
        else if (static_cast<int>(i) == completed)
            badge(x, y, 168, L"Jouer", lightGold);
        else
            badge(x, y, 168, L"Verrouillé", sand);
    }
}

void Game::finishVideo()
{
    currentVideo().stop();
    if (m_currentState == BOSS_VIDEO)
    {
        startBossFight();
    }
    else
    {
        m_currentState = MENU;
    }
}

void Game::update()
{
    if (isVideoPlaying())
    {
        currentVideo().update();   // decodes the frames matching the sound position
        if (currentVideo().isFinished())
        {
            finishVideo();
        }
    }
    else if (m_currentState == SETTINGS)
    {
        m_settingsScreen.update(m_config);
    }
    else if (m_currentState == PLAYING && m_currentLevel != nullptr)
    {
        m_currentLevel->update();   // countdown
    }
    else if (m_currentState == BOSS)
    {
        m_boss.update();
    }
}

void Game::loadRules()
{
    const char* path = "assets/images/fond_reglement.png";
    if (std::ifstream(path).good() && m_rules.texture.loadFromFile(path))
    {
        m_rules.texture.setSmooth(true);
        m_rules.sprite.setTexture(m_rules.texture);
    }

    // Center the parchment and use its coordinates for the Back button.
    const float scale = std::min(VIEW_SIZE.x / 1448.f, VIEW_SIZE.y / 1086.f);
    m_rules.sprite.setScale(scale, scale);
    m_rules.sprite.setPosition((VIEW_SIZE.x - 1448.f * scale) / 2.f,
                                    (VIEW_SIZE.y - 1086.f * scale) / 2.f);
}

void Game::drawRules()
{
    sf::RectangleShape overlay(VIEW_SIZE);
    overlay.setFillColor(sf::Color(0, 0, 0, 185));
    m_window.draw(overlay);

    if (m_rules.sprite.getTexture())
    {
        m_window.draw(m_rules.sprite);
        return;
    }

    // Draw the rules directly if the PNG is missing.
    const sf::RenderStates transformState(m_rules.sprite.getTransform());
    const sf::Color brown(69, 32, 13);
    const sf::Color lightGold(255, 190, 80);
    auto drawFrame = [&](sf::FloatRect area, sf::Color background, float border)
    {
        sf::RectangleShape rect({area.width, area.height});
        rect.setPosition(area.left, area.top);
        rect.setFillColor(background);
        rect.setOutlineColor(brown);
        rect.setOutlineThickness(border);
        m_window.draw(rect, transformState);
    };
    auto drawText = [&](const wchar_t* content, float x, float y, unsigned int size, bool title)
    {
        sf::Text line(content, m_font, size);
        line.setFillColor(brown);
        if (title)
        {
            line.setStyle(sf::Text::Bold);
            const auto bounds = line.getLocalBounds();
            line.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        }
        line.setPosition(x, y);
        m_window.draw(line, transformState);
    };

    drawFrame({64, 55, 1320, 976}, lightGold, 8);
    drawFrame({85, 76, 1278, 934}, sf::Color(255, 226, 179), 3);
    drawFrame({425, 93, 598, 108}, lightGold, 4);
    drawText(L"Règlement", 724, 147, 63, true);
    drawText(L"Le but du jeu est simple : recopier un maximum de mots avant la fin\n"
          L"du temps imparti. Plus tu enchaînes les mots sans faire d'erreur, plus\n"
          L"ton combo augmente et plus tu gagnes de points. Pour débloquer le\n"
          L"niveau suivant, tu devras atteindre le score demandé.", 141, 229, 34, false);
    drawText(L"Mécanismes des difficultés", 724, 451, 44, true);
    drawText(L"Facile : les textes sont en anglais et des cheveux gênent ta lecture\n"
          L"à l'écran.", 141, 500, 33, false);
    drawText(L"Moyen : les textes sont en français. Des fenêtres pop-up apparaissent\n"
          L"et un buzzer retentit en cas d'erreur.", 141, 602, 33, false);
    drawText(L"Difficile : les textes sont en latin. Toutes les contraintes précédentes\n"
          L"se cumulent et chaque erreur te fait reculer de deux mots.", 141, 704, 33, false);
    drawText(L"À toi de rester rapide, précis et concentré pour obtenir le meilleur score possible !",
          141, 819, 29, false);
    drawFrame(RULES_BACK_BUTTON, lightGold, 5);
    drawText(L"Retour", 723, 943, 56, true);
}

void Game::render()
{
    m_window.clear(sf::Color::Black);   // the black bars around the view stay black

    if (isVideoPlaying())
    {
        currentVideo().draw(m_window);
    }
    else if (m_currentState == MENU)
    {
        m_window.draw(m_menu.sprite);
        drawProgress();
    }
    else if (m_currentState == LEVEL_SELECTION || m_currentState == RULES)
    {
        m_window.draw(m_selections[m_difficulty].sprite);
        if (m_currentState == RULES)
        {
            drawRules();
        }
        else
        {
            drawProgress();
        }
    }
    else if (m_currentState == PLAYING && m_currentLevel != nullptr)
    {
        m_currentLevel->draw(m_window);
    }
    else if (m_currentState == BOSS)
    {
        m_boss.draw(m_window);
    }
    else if (m_currentState == SETTINGS)
    {
        m_settingsScreen.draw(m_window);
    }

    m_window.display();
}