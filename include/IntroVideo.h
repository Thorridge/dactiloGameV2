#ifndef INTROVIDEO_H
#define INTROVIDEO_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

// Declared in pl_mpeg.h, which is only included in IntroVideo.cpp.
struct plm_t;

// Plays a full-screen video (the intro, or Orlando's video before the boss): the picture comes from an .mpg file (decoded by pl_mpeg)
// and the sound from an .ogg file (played by sf::Music). The picture follows the
// time of the music so that the voice and the video stay synchronized.
class IntroVideo
{
public:
    IntroVideo();
    ~IntroVideo();

    bool charger(const char* cheminVideo, const char* cheminSon, const sf::Vector2f& tailleVue,
                 const sf::Font& police);
    void demarrer(float volume);
    void update();
    void arreter();
    bool estFinie() const;
    void draw(sf::RenderWindow& window) const;

    // "Passer" (skip) button (coordinates of the 1920x1080 view).
    void survoler(const sf::Vector2f& souris);
    bool clicSurPasser(const sf::Vector2f& souris) const;

private:
    // Not copyable (it owns the decoder): declared but never defined
    IntroVideo(const IntroVideo&);
    IntroVideo& operator=(const IntroVideo&);

    float opaciteBouton() const;
    void dessinerBouton(sf::RenderWindow& window) const;

    const sf::Font* m_police;
    sf::FloatRect m_boutonPasser;
    bool m_survol;

    plm_t* m_plm;
    sf::Music m_son;
    sf::Texture m_texture;
    sf::Sprite m_sprite;
    std::vector<sf::Uint8> m_pixels;
    double m_tempsImageSuivante;
    bool m_finie;
};

#endif
