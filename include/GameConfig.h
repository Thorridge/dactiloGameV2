#ifndef GAMECONFIG_H
#define GAMECONFIG_H

enum Etat
{
    INTRO,
    MENU,
    PARAMETRES,
    SELECTION_NIVEAU,
    JEU
};

enum Difficulte
{
    FACILE,
    MOYEN,
    DIFFICILE,
    NB_DIFFICULTES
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
