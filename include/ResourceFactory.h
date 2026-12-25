#ifndef RESOURCEFACTORY_H
#define RESOURCEFACTORY_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// =============================================================================
// ResourceFactory = the factory of the FLYWEIGHT design pattern.
//
// Problem: the five levels use the same background, Back button, hair, popup images,
// bold font, buzzer and texts. If each level loaded its own copy, the same data would be
// five times in memory.
//
// Solution: split the data in two parts.
//   - INTRINSIC state = what is identical everywhere: the pixels, the font, the sound, the
//     texts. It is loaded once, stored here and shared. These objects are the flyweights.
//   - EXTRINSIC state = what is different for each user: position, scale, volume... It stays
//     in the sf::Sprite, sf::Text and sf::Sound of each screen, which only point to a flyweight.
//
// How it works: the screens never load a file themselves, they ask this factory.
//   - first request for a file: the resource is loaded and stored in a map
//   - next requests: the same object is returned, nothing is loaded again
//
// Ownership: the factory OWNS the resources (std::unique_ptr). It returns pointers that the
// screens must never delete. They are const, because a shared object must not be modified:
// a change made by one level would appear in all the others.
// =============================================================================
class ResourceFactory
{
public:
    ResourceFactory();

    // All these methods return nullptr (and print the reason in the console) if the file
    // cannot be loaded.

    // smooth = true for an image that is drawn much bigger or smaller than its real size.
    const sf::Texture* getTexture(const std::string& path, bool smooth = false);
    const sf::Font* getFont(const std::string& path);
    const sf::SoundBuffer* getSoundBuffer(const std::string& path);

    // difficultyKey = "facile", "moyen" or "difficile" (see TextLoader.h)
    const std::vector<std::string>* getTexts(const std::string& path, const std::string& difficultyKey);

    // Prints how many resources were really loaded, compared with the number of requests.
    void printStatistics() const;

private:
    // Not copyable: a copy would load everything a second time
    ResourceFactory(const ResourceFactory&) = delete;
    ResourceFactory& operator=(const ResourceFactory&) = delete;

    // The key identifies the intrinsic state: same key = same shared object.
    // std::map never moves its elements, so the returned pointers stay valid.
    std::map<std::pair<std::string, bool>, std::unique_ptr<sf::Texture>> m_textures;
    std::map<std::string, std::unique_ptr<sf::Font>> m_fonts;
    std::map<std::string, std::unique_ptr<sf::SoundBuffer>> m_soundBuffers;
    std::map<std::pair<std::string, std::string>, std::unique_ptr<std::vector<std::string>>> m_texts;

    int m_requestCount;
};

#endif
