#ifndef NIVEAUSCREEN_H
#define NIVEAUSCREEN_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "GameConfig.h"
#include "PopupManager.h"
#include "TypingTest.h"

// =============================================================================
// NiveauScreen = the BASE of every level.
//
// A level is a screen with:
//   - the decor assets/images/fond_level.png, which contains three boxes at the top
//     ("Temps restant", "Combo actuel", "Score actuel"), a big frame for the text
//     to type, and a lower frame used as a status bar
//   - a "Retour" button (assets/images/bouton_retour.png) to go back to level selection
//   - a text to type, picked at random in assets/textes.json among the texts of THIS level
//   - a countdown in the "Temps restant" box (the level ends when it reaches 0)
//   - Niveau 1 Moyen: a timed score challenge with a start and result panel
//   - in the lower frame: the errors and a progress bar, then the result at the end
//   - the constraints of the difficulty, which add up (see demarrer()):
//       FACILE    : a hair on the screen, all the time
//       MOYEN     : + popups and insects (PopupManager) + a buzzer at every mistake
//       DIFFICILE : + a mistake sends the player two words back
//
// All of this is already done here. To create a new level we rewrite nothing: we copy
// Niveau1Screen.h (see that file) and add texts in the JSON. The particularities of a
// level go into the "extension points" (virtual methods) of the protected section.
//
// Coordinates: the screen is the logical 1920 x 1080 view (see Outils.h). The positions
// of the boxes were measured on the 1672 x 941 background image and converted with
// rectSurEcran().
// =============================================================================
class NiveauScreen
{
public:
    // numero = level number (1, 2, 3...). It is used to pick the texts in the JSON.
    // windowSize = size of the logical screen (TAILLE_VUE converted to integers).
    NiveauScreen(int numero, const sf::Font& font, const sf::Vector2u& windowSize);
    virtual ~NiveauScreen() {}

    // Loads the background, the Retour button, the bold font and the texts.
    // To be called once, at startup.
    bool chargerRessources();

    // To be called every time the player ENTERS the level: picks a new text.
    void demarrer(Difficulte difficulte);

    // Volume of the buzzer, from 0 to 100 (the one chosen in the settings).
    void definirVolume(float volume) { m_buzzer.setVolume(volume); }

    // To be called every frame: watches the countdown and moves the popups.
    void update();

    // Returns true if the player clicked on "Retour".
    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    void draw(sf::RenderWindow& window) const;

protected:
    // ---- Extension points: override them in a special level ----

    // Time limit of the level, in seconds. Shown in the "Temps restant" box.
    virtual float tempsLimite() const { return defiMoyen() ? 90.f : 240.f; }

    // Called at the start of every game (after the text has been chosen).
    virtual void onDemarrage() {}

    // Called only once, at the moment the player finishes the text.
    virtual void onTermine() {}

    // To draw an extra element (decor, lives...). Drawn last.
    virtual void dessinerSpecifique(sf::RenderWindow& window) const { (void)window; }

    // Read access for special levels
    int numero() const { return m_numero; }
    const TypingTest& typing() const { return m_typing; }
    unsigned int taille(float tailleSurImage) const;       // font size adapted to the screen
    sf::Vector2f positionSurEcran(float x, float y) const; // position measured on the image -> screen

private:
    enum class Phase { Attente, EnCours, Reussi, TexteEpuise, TempsEcoule };
    bool defiMoyen() const { return m_numero == 1 && m_difficulte == MOYEN; }
    bool resultatVisible() const { return m_phase != Phase::Attente && m_phase != Phase::EnCours; }
    void terminerDefi(Phase resultat);
    void dessinerPanneau(sf::RenderWindow& window) const;
    sf::FloatRect boutonChoix() const;

    void dessinerChamps(sf::RenderWindow& window) const;      // time / combo / score boxes
    void dessinerTexteDansChamp(sf::RenderWindow& window, const std::string& valeur,
                                const sf::FloatRect& champ) const;
    void dessinerBarreEtat(sf::RenderWindow& window) const;   // lower frame
    void dessinerMessageCentre(sf::RenderWindow& window, const sf::String& message,
                               const sf::Font& font, float tailleImage, const sf::Color& couleur,
                               float yImage) const;
    float tempsRestant() const;

    int m_numero;
    const sf::Font& m_font;
    sf::Vector2u m_windowSize;

    sf::Font m_fontGras;
    sf::Texture m_fondTexture;
    sf::Sprite m_fondSprite;
    sf::Texture m_retourTexture;
    sf::Sprite m_retourSprite;

    sf::Texture m_cheveuTexture;
    sf::Sprite m_cheveuSprite;
    sf::SoundBuffer m_buzzerSon;   // must be declared before the sf::Sound that uses it
    sf::Sound m_buzzer;

    sf::FloatRect m_boutonRetour;
    sf::FloatRect m_zoneTexte;
    sf::FloatRect m_champTemps;
    sf::FloatRect m_champCombo;
    sf::FloatRect m_champScore;

    std::vector<std::string> m_textes[NB_DIFFICULTES];   // one list of texts per difficulty
    int m_dernierTexte;
    Difficulte m_difficulte;

    Phase m_phase = Phase::Attente;
    float m_score = 0.f;
    float m_combo = 1.f;

    TypingTest m_typing;
    PopupManager m_popups;
};

#endif
