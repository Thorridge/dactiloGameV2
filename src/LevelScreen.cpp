#include "LevelScreen.h"
#include "ScreenUtils.h"
#include "TextLoader.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
    // All the positions below were measured on the background image (1672 x 941).
    // They are converted automatically to the logical screen (see screenRect).
    const int TARGET_SCORE = 400;
    const int POINTS_PER_WORD = 5;
    const float COMBO_MAX = 3.f;

    std::string formatNumber(float value)
    {
        const int wholePart = static_cast<int>(value);
        return std::to_string(wholePart) + (value > wholePart ? ",5" : "");
    }

    const float BACK_X = 731.f, BACK_Y = 106.f;                                       // top-left corner of the Back button
    const float TEXT_X = 250.f, TEXT_Y = 342.f, TEXT_WIDTH = 1175.f, TEXT_HEIGHT = 285.f;     // area of the text to type (inside the big frame)
    const float TIME_X = 517.f, TIME_Y = 121.f, TIME_WIDTH = 173.f, TIME_HEIGHT = 60.f;       // "Time remaining" field
    const float COMBO_X = 1278.f, COMBO_Y = 93.f, COMBO_WIDTH = 155.f, COMBO_HEIGHT = 54.f;       // "Current combo" field
    const float SCORE_X = 1278.f, SCORE_Y = 158.f, SCORE_WIDTH = 155.f, SCORE_HEIGHT = 53.f;      // "Current score" field

    // Lower frame (status bar): inside it x = 215..1458, y = 713..806
    const float BAR_X = 480.f, BAR_Y = 751.f, BAR_WIDTH = 940.f, BAR_HEIGHT = 18.f;       // progress bar
    const float ERRORS_X = 250.f, ERRORS_Y = 740.f;                                    // "Errors : N"
    const float MESSAGE_CENTER_X = 836.f;                                                // center of the frame (result message)

    // Hair, in logical coordinates: it crosses the whole text
    const float HAIR_X = 290.f, HAIR_Y = 350.f, HAIR_WIDTH = 1340.f;

    // The popups are a bit rarer in HARD, because going back two words is added to them
    const float HARD_POPUP_DELAY_FACTOR = 1.3f;

    const sf::Color BROWN(95, 50, 20);

}

LevelScreen::LevelScreen(int levelNumber, const sf::Font& font, const sf::Vector2u& windowSize)
    : m_levelNumber(levelNumber)
    , m_font(font)
    , m_windowSize(windowSize)
    , m_backButton(0.f, 0.f, 0.f, 0.f)   // set in loadResources(), once the image size is known
    , m_textArea(screenRect(TEXT_X, TEXT_Y, TEXT_WIDTH, TEXT_HEIGHT, windowSize))
    , m_timeField(screenRect(TIME_X, TIME_Y, TIME_WIDTH, TIME_HEIGHT, windowSize))
    , m_comboField(screenRect(COMBO_X, COMBO_Y, COMBO_WIDTH, COMBO_HEIGHT, windowSize))
    , m_scoreField(screenRect(SCORE_X, SCORE_Y, SCORE_WIDTH, SCORE_HEIGHT, windowSize))
    , m_lastTextIndex(-1)
    , m_difficulty(MEDIUM)
    , m_typing(font)
    , m_popups(font, m_boldFont)
{
}

bool LevelScreen::loadResources()
{
    // Background: stretched over the whole logical screen
    if (!m_backgroundTexture.loadFromFile("assets/images/fond_level.png"))
    {
        std::cout << "Could not load fond_level.png" << std::endl;
        return false;
    }
    m_backgroundSprite.setTexture(m_backgroundTexture);
    m_backgroundSprite.setScale(
        static_cast<float>(m_windowSize.x) / m_backgroundTexture.getSize().x,
        static_cast<float>(m_windowSize.y) / m_backgroundTexture.getSize().y
    );

    // Back button: a transparent PNG placed between the time box and the combo box.
    // The clickable rectangle is exactly the one covered by the image.
    if (!m_backTexture.loadFromFile("assets/images/bouton_retour.png"))
    {
        std::cout << "Could not load bouton_retour.png" << std::endl;
        return false;
    }
    m_backButton = screenRect(BACK_X, BACK_Y,
                                  static_cast<float>(m_backTexture.getSize().x),
                                  static_cast<float>(m_backTexture.getSize().y), m_windowSize);
    m_backSprite.setTexture(m_backTexture);
    m_backSprite.setPosition(m_backButton.left, m_backButton.top);
    m_backSprite.setScale(
        m_backButton.width / m_backTexture.getSize().x,
        m_backButton.height / m_backTexture.getSize().y
    );

    if (!m_boldFont.loadFromFile("assets/fonts/arialbd.ttf"))
    {
        std::cout << "Could not load arialbd.ttf" << std::endl;
        return false;
    }

    // Constraints. The game stays playable if one of these files is missing.
    if (m_hairTexture.loadFromFile("assets/images/popUps/popUp_cheuveux.png"))
    {
        m_hairTexture.setSmooth(true);
        const float scale = HAIR_WIDTH / m_hairTexture.getSize().x;
        m_hairSprite.setTexture(m_hairTexture, true);
        m_hairSprite.setScale(scale, scale);
        m_hairSprite.setPosition(HAIR_X, HAIR_Y);
    }
    else
    {
        std::cout << "Could not load popUp_cheuveux.png" << std::endl;
    }

    if (m_buzzerBuffer.loadFromFile("assets/sounds/buzzer.wav"))
    {
        m_buzzer.setBuffer(m_buzzerBuffer);
    }
    else
    {
        std::cout << "Could not load buzzer.wav" << std::endl;
    }

    m_popups.loadResources();

    // Texts of each difficulty (assets/textes.json)
    return loadTexts("assets/textes.json", "facile", m_texts[EASY])
        && loadTexts("assets/textes.json", "moyen", m_texts[MEDIUM])
        && loadTexts("assets/textes.json", "difficile", m_texts[HARD]);
}

void LevelScreen::start(Difficulty difficulty, const GameConfig& config)
{
    m_difficulty = difficulty;
    const std::vector<std::string>& texts = m_texts[m_difficulty];

    if (texts.empty())
    {
        return;
    }

    // Pick a random text, different from the previous one when there are several
    int index;
    do
    {
        index = std::rand() % static_cast<int>(texts.size());
    } while (texts.size() > 1 && index == m_lastTextIndex);
    m_lastTextIndex = index;

    m_buzzer.setVolume(static_cast<float>(config.appliedVolume));
    m_typing.setText(texts[index], m_textArea, GameConfig::fontSize(config.appliedTextSize));

    m_score = 0.f;
    m_combo = 1.f;
    m_phase = Phase::Waiting;


    m_typing.setRewindEnabled(m_difficulty == HARD);
    m_popups.clear();
    m_buzzer.stop();

    onStart();
}

void LevelScreen::finishChallenge(Phase result)
{
    m_phase = result;
    m_typing.stop();
    m_popups.clear();
    m_buzzer.stop();
    if (result == Phase::Won)
    {
        onFinish();
    }
}

void LevelScreen::update()
{
    if (m_phase != Phase::Running)
    {
        return;
    }
    const float elapsedTime = m_typing.getTime();
    if (elapsedTime >= timeLimit())
    {
        finishChallenge(Phase::TimeUp);
        return;
    }
    m_popups.update(elapsedTime);
}

bool LevelScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (m_phase == Phase::Running && remainingTime() <= 0.f)
    {
        finishChallenge(Phase::TimeUp);
        return false;
    }
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        const auto mousePosition = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        if (isResultVisible())
        {
            return levelSelectionButton().contains(mousePosition);
        }
        return !m_popups.handleClick(mousePosition) && m_backButton.contains(mousePosition);
    }
    if (isResultVisible() || event.type != sf::Event::TextEntered)
    {
        return false;
    }

    const int previousErrors = m_typing.getErrors();
    m_typing.handleEvent(event);
    if (m_phase == Phase::Waiting && m_typing.hasStarted())
    {
        m_phase = Phase::Running;
        m_popups.start(m_difficulty != EASY,
                          m_difficulty == HARD ? HARD_POPUP_DELAY_FACTOR : 1.f);
    }
    if (m_typing.getErrors() > previousErrors)
    {
        m_combo = 1.f;
        if (m_difficulty != EASY && m_buzzer.getBuffer())
        {
            m_buzzer.play();
        }
    }
    if (event.text.unicode >= 32 && event.text.unicode != 127 && m_typing.validateWord())
    {
        m_score += POINTS_PER_WORD * m_combo;
        m_combo = std::min(COMBO_MAX, m_combo + 0.5f);
    }

    if (m_score >= TARGET_SCORE)
    {
        finishChallenge(Phase::Won);
    }
    else if (m_typing.isFinished())
    {
        finishChallenge(Phase::TextExhausted);
    }
    return false;
}

void LevelScreen::draw(sf::RenderWindow& window) const
{
    window.draw(m_backgroundSprite);
    if (!isResultVisible())
    {
        window.draw(m_backSprite);
    }

    drawFields(window);
    m_typing.draw(window, m_phase == Phase::Waiting);
    drawStatusBar(window);

    drawExtras(window);

    if (m_phase != Phase::Running)
    {
        drawPanel(window);
        return;
    }
    // Constraints, on top of everything
    if (m_difficulty != MEDIUM)
    {
        window.draw(m_hairSprite);
    }
    m_popups.draw(window);
}

unsigned int LevelScreen::scaledFontSize(float imageSize) const
{
    return static_cast<unsigned int>(imageSize * m_windowSize.y / static_cast<float>(BACKGROUND_SIZE.y));
}

sf::Vector2f LevelScreen::screenPosition(float x, float y) const
{
    sf::FloatRect r = screenRect(x, y, 0.f, 0.f, m_windowSize);
    return sf::Vector2f(r.left, r.top);
}

// Seconds left before the time limit (the timer starts at the first typed letter)
float LevelScreen::remainingTime() const
{
    float remaining = timeLimit() - m_typing.getTime();
    return remaining > 0.f ? remaining : 0.f;
}

// Writes a value centered inside one of the empty fields of the background image
void LevelScreen::drawFieldText(sf::RenderWindow& window, const std::string& value,
                                          const sf::FloatRect& field) const
{
    sf::Text text;
    text.setFont(m_boldFont);
    text.setCharacterSize(scaledFontSize(38.f));
    text.setFillColor(BROWN);
    text.setString(value);

    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(field.left + field.width / 2.f, field.top + field.height / 2.f);
    window.draw(text);
}

// The three boxes at the top of the screen
void LevelScreen::drawFields(sf::RenderWindow& window) const
{
    // ceil: "90" is shown until one full second has passed, and "0" only when time is up
    int seconds = static_cast<int>(std::ceil(remainingTime()));
    drawFieldText(window, std::to_string(seconds) + " s", m_timeField);

    drawFieldText(window, "x" + formatNumber(m_combo), m_comboField);
    drawFieldText(window, formatNumber(m_score), m_scoreField);
}

// Writes a message centered horizontally in the lower frame
void LevelScreen::drawCenteredMessage(sf::RenderWindow& window, const sf::String& message,
                                         const sf::Font& font, float imageSize, const sf::Color& color,
                                         float imageY) const
{
    sf::Text text;
    text.setFont(font);
    text.setCharacterSize(scaledFontSize(imageSize));
    text.setFillColor(color);
    text.setString(message);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.f, 0.f);
    text.setPosition(screenPosition(MESSAGE_CENTER_X, imageY));
    window.draw(text);
}

// Lower frame: errors + progress bar while playing, a message once the game is over
void LevelScreen::drawStatusBar(sf::RenderWindow& window) const
{
    // Errors on the left
    sf::Text errors;
    errors.setFont(m_font);
    errors.setCharacterSize(scaledFontSize(30.f));
    errors.setFillColor(BROWN);
    errors.setString("Erreurs : " + std::to_string(m_typing.getErrors()));
    errors.setPosition(screenPosition(ERRORS_X, ERRORS_Y));
    window.draw(errors);

    // Progress bar: fills up as the player types
    sf::FloatRect area = screenRect(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, m_windowSize);

    sf::RectangleShape background(sf::Vector2f(area.width, area.height));
    background.setPosition(area.left, area.top);
    background.setFillColor(sf::Color(225, 205, 170));
    background.setOutlineThickness(2.f);
    background.setOutlineColor(BROWN);
    window.draw(background);

    const float progress = std::min(1.f, m_score / TARGET_SCORE);
    sf::RectangleShape fillBar(sf::Vector2f(area.width * progress, area.height));
    fillBar.setPosition(area.left, area.top);
    fillBar.setFillColor(sf::Color(90, 160, 90));
    window.draw(fillBar);
}

sf::FloatRect LevelScreen::levelSelectionButton() const
{
    return screenRect(600.f, 551.f, 472.f, 64.f, m_windowSize);
}

void LevelScreen::drawPanel(sf::RenderWindow& window) const
{
    const sf::Color ink(72, 36, 20);
    const sf::Color lightGold(255, 195, 89);
    const sf::Color paper(255, 233, 190);
    const auto drawFrame = [&](sf::FloatRect area, sf::Color color, float border)
    {
        sf::RectangleShape shape({area.width, area.height});
        shape.setPosition(area.left, area.top);
        shape.setFillColor(color);
        shape.setOutlineColor(ink);
        shape.setOutlineThickness(border);
        window.draw(shape);
    };
    const auto drawBox = [&](float x, float y, float width, float h, sf::Color color, float border)
    {
        drawFrame(screenRect(x, y, width, h, m_windowSize), color, border);
    };
    const auto drawLine = [&](const sf::String& text, float y, float textSize, bool bold)
    {
        drawCenteredMessage(window, text, bold ? m_boldFont : m_font,
                              textSize, ink, y);
    };

    if (m_phase == Phase::Waiting)
    {
        // Below the first line of the passage and above the progress bar.
        const unsigned int font = m_typing.fontSize();
        const float rowSpacing = (font + 9.f) / (m_windowSize.y / float(BACKGROUND_SIZE.y));
        const float top = 402.f;
        const float titleHeight = rowSpacing + 10.f;
        drawBox(245, top, 1185, titleHeight + 4 * rowSpacing + 14, paper, 4);
        drawBox(245, top, 1185, titleHeight, lightGold, 3);

        const char* names[] = {"Facile", "Moyen", "Difficile"};
        const wchar_t* languages[] = {
            L"Anglais. Un cheveu gêne la lecture.",
            L"Français. Clique sur les fenêtres et les insectes.",
            L"Latin. Attention au cheveu, aux fenêtres et aux insectes."
        };
        const wchar_t* errors[] = {
            L"Une erreur remet le combo à x1.",
            L"Une erreur déclenche le buzzer et remet le combo à x1.",
            L"Erreur : buzzer, recul de 2 mots et combo à x1."
        };
        drawRuleText(window, sf::String("Niveau ") + std::to_string(m_levelNumber) + " - " + names[m_difficulty]
                      + L"    |    Objectif : " + std::to_string(TARGET_SCORE) + L" points    |    " + formatNumber(timeLimit()) + L" s",
                      m_boldFont, font + 4, ink, screenRect(245, top, 1185, titleHeight, m_windowSize));
        const auto drawRule = [&](int row, const sf::String& content, bool bold)
        {
            drawRuleText(window, content, bold ? m_boldFont : m_font, font, ink,
                          screenRect(245, top + titleHeight + 7 + row * rowSpacing, 1185, rowSpacing, m_windowSize));
        };
        drawRule(0, languages[m_difficulty], false);
        drawRule(1, sf::String(std::to_string(POINTS_PER_WORD)) + L" points par mot. Combo +0,5 jusqu'à x"
              + formatNumber(COMBO_MAX) + L".", false);
        drawRule(2, errors[m_difficulty], false);
        drawRule(3, L"Écris pour démarrer ! Bats le chrono avant la fin du texte.", true);
        return;
    }

    const bool victory = m_phase == Phase::Won;
    drawBox(0, 0, 1672, 941, sf::Color(30, 13, 5, 155), 0);
    drawBox(413, 291, 846, 359, paper, 5);
    drawBox(413, 291, 846, 82, victory ? sf::Color(173, 219, 139) : sf::Color(255, 163, 126), 4);
    drawLine(victory ? L"Niveau réussi !" : L"Niveau perdu", 308, 38, true);
    if (victory)
    {
        drawLine(L"Bravo, tu as atteint l’objectif !", 405, 29, false);
    }
    else
    {
        drawLine(m_phase == Phase::TimeUp ? L"Le temps s’est écoulé."
              : L"Fin du texte. Objectif non atteint.", 405, 29, false);
    }
    drawLine(sf::String(L"Score : ") + formatNumber(m_score) + " / " + std::to_string(TARGET_SCORE), 465, 34, true);
    drawFrame(levelSelectionButton(), lightGold, 3);
    drawLine(L"Retour au choix du niveau", 564, 27, true);
}
