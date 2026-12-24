#include "TextLoader.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>

bool loadTexts(const std::string& path, const std::string& difficulty, std::vector<std::string>& texts)
{
    texts.clear();

    std::ifstream file(path);
    if (!file)
    {
        std::cout << "Could not open " << path << std::endl;
        return false;
    }

    // allow_exceptions = false: if the JSON is broken we get a "discarded" value
    // instead of a crash.
    nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
    if (data.is_discarded() || !data.is_object()
        || !data.contains(difficulty) || !data[difficulty].is_object()
        || !data[difficulty].contains("extraits"))
    {
        std::cout << "Invalid JSON file: " << path << std::endl;
        return false;
    }

    for (const auto& excerpt : data[difficulty]["extraits"])
    {
        if (!excerpt.is_object() || !excerpt.contains("texte") || !excerpt["texte"].is_string())
        {
            continue;
        }

        std::string text = excerpt["texte"].get<std::string>();
        // The player cannot type a line break: replace it with a space
        std::replace(text.begin(), text.end(), '\n', ' ');

        if (!text.empty())
        {
            texts.push_back(text);
        }
    }

    if (texts.empty())
    {
        std::cout << "No text for difficulty " << difficulty << " in " << path << std::endl;
        return false;
    }

    return true;
}