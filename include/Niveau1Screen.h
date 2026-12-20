#ifndef NIVEAU1SCREEN_H
#define NIVEAU1SCREEN_H

#include "NiveauScreen.h"

// =============================================================================
// Niveau 1  -  MODÈLE À COPIER POUR LES AUTRES NIVEAUX
//
// Pour créer le niveau 2 :
//   1. Copier ce fichier en Niveau2Screen.h, puis remplacer partout "Niveau1" par "Niveau2"
//      et le numéro 1 par 2 dans le constructeur.
//   2. Ajouter dans assets/texts.json des textes avec  "niveau": 2
//   3. Dans Game.h  : #include "Niveau2Screen.h"  et  Niveau2Screen m_niveau2;
//      Dans Game.cpp : l'initialiser comme m_niveau1, appeler m_niveau2.chargerRessources()
//      dans init(), et ajouter  case 2: ...  dans Game::ouvrirNiveau().
//   4. Dans dactiloGame.cbp : ajouter la ligne <Unit filename="include/Niveau2Screen.h" />
//      (ou clic droit sur le projet > Add files).
//
// Le niveau 1 n'a aucune particularité : tout le comportement vient de NiveauScreen.
// Un niveau spécial redéfinit seulement ce dont il a besoin, par exemple :
//
//   std::string titre() const override { return "Niveau 3 : la vitesse"; }
//   void onDemarrage() override { /* remettre un compte à rebours à zéro... */ }
//   void onTermine() override   { /* débloquer le niveau suivant, jouer un son... */ }
//   void dessinerSpecifique(sf::RenderWindow& window) const override { /* dessiner en plus */ }
// =============================================================================
class Niveau1Screen : public NiveauScreen
{
public:
    Niveau1Screen(const sf::Font& font, const sf::Vector2u& windowSize)
        : NiveauScreen(1, font, windowSize)   // 1 = numéro du niveau (sert à choisir les textes)
    {
    }
};

#endif
