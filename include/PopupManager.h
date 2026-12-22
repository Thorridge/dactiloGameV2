#ifndef POPUPMANAGER_H
#define POPUPMANAGER_H

#include <SFML/Graphics.hpp>
#include <vector>

// =============================================================================
// PopupManager = the distractions that hide the text: fake notifications and insects.
//
//   - they appear one after the other while the player is typing
//   - they stay on the screen until the player CLICKS on them
//   - they are all removed when the game ends or restarts
//
// The sizes, the delays and the messages are at the top of PopupManager.cpp.
// All the positions are in logical coordinates (see TAILLE_VUE in Outils.h).
// =============================================================================
class PopupManager
{
public:
    PopupManager(const sf::Font& font, const sf::Font& fontGras);

    // Loads the images of assets/images/popUps/. A missing image is reported in the
    // console, but the game stays playable.
    void chargerRessources();

    // To be called at the start of every game. "actif" = false: nothing ever appears.
    // "facteurDelai" > 1 makes the distractions rarer.
    void demarrer(bool actif, float facteurDelai);

    // To be called every frame. "temps" = seconds since the first typed letter.
    void update(float temps);

    // Removes everything at once (end of the game).
    void vider();

    // Returns true if the click closed something.
    bool traiterClic(const sf::Vector2f& souris);

    void draw(sf::RenderWindow& window) const;

private:
    enum { NB_ICONES = 4, NB_INSECTES = 2 };

    enum EtatInsecte { ABSENT, ARRIVE, POSE, FUITE };

    struct Popup
    {
        int message;             // index in the list of messages
        sf::FloatRect zone;      // clickable rectangle = the whole window
    };

    void ajouterPopup();
    void ajouterInsecte();
    void deplacerInsecte(float dt);
    void dessinerPopup(sf::RenderWindow& window, const Popup& popup) const;
    bool messageAffiche(int message) const;

    const sf::Font& m_font;
    const sf::Font& m_fontGras;

    sf::Texture m_icones[NB_ICONES];
    sf::Texture m_insectes[NB_INSECTES];
    std::vector<int> m_insectesCharges;   // indexes of the insects whose image was found

    bool m_actif;
    float m_facteurDelai;
    float m_prochainPopup;     // time (see update) of the next popup
    float m_prochainInsecte;   // same thing for the next insect

    std::vector<Popup> m_popups;   // the last one is drawn on top

    EtatInsecte m_etatInsecte;     // only one insect at a time
    sf::Sprite m_insecte;
    sf::Vector2f m_cibleInsecte;   // where it lands
    float m_ageInsecte;            // seconds since it appeared (used to animate it)
    sf::Clock m_horloge;           // time between two frames
};

#endif
