#ifndef TEXTLOADER_H
#define TEXTLOADER_H

#include <string>
#include <vector>

// Reads assets/textes.json and keeps only the texts of the requested difficulty.
// "difficulte" is the key used in the file: "facile", "moyen" or "difficile".
//
// Expected file format:
//   { "facile": { "extraits": [ { "id": 1, "texte": "..." }, ... ] },
//     "moyen": { ... }, "difficile": { ... } }
//
// Returns false (and prints the reason in the console) if the file is missing,
// malformed, or contains no text for this difficulty.
bool chargerTextes(const std::string& chemin, const std::string& difficulte, std::vector<std::string>& textes);

#endif