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

    bool load(const char* videoPath, const char* audioPath, const sf::Vector2f& viewSize,
                 const sf::Font& font);
    void start(float volume);
    void update();
    void stop();
    bool isFinished() const;
    void draw(sf::RenderWindow& window) const;

    // "Skip" (skip) button (coordinates of the 1920x1080 view).
    void updateHover(const sf::Vector2f& mousePosition);
    bool isSkipClicked(const sf::Vector2f& mousePosition) const;

private:
    // Not copyable (it owns the decoder): declared but never defined
    IntroVideo(const IntroVideo&);
    IntroVideo& operator=(const IntroVideo&);

    float buttonOpacity() const;
    void drawButton(sf::RenderWindow& window) const;

    const sf::Font* m_font;
    sf::FloatRect m_skipButton;
    bool m_hovered;

    plm_t* m_plm;
    sf::Music m_audio;
    sf::Texture m_texture;
    sf::Sprite m_sprite;
    std::vector<sf::Uint8> m_pixels;
    double m_nextFrameTime;
    bool m_finished;
};

#endif
