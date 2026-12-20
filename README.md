# Dactylo Speed Simulator

Jeu de dactylographie en C++ avec SFML 2.5.1 (menu, paramètres, écran de niveau).

## Structure

```
dactiloGame/
├── dactiloGame.cbp      projet Code::Blocks
├── src/                 fichiers .cpp
├── include/             fichiers .h (+ nlohmann/json.hpp, bibliothèque JSON)
├── assets/              images, polices et texts.json (copiés automatiquement au build)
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

## Les niveaux

- `NiveauScreen` : la base commune à tous les niveaux (fond, titre, bouton Retour, texte à taper, stats).
- `TypingTest` : le moteur de saisie (retour à la ligne, lettres vertes/rouges, chrono).
- `Niveau1Screen.h` : le niveau 1, **à copier pour créer les suivants** (mode d'emploi en commentaire dans le fichier).
- `assets/texts.json` : les textes, un par entrée, avec le numéro du niveau :

```json
{ "textes": [ { "niveau": 1, "texte": "Un texte à taper..." } ] }
```

Règles pour les textes : apostrophe `'` et guillemets `"` du clavier, un seul espace entre les mots,
pas de retour à la ligne. Les accents sont acceptés.

## Commandes

- Clic gauche sur les boutons du menu, puis sur le bouton 1 pour jouer au niveau 1.
- Dans un niveau : taper le texte, Retour arrière pour corriger, Entrée pour un nouveau texte une fois fini.
- Échap : revient à l'écran précédent (niveau, puis sélection, puis menu, puis quitte).

## Git

Les dossiers `bin/` et `obj/` ne sont pas versionnés (voir `.gitignore`).
