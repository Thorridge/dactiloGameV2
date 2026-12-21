#include "TextLoader.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

bool chargerTextesDuNiveau(const std::string& chemin, int niveau, std::vector<std::string>& textes)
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
    if (donnees.is_discarded() || !donnees.is_object() || !donnees.contains("textes"))
    {
        std::cout << "Fichier JSON invalide : " << chemin << std::endl;
        return false;
    }

    for (const auto& entree : donnees["textes"])
    {
        bool valide = entree.is_object()
                   && entree.contains("niveau") && entree["niveau"].is_number_integer()
                   && entree.contains("texte")  && entree["texte"].is_string();

        if (valide && entree["niveau"].get<int>() == niveau)
        {
            textes.push_back(entree["texte"].get<std::string>());
        }
    }

    if (textes.empty())
    {
        std::cout << "Aucun texte pour le niveau " << niveau << " dans " << chemin << std::endl;
        return false;
    }

    return true;
}
