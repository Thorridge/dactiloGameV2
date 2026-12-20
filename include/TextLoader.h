#ifndef TEXTLOADER_H
#define TEXTLOADER_H

#include <string>
#include <vector>

// Lit le fichier JSON des textes (assets/texts.json) et récupère
// uniquement les textes du niveau demandé.
//
// Format attendu du fichier :
//   { "textes": [ { "niveau": 1, "texte": "Un premier texte..." },
//                 { "niveau": 2, "texte": "Un texte du niveau 2..." } ] }
//
// Retourne false (et affiche la raison dans la console) si le fichier est
// absent, mal formé, ou ne contient aucun texte pour ce niveau.
bool chargerTextesDuNiveau(const std::string& chemin, int niveau, std::vector<std::string>& textes);

#endif
