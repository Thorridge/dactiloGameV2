# Dactylo Speed Simulator

Jeu de dactylographie en C++ avec SFML 2.5.1 (menu, paramètres, écran de niveau).

## Structure

```
dactiloGame/
├── dactiloGame.cbp      projet Code::Blocks
├── src/                 fichiers .cpp (main, Game, ParametresScreen)
├── include/             fichiers .h
├── assets/              images et police (copiés automatiquement au build)
└── SFML-2.5.1/          SFML (include, lib, bin) à placer ici
```

## Lancer le projet

1. Placer le dossier `SFML-2.5.1` à la racine du projet (à côté de `dactiloGame.cbp`).
   Il doit contenir `include/`, `lib/` et `bin/`.
   La version de SFML doit correspondre au compilateur (32 ou 64 bits, même version de GCC).
2. Ouvrir `dactiloGame.cbp` dans Code::Blocks.
3. Faire *Build → Rebuild*, puis *Build and run* (F9).

Après chaque compilation, Code::Blocks copie tout seul les DLL de SFML et le dossier
`assets/` à côté de l'exécutable. Rien à copier à la main.

## Commandes

- Clic gauche sur les boutons du menu.
- Échap : retour au menu, ou quitter depuis le menu.

## Git

Les dossiers `bin/` et `obj/` ne sont pas versionnés (voir `.gitignore`).
