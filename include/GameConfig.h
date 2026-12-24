#ifndef GAMECONFIG_H
#define GAMECONFIG_H

// The screens of the game (the state machine of Game)
enum Etat
{
    INTRO,   // intro video, shown at startup
    MENU,
    PARAMETRES,
    SELECTION_NIVEAU,
    REGLEMENT,
    JEU,
    VIDEO_BOSS,   // Orlando's video, shown before the final fight
    BOSS   //Final fight, opened with the door of the menu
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

// Settings chosen in the settings screen.
// "volume" / "tailleTexte" are the values being edited; the "...Applique" ones
// are the values validated with the "Appliquer" button (the ones the game should use).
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

    static unsigned int taillePolice(int choix)
    {
        if (choix == PETITE) return 27;
        if (choix == GRANDE) return 41;
        return 34;
    }

    float facteurTexte() const
    {
        return static_cast<float>(taillePolice(tailleAppliquee)) / taillePolice(GRANDE);
    }

    void annulerModifications()
    {
        volume = volumeApplique;
        tailleTexte = tailleAppliquee;
    }

    void appliquer()
    {
        volumeApplique = volume;
        tailleAppliquee = tailleTexte;
    }
};

#endif
