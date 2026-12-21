#ifndef INTROVIDEO_H
#define INTROVIDEO_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

// Declare dans pl_mpeg.h, qui n'est inclus que dans IntroVideo.cpp.
struct plm_t;

// Lit la video d'introduction : l'image vient d'un fichier .mpg (decode par
// pl_mpeg) et le son d'un fichier .ogg (lu par sf::Music). L'image suit le
// temps de la musique pour que la voix et la video restent synchronisees.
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

    // Bouton "Passer" (coordonnees de la vue 1920x1080).
    void survoler(const sf::Vector2f& souris);
    bool clicSurPasser(const sf::Vector2f& souris) const;

private:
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
