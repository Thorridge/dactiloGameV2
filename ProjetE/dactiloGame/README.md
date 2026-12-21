# Dactylo Speed Simulator

Le dossier `dactiloGame` contient un seul jeu et deux fichiers de projet. Modifie toujours les fichiers de ce dossier. Les deux éditeurs liront les mêmes sources après enregistrement.

## Ouvrir le jeu dans CLion sous Windows

1. Décompresse l’archive dans un dossier accessible en écriture. Dans CLion, utilise **File → Open** et ouvre le dossier `dactiloGame` contenant `CMakeLists.txt`.
2. Dans **File → Settings → Build, Execution, Deployment → Toolchains**, ajoute une configuration **MinGW**. Nomme-la **MinGW CodeBlocks**. Dans **Toolset**, sélectionne `C:\Program Files\CodeBlocks\MinGW`. Le compilateur C++ doit être le fichier `bin\g++.exe` de ce dossier. Garde CMake et Ninja fournis avec CLion.
3. Dans **Build, Execution, Deployment → CMake**, sélectionne cette configuration dans **Toolchain** pour le profil **Debug**. Fais de même pour **Release** si tu utilises ce profil. Applique et recharge le projet CMake.
4. Choisis la cible **ProjetE** et clique sur **Run**. Si CLion a déjà configuré un autre compilateur, lance **Tools → CMake → Reset Cache and Reload Project** après avoir changé la configuration.

## Vérifier le rendu dans Code::Blocks

1. Enregistre ton travail dans CLion. Ouvre `ProjetE.cbp` dans le même dossier avec Code::Blocks.
2. Choisis **Debug**, puis **Build → Rebuild** et **Build and run**. Essaie aussi **Release** avant de rendre le projet.
3. Teste **Jouer**, les flèches, une case de niveau et **Échap**. Dans les paramètres, vérifie le changement du volume et de la taille du texte.

## Continuer le développement

- Les changements dans les fichiers existants sont communs aux deux logiciels. Reconstruis le programme dans chaque logiciel pour tester sa propre compilation.
- Pour chaque nouveau fichier `.cpp`, ajoute son chemin dans `add_executable(...)` de `CMakeLists.txt` et dans **Project → Add files…** de Code::Blocks pour les cibles Debug et Release. Ajoute aussi les nouveaux en-têtes pour les voir dans les deux éditeurs.
- Place les images et les polices dans `ressources` à la racine du projet. Les copies dans les dossiers de compilation sont temporaires. Relance la compilation après avoir changé une image.
- Pour le transfert, garde le dossier entier avec `main.cpp`, `include`, `src`, `ressources`, `ProjetE.cbp` et `CMakeLists.txt`. Tu peux exclure les dossiers générés `bin`, `obj`, `.idea` et `cmake-build-*`.

## Si le deuxième PC est configuré différemment

Le projet utilise le C++14 et SFML 2.5.1 pour MinGW 64 bits. Le compilateur doit correspondre à la version et à l’architecture utilisées pour construire SFML. Les outils de compilation et SFML sont à installer séparément sur le deuxième PC.

- Le chemin SFML prévu est `C:\Program Files\CodeBlocks\SFML-2.5.1`. Si SFML est ailleurs, dans CLion, renseigne par exemple `-DSFML_ROOT=C:/Libs/SFML-2.5.1` dans **CMake options**. Adapte aussi les chemins des dossiers include et lib et des commandes après compilation dans `ProjetE.cbp`.
- Si une image ne se charge pas, règle **Working directory** sur le dossier contenant `ProjetE.cbp` et `ressources`. Dans Code::Blocks, utilise **Project → Properties → Build targets → Execution working dir**. Dans CLion, utilise **Run → Edit Configurations**.
- Si une DLL SFML manque, vérifie le dossier `bin` de SFML et refais une compilation complète. Les deux projets prévoient la copie de trois DLL SFML à côté du programme. En cas d’erreur sur une DLL MinGW, vérifie que le dossier `bin` du compilateur utilisé est accessible au lancement.

[Configuration de CLion sous Windows](https://www.jetbrains.com/help/clion/quick-tutorial-on-configuring-clion-on-windows.html) · [Profils CMake](https://www.jetbrains.com/help/clion/cmake-profile.html) · [Compatibilité des compilateurs SFML](https://www.sfml-dev.org/download/sfml/2.5.1/)
