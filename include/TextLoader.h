#ifndef TEXTLOADER_H
#define TEXTLOADER_H

#include <string>
#include <vector>

// Reads the texts JSON file (assets/texts.json) and keeps only the texts
// of the requested level.
//
// Expected file format:
//   { "textes": [ { "niveau": 1, "texte": "Un premier texte..." },
//                 { "niveau": 2, "texte": "Un texte du niveau 2..." } ] }
//
// Returns false (and prints the reason in the console) if the file is missing,
// malformed, or contains no text for this level.
bool chargerTextesDuNiveau(const std::string& chemin, int niveau, std::vector<std::string>& textes);

#endif
