#ifndef GAMECONFIG_H
#define GAMECONFIG_H

// Les écrans du jeu (Game affiche celui qui correspond à l'état actuel)
enum Etat
{
    MENU,        // menu principal
    PARAMETRES,  // écran des paramètres
    LEVEL,       // sélection du niveau (les boutons 1 à 5)
    NIVEAU       // un niveau en cours de jeu (texte à taper)
};

enum TailleTexte
{
    PETITE = 0,
    MOYENNE = 1,
    GRANDE = 2
};

struct GameConfig
{
    int volume;
    int tailleTexte;
    int volumeApplique;
    int tailleAppliquee;

    GameConfig()
        : volume(50)
        , tailleTexte(MOYENNE)
        , volumeApplique(50)
        , tailleAppliquee(MOYENNE)
    {
    }

    void appliquer()
    {
        volumeApplique = volume;
        tailleAppliquee = tailleTexte;
    }
};

#endif
