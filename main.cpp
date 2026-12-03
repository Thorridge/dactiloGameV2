#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// ============================================================================
// ENUMERATIONS & TYPES PARTAGES
// ============================================================================

enum EtatEcran
{
    MENU,
    SELECTION_NIVEAU,
    LEVEL,
    PARAMETRES
};

enum class SessionState
{
    Ready,
    Running,
    Paused,
    Completed,
    Failed
};

enum class GameEventType
{
    CorrectInput,
    IncorrectInput,
    ComboReached,
    LevelCompleted,
    TimeUp
};

enum class DifficultyName
{
    Facile,
    Moyen,
    Difficile,
    Extreme
};

struct GameEvent
{
    GameEventType type;
    char character = '\0';
    int value = 0;
};

// ============================================================================
// PATTERN FLYWEIGHT : DIFFICULTY, DIFFICULTYFACTORY, LEVEL, LEVELREPOSITORY
// ============================================================================

class Difficulty
{
private:
    DifficultyName name;
    std::string theme;
    double scoreMultiplier;
    double timeFactor;
    bool resetComboOnError;

public:
    Difficulty(DifficultyName n, std::string t, double mult, double tFactor, bool resetCombo)
        : name(n), theme(std::move(t)), scoreMultiplier(mult), timeFactor(tFactor),
          resetComboOnError(resetCombo) {}

    DifficultyName getName() const { return name; }
    const std::string& getTheme() const { return theme; }
    double getScoreMultiplier() const { return scoreMultiplier; }
    double getTimeFactor() const { return timeFactor; }
    bool mustResetCombo() const { return resetComboOnError; }

    std::string getLabel() const
    {
        switch (name)
        {
            case DifficultyName::Facile: return "Facile";
            case DifficultyName::Moyen: return "Moyen";
            case DifficultyName::Difficile: return "Difficile";
            case DifficultyName::Extreme: return "Extreme";
        }
        return "Facile";
    }
};

class DifficultyFactory
{
private:
    std::map<DifficultyName, Difficulty> cache;

public:
    DifficultyFactory()
    {
        cache.emplace(DifficultyName::Facile,
            Difficulty(DifficultyName::Facile, "Le Cheveu", 1.0, 1.0, false));
        cache.emplace(DifficultyName::Moyen,
            Difficulty(DifficultyName::Moyen, "Recul 2 mots", 1.35, 0.95, true));
        cache.emplace(DifficultyName::Difficile,
            Difficulty(DifficultyName::Difficile, "Pop-ups", 1.75, 0.90, true));
        cache.emplace(DifficultyName::Extreme,
            Difficulty(DifficultyName::Extreme, "Spirale & Code", 2.25, 0.85, true));
    }

    const Difficulty& getDifficulty(DifficultyName name) const
    {
        auto it = cache.find(name);
        if (it == cache.end())
        {
            return cache.at(DifficultyName::Facile);
        }
        return it->second;
    }
};

struct Level
{
    int number = 1;
    int wordCount = 10;
    double maxDuration = 60.0;
    int basePoints = 50;
    int targetScore = 300;
    std::string text;
    const Difficulty* difficulty = nullptr;

    Level() = default;
    Level(int num, int wc, double dur, int pts, int quota, std::string txt, const Difficulty& diff)
        : number(num), wordCount(wc), maxDuration(dur), basePoints(pts),
          targetScore(quota), text(std::move(txt)), difficulty(&diff) {}

    const Difficulty& getDifficulty() const { return *difficulty; }
};

class LevelRepository
{
private:
    std::array<Level, 12> levels;
    std::mt19937 rng;

    std::string makeText(const std::vector<std::string>& pool, int count)
    {
        std::uniform_int_distribution<std::size_t> dist(0, pool.size() - 1);
        std::ostringstream oss;
        std::string prev;
        for (int i = 0; i < count; ++i)
        {
            std::string w = pool[dist(rng)];
            if (pool.size() > 1 && w == prev)
            {
                w = pool[(dist(rng) + 1) % pool.size()];
            }
            prev = w;
            if (i > 0) oss << ' ';
            oss << w;
        }
        return oss.str();
    }

public:
    LevelRepository() : rng(static_cast<unsigned int>(std::time(nullptr))) {}

    void loadLevels(const DifficultyFactory& factory)
    {
        const std::vector<std::string> facile = {
            "chat", "jeu", "mot", "vite", "note", "clic", "salle", "taper", "main", "idee"
        };
        const std::vector<std::string> moyen = {
            "clavier,", "rythme.", "stress!", "ecran", "faute?", "saisir", "copier", "valider", "sourire"
        };
        const std::vector<std::string> difficile = {
            "Orlando", "Christine", "compilation", "algorithme", "reflexes", "concentration", "pression"
        };
        const std::vector<std::string> extreme = {
            "for(int i=0;i<n;++i);", "std::vector<int> v;", "if(ok){return 0;}", "while(!done){tick();}"
        };

        const Difficulty& d1 = factory.getDifficulty(DifficultyName::Facile);
        const Difficulty& d2 = factory.getDifficulty(DifficultyName::Moyen);
        const Difficulty& d3 = factory.getDifficulty(DifficultyName::Difficile);
        const Difficulty& d4 = factory.getDifficulty(DifficultyName::Extreme);

        for (int i = 0; i < 12; ++i)
        {
            int num = i + 1;
            int wc = 8 + (i % 3) * 3;
            double dur = std::max(60.0, 120.0 - i * 5.0);
            int pts = 40 + (i / 3) * 20;
            int quota = 200 + i * 120;

            if (i < 3) levels[i] = Level(num, wc, dur, pts, quota, makeText(facile, wc), d1);
            else if (i < 6) levels[i] = Level(num, wc, dur, pts, quota, makeText(moyen, wc), d2);
            else if (i < 9) levels[i] = Level(num, wc, dur, pts, quota, makeText(difficile, wc), d3);
            else levels[i] = Level(num, wc, dur, pts, quota, makeText(extreme, wc), d4);
        }
    }

    const Level& getLevel(int number) const
    {
        int idx = std::max(0, std::min(11, number - 1));
        return levels[static_cast<std::size_t>(idx)];
    }
};

// ============================================================================
// NOYAU DU JEU : TYPINGTEXT & GAMESESSION
// ============================================================================

class TypingText
{
private:
    std::string target;
    std::string typed;

public:
    void setTarget(const std::string& newTarget)
    {
        target = newTarget;
        typed.clear();
    }

    const std::string& getTarget() const { return target; }
    const std::string& getTyped() const { return typed; }

    char expectedChar() const
    {
        if (typed.size() >= target.size()) return '\0';
        return target[typed.size()];
    }

    bool typeChar(char c)
    {
        if (isComplete()) return false;
        char expected = expectedChar();
        typed.push_back(c);
        return (c == expected);
    }

    void backspace()
    {
        if (!typed.empty()) typed.pop_back();
    }

    void stepBackWords(int count)
    {
        if (typed.empty() || count <= 0) return;
        std::size_t pos = typed.size();
        int spaces = 0;
        while (pos > 0 && spaces < count)
        {
            --pos;
            if (typed[pos] == ' ') ++spaces;
        }
        typed.erase(pos);
    }

    void validateCurrentWord()
    {
        if (isComplete()) return;
        std::size_t pos = typed.size();

        // Avance jusqu'au prochain espace (fin du mot courant)
        while (pos < target.size() && target[pos] != ' ')
        {
            ++pos;
        }
        // Inclut l'espace séparateur pour se placer sur la 1re lettre du mot suivant
        if (pos < target.size() && target[pos] == ' ')
        {
            --pos;
        }

        while (typed.size() < pos && typed.size() < target.size())
        {
            typed.push_back(target[typed.size()]);
        }
    }

    bool isComplete() const
    {
        return !target.empty() && typed.size() >= target.size();
    }
};

class GameSession
{
private:
    double remainingTime = 60.0;
    int score = 0;
    int combo = 0;
    double stressMultiplier = 1.0;
    SessionState state = SessionState::Ready;
    const Level* currentLevel = nullptr;

public:
    void start(const Level& level)
    {
        currentLevel = &level;
        remainingTime = level.maxDuration * level.getDifficulty().getTimeFactor();
        score = 0;
        combo = 0;
        stressMultiplier = 1.0;
        state = SessionState::Running;
    }

    void pause()
    {
        if (state == SessionState::Running) state = SessionState::Paused;
        else if (state == SessionState::Paused) state = SessionState::Running;
    }

    void addTime(double seconds)
    {
        remainingTime = std::max(0.0, remainingTime + seconds);
    }

    void addScore(int points)
    {
        double mult = (currentLevel != nullptr) ? currentLevel->getDifficulty().getScoreMultiplier() : 1.0;
        score = std::max(0, score + static_cast<int>(std::round(points * mult * stressMultiplier)));
    }

    void incrementCombo()
    {
        ++combo;
        stressMultiplier = 1.0 + std::min(2.5, (combo / 5) * 0.25);
    }

    void resetCombo()
    {
        combo = 0;
        stressMultiplier = 1.0;
    }

    void update(double dt)
    {
        if (state != SessionState::Running) return;
        remainingTime -= dt;
        if (remainingTime <= 0.0)
        {
            remainingTime = 0.0;
            state = (currentLevel != nullptr && score >= currentLevel->targetScore)
                ? SessionState::Completed
                : SessionState::Failed;
        }
    }

    double getRemainingTime() const { return remainingTime; }
    int getScore() const { return score; }
    int getCombo() const { return combo; }
    double getStressMultiplier() const { return stressMultiplier; }
    SessionState getState() const { return state; }
    const Level* getCurrentLevel() const { return currentLevel; }
};

// ============================================================================
// PATTERN STRATEGY : GAMEEFFECT, TIMEEFFECT, SCOREEFFECT
// ============================================================================

class GameEffect
{
public:
    virtual ~GameEffect() = default;
    virtual void apply(GameSession& s) = 0;
};

class TimeEffect : public GameEffect
{
private:
    double seconds;
public:
    explicit TimeEffect(double sec) : seconds(sec) {}
    void apply(GameSession& s) override { s.addTime(seconds); }
};

class ScoreEffect : public GameEffect
{
private:
    int points;
public:
    explicit ScoreEffect(int pts) : points(pts) {}
    void apply(GameSession& s) override { s.addScore(points); }
};

// ============================================================================
// PATTERN OBSERVER : GAMEOBSERVER, SCORESYSTEM, GAMECONTROLLER
// ============================================================================

class GameObserver
{
public:
    virtual ~GameObserver() = default;
    virtual void onGameEvent(const GameEvent& e) = 0;
};

class ScoreSystem : public GameObserver
{
private:
    std::vector<int> comboThresholds = {5, 10, 20};
    GameSession* sessionRef = nullptr;
    std::vector<std::unique_ptr<GameEffect>> effects;

public:
    explicit ScoreSystem(GameSession* session) : sessionRef(session)
    {
        effects.push_back(std::make_unique<ScoreEffect>(25));
        effects.push_back(std::make_unique<TimeEffect>(2.0));
    }

    void onGameEvent(const GameEvent& e) override
    {
        if (sessionRef == nullptr) return;

        if (e.type == GameEventType::CorrectInput)
        {
            sessionRef->incrementCombo();
            sessionRef->addScore(10);

            for (int t : comboThresholds)
            {
                if (sessionRef->getCombo() == t)
                {
                    for (auto& eff : effects) eff->apply(*sessionRef);
                }
            }
        }
        else if (e.type == GameEventType::IncorrectInput)
        {
            if (sessionRef->getCurrentLevel() != nullptr &&
                sessionRef->getCurrentLevel()->getDifficulty().mustResetCombo())
            {
                sessionRef->resetCombo();
            }
        }
    }
};

class GameController
{
private:
    TypingText typingText;
    GameSession session;
    std::vector<GameObserver*> observers;
    const Level* activeLevel = nullptr;

public:
    void subscribe(GameObserver* o)
    {
        if (o != nullptr && std::find(observers.begin(), observers.end(), o) == observers.end())
        {
            observers.push_back(o);
        }
    }

    void notify(const GameEvent& e)
    {
        for (GameObserver* obs : observers)
        {
            if (obs != nullptr) obs->onGameEvent(e);
        }
    }

    void startLevel(const Level& level)
    {
        activeLevel = &level;
        typingText.setTarget(level.text);
        session.start(level);
    }

    void typeChar(char c)
    {
        if (session.getState() != SessionState::Running) return;

        if (typingText.typeChar(c))
        {
            notify(GameEvent{GameEventType::CorrectInput, c, session.getCombo()});
        }
        else
        {
            if (activeLevel != nullptr && activeLevel->getDifficulty().getName() == DifficultyName::Moyen)
            {
                typingText.stepBackWords(2);
            }
            notify(GameEvent{GameEventType::IncorrectInput, c, 0});
        }

        if (typingText.isComplete())
        {
            session.addScore((activeLevel != nullptr) ? activeLevel->basePoints * 2 : 100);
            notify(GameEvent{GameEventType::LevelCompleted, '\0', session.getScore()});
            if (activeLevel != nullptr)
            {
                typingText.setTarget(activeLevel->text);
            }
        }
    }

    void deleteChar()
    {
        if (session.getState() == SessionState::Running) typingText.backspace();
    }

    void validateWord()
    {
        if (session.getState() != SessionState::Running) return;
        typingText.validateCurrentWord();
        session.incrementCombo();
        session.addScore((activeLevel != nullptr) ? activeLevel->basePoints : 40);
        notify(GameEvent{GameEventType::CorrectInput, ' ', session.getCombo()});
    }

    void pause() { session.pause(); }

    void restart()
    {
        if (activeLevel != nullptr) startLevel(*activeLevel);
    }

    void update(double dt)
    {
        SessionState prev = session.getState();
        session.update(dt);
        if (prev == SessionState::Running && session.getState() != SessionState::Running)
        {
            notify(GameEvent{GameEventType::TimeUp, '\0', session.getScore()});
        }
    }

    const TypingText& getTypingText() const { return typingText; }
    const GameSession& getSession() const { return session; }
    GameSession& getSessionMutable() { return session; }
};

// ============================================================================
// PATTERN COMMAND : COMMAND & INPUTHANDLER
// ============================================================================

class Command
{
public:
    virtual ~Command() = default;
    virtual void execute(GameController& game) = 0;
};

class TypeCharCommand : public Command
{
private:
    char character;
public:
    explicit TypeCharCommand(char c) : character(c) {}
    void execute(GameController& game) override { game.typeChar(character); }
};

class DeleteCommand : public Command
{
public:
    void execute(GameController& game) override { game.deleteChar(); }
};

class PauseCommand : public Command
{
public:
    void execute(GameController& game) override { game.pause(); }
};

class RestartCommand : public Command
{
public:
    void execute(GameController& game) override { game.restart(); }
};

class InputHandler
{
private:
    std::map<sf::Keyboard::Key, std::string> keyMap;

public:
    InputHandler()
    {
        keyMap[sf::Keyboard::F5] = "RESTART";
        keyMap[sf::Keyboard::BackSpace] = "DELETE";
        keyMap[sf::Keyboard::Tab] = "PAUSE";
    }

    std::unique_ptr<Command> handleKeyPressed(sf::Keyboard::Key key) const
    {
        auto it = keyMap.find(key);
        if (it != keyMap.end())
        {
            if (it->second == "PAUSE") return std::make_unique<PauseCommand>();
            if (it->second == "RESTART") return std::make_unique<RestartCommand>();
            if (it->second == "DELETE") return std::make_unique<DeleteCommand>();
        }
        return nullptr;
    }

    std::unique_ptr<Command> handleTextEntered(sf::Uint32 unicode) const
    {
        if (unicode >= 32 && unicode < 127)
        {
            return std::make_unique<TypeCharCommand>(static_cast<char>(unicode));
        }
        return nullptr;
    }
};

// ============================================================================
// POP-UP & GAMEUI (RENDU VISUEL UNIQUEMENT)
// ============================================================================

struct PopupAlerte
{
    sf::FloatRect rect;
    sf::FloatRect closeBtn;
    std::string titre;
    std::string message;
    bool active = false;
};

class GameUI : public GameObserver
{
private:
    sf::Font& font;
    int tailleTexteMode = 1; // 0 = PETITE, 1 = MOYENNE, 2 = GRANDE

public:
    explicit GameUI(sf::Font& f) : font(f) {}

    void setTailleTexteMode(int mode)
    {
        tailleTexteMode = std::max(0, std::min(2, mode));
    }

    void onGameEvent(const GameEvent&) override {}

    unsigned int getTargetFontSize() const
    {
        if (tailleTexteMode == 0) return 30;
        if (tailleTexteMode == 2) return 48;
        return 38;
    }

    void render(sf::RenderWindow& window, const GameController& controller,
                const std::vector<PopupAlerte>& popups, float elapsedSec)
    {
        const GameSession& session = controller.getSession();
        const TypingText& typing = controller.getTypingText();
        const Level* lvl = session.getCurrentLevel();
        DifficultyName diffName = (lvl != nullptr) ? lvl->getDifficulty().getName() : DifficultyName::Facile;

        // Mode Extreme : spirale
        if (diffName == DifficultyName::Extreme)
        {
            sf::Vector2f center(window.getSize().x * 0.5f, window.getSize().y * 0.5f);
            for (int r = 5; r >= 1; --r)
            {
                sf::CircleShape ring(r * 130.f, 6);
                ring.setOrigin(ring.getRadius(), ring.getRadius());
                ring.setPosition(center);
                ring.setRotation(elapsedSec * (r % 2 == 0 ? 35.f : -35.f));
                ring.setFillColor(sf::Color(45 + r * 12, 15, 75 + r * 15, 70));
                ring.setOutlineThickness(2.f);
                ring.setOutlineColor(sf::Color(255, 60, 180, 110));
                window.draw(ring);
            }
        }

        // Barre HUD
        sf::RectangleShape hudBar(sf::Vector2f(1440.f, 85.f));
        hudBar.setPosition(240.f, 215.f);
        hudBar.setFillColor(sf::Color(25, 20, 45, 215));
        hudBar.setOutlineThickness(2.f);
        hudBar.setOutlineColor(sf::Color(0, 255, 220));
        window.draw(hudBar);

        std::ostringstream hudOss;
        hudOss << "Niveau " << (lvl ? lvl->number : 1)
               << " (" << (lvl ? lvl->getDifficulty().getLabel() : "Facile") << ")"
               << "  |  Temps: " << static_cast<int>(std::ceil(session.getRemainingTime())) << "s"
               << "  |  Score: " << session.getScore() << "/" << (lvl ? lvl->targetScore : 300)
               << "  |  Combo: x" << session.getCombo();

        sf::Text hudText(hudOss.str(), font, 24);
        hudText.setFillColor(sf::Color::White);
        hudText.setPosition(265.f, 242.f);
        window.draw(hudText);

        // Texte cible
        float waveOffset = (diffName == DifficultyName::Extreme) ? std::sin(elapsedSec * 5.0f) * 14.f : 0.f;

        sf::RectangleShape targetBox(sf::Vector2f(1440.f, 170.f));
        targetBox.setPosition(240.f, 330.f + waveOffset);
        targetBox.setFillColor(sf::Color(20, 16, 38, 225));
        targetBox.setOutlineThickness(2.f);
        targetBox.setOutlineColor(sf::Color(255, 225, 60));
        window.draw(targetBox);

        const std::string& target = typing.getTarget();
        const std::string& typed = typing.getTyped();
        unsigned int charSize = getTargetFontSize();

        float cursorX = 270.f;
        float cursorY = 380.f + waveOffset;
        for (std::size_t i = 0; i < target.size(); ++i)
        {
            if (cursorX > 1620.f)
            {
                cursorX = 270.f;
                cursorY += static_cast<float>(charSize) + 10.f;
            }

            sf::Text glyph(std::string(1, target[i]), font, charSize);
            if (i < typed.size())
            {
                glyph.setFillColor(typed[i] == target[i] ? sf::Color(0, 255, 180) : sf::Color(255, 45, 110));
            }
            else if (i == typed.size())
            {
                glyph.setFillColor(sf::Color(255, 240, 80));
            }
            else
            {
                glyph.setFillColor(sf::Color(225, 220, 245));
            }

            glyph.setPosition(cursorX, cursorY);
            window.draw(glyph);
            cursorX += glyph.getLocalBounds().width + 4.f;
        }

        // Zone de saisie
        sf::RectangleShape inputBox(sf::Vector2f(1440.f, 110.f));
        inputBox.setPosition(240.f, 540.f);
        inputBox.setFillColor(sf::Color(32, 24, 58, 225));
        inputBox.setOutlineThickness(2.f);
        inputBox.setOutlineColor(sf::Color(180, 120, 255));
        window.draw(inputBox);

        std::string recentTyped = typed.size() > 45 ? typed.substr(typed.size() - 45) : typed;
        sf::Text typedDisplay("Saisie : " + recentTyped, font, 28);
        typedDisplay.setFillColor(sf::Color(0, 255, 220));
        typedDisplay.setPosition(265.f, 578.f);
        window.draw(typedDisplay);

        // Malus Facile : le cheveu
        if (diffName == DifficultyName::Facile)
        {
            sf::VertexArray hair(sf::LineStrip, 40);
            for (int i = 0; i < 40; ++i)
            {
                float t = static_cast<float>(i) / 39.f;
                hair[i].position = sf::Vector2f(350.f + t * 1150.f, 395.f + std::sin(t * 5.2f) * 32.f);
                hair[i].color = sf::Color(60, 35, 20, 135);
            }
            window.draw(hair);
        }

        // Malus Difficile : pop-ups
        for (const auto& p : popups)
        {
            if (!p.active) continue;
            sf::RectangleShape box(sf::Vector2f(p.rect.width, p.rect.height));
            box.setPosition(p.rect.left, p.rect.top);
            box.setFillColor(sf::Color(40, 44, 62, 245));
            box.setOutlineThickness(2.5f);
            box.setOutlineColor(sf::Color(255, 80, 140));
            window.draw(box);

            sf::RectangleShape closeBox(sf::Vector2f(p.closeBtn.width, p.closeBtn.height));
            closeBox.setPosition(p.closeBtn.left, p.closeBtn.top);
            closeBox.setFillColor(sf::Color(210, 45, 75));
            window.draw(closeBox);

            sf::Text xTxt("X", font, 20);
            xTxt.setFillColor(sf::Color::White);
            xTxt.setPosition(p.closeBtn.left + 8.f, p.closeBtn.top + 2.f);
            window.draw(xTxt);

            sf::Text titleTxt(p.titre, font, 18);
            titleTxt.setFillColor(sf::Color(255, 220, 90));
            titleTxt.setPosition(p.rect.left + 14.f, p.rect.top + 8.f);
            window.draw(titleTxt);

            sf::Text msgTxt(p.message, font, 17);
            msgTxt.setFillColor(sf::Color::White);
            msgTxt.setPosition(p.rect.left + 14.f, p.rect.top + 44.f);
            window.draw(msgTxt);
        }

        // Banniere fin / pause
        if (session.getState() != SessionState::Running)
        {
            sf::RectangleShape banner(sf::Vector2f(900.f, 120.f));
            banner.setPosition(510.f, 690.f);
            banner.setFillColor(sf::Color(15, 15, 25, 240));
            banner.setOutlineThickness(3.f);
            banner.setOutlineColor(session.getState() == SessionState::Completed
                ? sf::Color(0, 255, 160)
                : sf::Color(255, 70, 120));
            window.draw(banner);

            std::string statusMsg = "PAUSE (Tab pour reprendre)";
            if (session.getState() == SessionState::Completed)
                statusMsg = "NIVEAU REUSSI ! (F5 rejouer / Echap menu)";
            else if (session.getState() == SessionState::Failed)
                statusMsg = "TEMPS ECOULE ! (F5 reessayer / Echap menu)";

            sf::Text stTxt(statusMsg, font, 26);
            stTxt.setFillColor(sf::Color::White);
            stTxt.setPosition(555.f, 735.f);
            window.draw(stTxt);
        }
    }
};

// ============================================================================
// MAIN
// ============================================================================

int main()
{
    EtatEcran etatActuel = MENU;

    sf::RenderWindow window(
        sf::VideoMode::getDesktopMode(),
        "Dactylo Speed Simulator",
        sf::Style::Fullscreen
    );
    window.setFramerateLimit(60);

    // Chargement des textures existantes
    sf::Texture menuTexture, levelTexture, paramTexture;
    if (!menuTexture.loadFromFile("bin/Debug/fond.png") ||
        !levelTexture.loadFromFile("bin/Debug/fond_level.png") ||
        !paramTexture.loadFromFile("bin/Debug/fond_param.png"))
    {
        std::cout << "Impossible de charger les images de fond" << std::endl;
        return -1;
    }

    sf::Sprite menuSprite(menuTexture);
    menuSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(menuTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(menuTexture.getSize().y)
    );

    sf::Sprite levelSprite(levelTexture);
    levelSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(levelTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(levelTexture.getSize().y)
    );

    sf::Sprite paramSprite(paramTexture);
    paramSprite.setScale(
        static_cast<float>(window.getSize().x) / static_cast<float>(paramTexture.getSize().x),
        static_cast<float>(window.getSize().y) / static_cast<float>(paramTexture.getSize().y)
    );

    sf::Texture volume20Texture, volume30Texture, volume40Texture,
                volume50Texture, volume60Texture, volume70Texture, volume80Texture;

    const std::array<std::pair<sf::Texture*, const char*>, 7> iconesVolume = {{
        {&volume20Texture, "bin/Debug/volume/volume_20.png"},
        {&volume30Texture, "bin/Debug/volume/volume_30.png"},
        {&volume40Texture, "bin/Debug/volume/volume_40.png"},
        {&volume50Texture, "bin/Debug/volume/volume_50.png"},
        {&volume60Texture, "bin/Debug/volume/volume_60.png"},
        {&volume70Texture, "bin/Debug/volume/volume_70.png"},
        {&volume80Texture, "bin/Debug/volume/volume_80.png"}
    }};

    for (const auto& [tex, path] : iconesVolume)
    {
        if (!tex->loadFromFile(path))
        {
            std::cout << "Impossible de charger " << path << std::endl;
            return -1;
        }
    }

    sf::Sprite volumeSprite(volume50Texture);

    sf::Font font;
    if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        std::cout << "Impossible de charger la police" << std::endl;
        return -1;
    }

    int volume = 50;
    int tailleTexte = 1;
    int niveauSelectionne = 1;
    std::array<bool, 12> niveauxDebloques{};
    niveauxDebloques.fill(true); // Tous testables directement

    sf::Text texteTaille;
    texteTaille.setFont(font);
    texteTaille.setCharacterSize(55);
    texteTaille.setFillColor(sf::Color::Black);

    // Boutons
    sf::FloatRect boutonJouer(783.f, 250.f, 330.f, 95.f);
    sf::FloatRect boutonParametres(783.f, 370.f, 330.f, 95.f);
    sf::FloatRect boutonQuitter(783.f, 490.f, 330.f, 95.f);
    sf::FloatRect boutonSelectionNiveau(783.f, 610.f, 330.f, 70.f);

    sf::FloatRect boutonRetour(228.f, 108.f, 240.f, 90.f);
    sf::FloatRect boutonMenuParam(228.f, 102.f, 240.f, 90.f);
    sf::FloatRect boutonAppliquer(1458.f, 102.f, 240.f, 90.f);

    sf::FloatRect volumeMoins(470.f, 385.f, 170.f, 110.f);
    sf::FloatRect volumePlus(1310.f, 385.f, 170.f, 110.f);
    sf::FloatRect zoneVolume(660.f, 385.f, 620.f, 110.f);
    volumeSprite.setPosition(zoneVolume.left, zoneVolume.top);

    sf::FloatRect texteMoins(470.f, 625.f, 170.f, 110.f);
    sf::FloatRect textePlus(1310.f, 625.f, 170.f, 110.f);
    sf::FloatRect zoneTexte(660.f, 625.f, 620.f, 110.f);

    // Initialisation du moteur
    DifficultyFactory difficultyFactory;
    LevelRepository levelRepository;
    levelRepository.loadLevels(difficultyFactory);

    GameController gameController;
    ScoreSystem scoreSystem(&gameController.getSessionMutable());
    GameUI gameUI(font);
    InputHandler inputHandler;

    gameController.subscribe(&scoreSystem);
    gameController.subscribe(&gameUI);
    gameController.startLevel(levelRepository.getLevel(niveauSelectionne));

    std::vector<PopupAlerte> popups;
    std::mt19937 popupRng(static_cast<unsigned int>(std::time(nullptr) + 7));
    float popupTimer = 0.f;

    auto spawnPopup = [&]() {
        if (popups.size() >= 3) return;
        std::uniform_real_distribution<float> rx(300.f, 1250.f);
        std::uniform_real_distribution<float> ry(310.f, 540.f);

        PopupAlerte p;
        p.rect = sf::FloatRect(rx(popupRng), ry(popupRng), 380.f, 95.f);
        p.closeBtn = sf::FloatRect(p.rect.left + p.rect.width - 36.f, p.rect.top + 6.f, 30.f, 28.f);
        p.titre = "Discord - Appel entrant";
        p.message = "Orlando O. vous appelle...";
        p.active = true;
        popups.push_back(p);
    };

    sf::Clock deltaClock;
    float elapsedTotal = 0.f;

    while (window.isOpen())
    {
        float dt = deltaClock.restart().asSeconds();
        elapsedTotal += dt;

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }

            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Escape)
                {
                    if (etatActuel == MENU) window.close();
                    else etatActuel = MENU;
                }
                else if (etatActuel == LEVEL)
                {
                    if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space)
                    {
                        gameController.validateWord();
                    }
                    else
                    {
                        auto cmd = inputHandler.handleKeyPressed(event.key.code);
                        if (cmd) cmd->execute(gameController);
                    }
                }
            }

            if (event.type == sf::Event::TextEntered && etatActuel == LEVEL)
            {
                if (event.text.unicode != 8 && event.text.unicode != 13 && event.text.unicode != 27 && event.text.unicode != 9)
                {
                    auto cmd = inputHandler.handleTextEntered(event.text.unicode);
                    if (cmd) cmd->execute(gameController);
                }
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f souris = window.mapPixelToCoords(sf::Mouse::getPosition(window));

                if (etatActuel == MENU)
                {
                    if (boutonJouer.contains(souris))
                    {
                        popups.clear();
                        popupTimer = 0.f;
                        gameController.startLevel(levelRepository.getLevel(niveauSelectionne));
                        etatActuel = LEVEL;
                    }
                    else if (boutonParametres.contains(souris))
                    {
                        etatActuel = PARAMETRES;
                    }
                    else if (boutonSelectionNiveau.contains(souris))
                    {
                        etatActuel = SELECTION_NIVEAU;
                    }
                    else if (boutonQuitter.contains(souris))
                    {
                        window.close();
                    }
                }
                else if (etatActuel == SELECTION_NIVEAU)
                {
                    if (boutonRetour.contains(souris))
                    {
                        etatActuel = MENU;
                    }
                    for (int i = 0; i < 12; ++i)
                    {
                        float col = static_cast<float>(i % 4);
                        float row = static_cast<float>(i / 4);
                        sf::FloatRect card(320.f + col * 320.f, 260.f + row * 165.f, 280.f, 125.f);
                        if (card.contains(souris) && niveauxDebloques[static_cast<std::size_t>(i)])
                        {
                            niveauSelectionne = i + 1;
                            popups.clear();
                            popupTimer = 0.f;
                            gameController.startLevel(levelRepository.getLevel(niveauSelectionne));
                            etatActuel = LEVEL;
                            break;
                        }
                    }
                }
                else if (etatActuel == LEVEL)
                {
                    if (boutonRetour.contains(souris))
                    {
                        etatActuel = MENU;
                    }
                    else
                    {
                        for (auto& p : popups)
                        {
                            if (p.active && p.closeBtn.contains(souris))
                            {
                                p.active = false;
                                break;
                            }
                        }
                    }
                }
                else if (etatActuel == PARAMETRES)
                {
                    if (boutonMenuParam.contains(souris))
                    {
                        etatActuel = MENU;
                    }
                    else if (boutonAppliquer.contains(souris))
                    {
                        gameUI.setTailleTexteMode(tailleTexte);
                        std::cout << "PARAMETRES APPLIQUES (Volume: " << volume
                                  << ", Taille: " << tailleTexte << ")" << std::endl;
                    }
                    else if (volumeMoins.contains(souris))
                    {
                        volume = std::max(20, volume - 10);
                    }
                    else if (volumePlus.contains(souris))
                    {
                        volume = std::min(80, volume + 10);
                    }
                    else if (texteMoins.contains(souris))
                    {
                        tailleTexte = std::max(0, tailleTexte - 1);
                    }
                    else if (textePlus.contains(souris))
                    {
                        tailleTexte = std::min(2, tailleTexte + 1);
                    }
                }
            }
        }

        if (etatActuel == LEVEL)
        {
            gameController.update(static_cast<double>(dt));

            const Level* curLvl = gameController.getSession().getCurrentLevel();
            if (curLvl != nullptr &&
                curLvl->getDifficulty().getName() == DifficultyName::Difficile &&
                gameController.getSession().getState() == SessionState::Running)
            {
                popupTimer += dt;
                if (popupTimer >= 4.5f)
                {
                    popupTimer = 0.f;
                    spawnPopup();
                }
            }
        }

        // Texte taille
        if (tailleTexte == 0) texteTaille.setString("PETITE");
        else if (tailleTexte == 1) texteTaille.setString("MOYENNE");
        else texteTaille.setString("GRANDE");

        sf::FloatRect bounds = texteTaille.getLocalBounds();
        texteTaille.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        texteTaille.setPosition(zoneTexte.left + zoneTexte.width / 2.f, zoneTexte.top + zoneTexte.height / 2.f);

        // Icone volume
        if (volume <= 20) volumeSprite.setTexture(volume20Texture, true);
        else if (volume == 30) volumeSprite.setTexture(volume30Texture, true);
        else if (volume == 40) volumeSprite.setTexture(volume40Texture, true);
        else if (volume == 50) volumeSprite.setTexture(volume50Texture, true);
        else if (volume == 60) volumeSprite.setTexture(volume60Texture, true);
        else if (volume == 70) volumeSprite.setTexture(volume70Texture, true);
        else volumeSprite.setTexture(volume80Texture, true);

        const sf::Texture* texActuelle = volumeSprite.getTexture();
        if (texActuelle != nullptr && texActuelle->getSize().x > 0 && texActuelle->getSize().y > 0)
        {
            float texW = static_cast<float>(texActuelle->getSize().x);
            float texH = static_cast<float>(texActuelle->getSize().y);
            float scale = std::min(zoneVolume.width / texW, zoneVolume.height / texH) * 0.75f;
            volumeSprite.setScale(scale, scale);
            volumeSprite.setPosition(
                zoneVolume.left + (zoneVolume.width - texW * scale) / 2.f,
                zoneVolume.top + (zoneVolume.height - texH * scale) / 2.f
            );
        }

        // Rendu
        window.clear();

        if (etatActuel == MENU)
        {
            window.draw(menuSprite);

            sf::RectangleShape btnSel(sf::Vector2f(boutonSelectionNiveau.width, boutonSelectionNiveau.height));
            btnSel.setPosition(boutonSelectionNiveau.left, boutonSelectionNiveau.top);
            btnSel.setFillColor(sf::Color(40, 25, 70, 210));
            btnSel.setOutlineThickness(2.f);
            btnSel.setOutlineColor(sf::Color(0, 255, 220));
            window.draw(btnSel);

            sf::Text txtSel("NIVEAUX (1 - 12)", font, 24);
            txtSel.setFillColor(sf::Color::White);
            txtSel.setPosition(boutonSelectionNiveau.left + 65.f, boutonSelectionNiveau.top + 18.f);
            window.draw(txtSel);
        }
        else if (etatActuel == SELECTION_NIVEAU)
        {
            window.draw(levelSprite);

            for (int i = 0; i < 12; ++i)
            {
                float col = static_cast<float>(i % 4);
                float row = static_cast<float>(i / 4);
                sf::FloatRect card(320.f + col * 320.f, 260.f + row * 165.f, 280.f, 125.f);

                sf::RectangleShape rect(sf::Vector2f(card.width, card.height));
                rect.setPosition(card.left, card.top);
                rect.setFillColor(sf::Color(35, 28, 65, 230));
                rect.setOutlineThickness(2.5f);
                rect.setOutlineColor(sf::Color(0, 255, 220));
                window.draw(rect);

                const Level& lv = levelRepository.getLevel(i + 1);
                sf::Text info("Niveau " + std::to_string(lv.number) + "\n" +
                              lv.getDifficulty().getLabel() + "\nObjectif: " +
                              std::to_string(lv.targetScore), font, 20);
                info.setFillColor(sf::Color::White);
                info.setPosition(card.left + 16.f, card.top + 16.f);
                window.draw(info);
            }
        }
        else if (etatActuel == LEVEL)
        {
            window.draw(levelSprite);
            gameUI.render(window, gameController, popups, elapsedTotal);
        }
        else if (etatActuel == PARAMETRES)
        {
            window.draw(paramSprite);
            window.draw(volumeSprite);
            window.draw(texteTaille);
        }

        window.display();
    }

    return 0;
}
