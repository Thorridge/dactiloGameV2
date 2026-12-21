#include "TextLoader.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>

bool chargerTextes(const std::string& chemin, const std::string& difficulte, std::vector<std::string>& textes)
{
    textes.clear();

    std::ifstream fichier(chemin);
    if (!fichier)
    {
        std::cout << "Impossible d'ouvrir " << chemin << std::endl;
        return false;
    }

    // allow_exceptions = false: if the JSON is broken we get a "discarded" value
    // instead of a crash.
    nlohmann::json donnees = nlohmann::json::parse(fichier, nullptr, false);
    if (donnees.is_discarded() || !donnees.is_object()
        || !donnees.contains(difficulte) || !donnees[difficulte].is_object()
        || !donnees[difficulte].contains("extraits"))
    {
        std::cout << "Fichier JSON invalide : " << chemin << std::endl;
        return false;
    }

    for (const auto& extrait : donnees[difficulte]["extraits"])
    {
        if (!extrait.is_object() || !extrait.contains("texte") || !extrait["texte"].is_string())
        {
            continue;
        }

        std::string texte = extrait["texte"].get<std::string>();
        // The player cannot type a line break: replace it with a space
        std::replace(texte.begin(), texte.end(), '\n', ' ');

        if (!texte.empty())
        {
            textes.push_back(texte);
        }
    }

    if (textes.empty())
    {
        std::cout << "Aucun texte pour la difficulte " << difficulte << " dans " << chemin << std::endl;
        return false;
    }

    return true;
}