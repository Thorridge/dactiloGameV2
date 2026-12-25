#include "ResourceFactory.h"
#include "TextLoader.h"
#include <iostream>

ResourceFactory::ResourceFactory()
    : m_requestCount(0)
{
}

const sf::Texture* ResourceFactory::getTexture(const std::string& path, bool smooth)
{
    ++m_requestCount;

    // Already loaded: share the existing object
    const auto key = std::make_pair(path, smooth);
    const auto found = m_textures.find(key);
    if (found != m_textures.end())
    {
        return found->second.get();
    }

    // First request: load it, then store it for the next ones
    std::unique_ptr<sf::Texture> texture(new sf::Texture());
    if (!texture->loadFromFile(path))
    {
        std::cout << "Could not load " << path << std::endl;
        return nullptr;
    }
    if (smooth)
    {
        texture->setSmooth(true);
        texture->generateMipmap();
    }

    const sf::Texture* shared = texture.get();
    m_textures[key] = std::move(texture);   // the map becomes the owner
    return shared;
}

const sf::Font* ResourceFactory::getFont(const std::string& path)
{
    ++m_requestCount;

    const auto found = m_fonts.find(path);
    if (found != m_fonts.end())
    {
        return found->second.get();
    }

    std::unique_ptr<sf::Font> font(new sf::Font());
    if (!font->loadFromFile(path))
    {
        std::cout << "Could not load " << path << std::endl;
        return nullptr;
    }

    const sf::Font* shared = font.get();
    m_fonts[path] = std::move(font);
    return shared;
}

const sf::SoundBuffer* ResourceFactory::getSoundBuffer(const std::string& path)
{
    ++m_requestCount;

    const auto found = m_soundBuffers.find(path);
    if (found != m_soundBuffers.end())
    {
        return found->second.get();
    }

    std::unique_ptr<sf::SoundBuffer> buffer(new sf::SoundBuffer());
    if (!buffer->loadFromFile(path))
    {
        std::cout << "Could not load " << path << std::endl;
        return nullptr;
    }

    const sf::SoundBuffer* shared = buffer.get();
    m_soundBuffers[path] = std::move(buffer);
    return shared;
}

const std::vector<std::string>* ResourceFactory::getTexts(const std::string& path, const std::string& difficultyKey)
{
    ++m_requestCount;

    const auto key = std::make_pair(path, difficultyKey);
    const auto found = m_texts.find(key);
    if (found != m_texts.end())
    {
        return found->second.get();
    }

    std::unique_ptr<std::vector<std::string>> texts(new std::vector<std::string>());
    if (!loadTexts(path, difficultyKey, *texts))
    {
        return nullptr;   // loadTexts has already printed the reason
    }

    const std::vector<std::string>* shared = texts.get();
    m_texts[key] = std::move(texts);
    return shared;
}

void ResourceFactory::printStatistics() const
{
    const std::size_t loaded = m_textures.size() + m_fonts.size() + m_soundBuffers.size() + m_texts.size();
    std::cout << "Flyweight: " << loaded << " resources loaded for "
              << m_requestCount << " requests" << std::endl;
}
