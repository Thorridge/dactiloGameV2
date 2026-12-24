#ifndef TEXTLOADER_H
#define TEXTLOADER_H

#include <string>
#include <vector>

// Load typing passages for the requested difficulty using the original JSON keys.
// Returns false (and prints the reason in the console) if the file is missing,
// malformed, or contains no text for this difficulty.
bool loadTexts(const std::string& path, const std::string& difficulty, std::vector<std::string>& texts);

#endif