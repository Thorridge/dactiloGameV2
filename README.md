# Dactylo Speed Simulator

A typing game made with C++ and SFML 2.5.1 (Windows, MinGW).

## Run it

SFML is already inside the project (`SFML-2.5.1/`): nothing to install.

**Code::Blocks**: open `dactiloGame.cbp`, then Build and run (F9).
The post-build commands copy the SFML DLLs and the `assets/` folder next to the executable.

**CLion**: open the project folder (it uses `CMakeLists.txt`) and run the `dactiloGame` target.
The SFML copy of the project is used automatically; if you want another one, set `SFML_ROOT`
in the CMake profile. `assets/` and the DLLs are copied next to the executable at each build.

## Controls

- Intro video at startup: Space, Enter, Esc or the "Passer" button skip it.
- Mouse: buttons of the menu, the settings and the level selection.
- Typing screen: type the text shown. Green letter = correct, red letter = mistake, Backspace corrects.
- Popups and insects: click anywhere on them to make them disappear.
- Enter: new text (when the text is finished or the time is over).
- Esc: back one screen (level -> level selection -> menu -> quit).
- Final boss: click on the door of the menu. Type the whole code without mistakes in 100 seconds, 3 attempts. Enter = next line, Esc = leave (costs an attempt).

## Constraints of each difficulty (they add up)

- Facile: a hair stays on the screen.
- Moyen: + popups and insects that hide the text until they are clicked, + a buzzer at every mistake.
- Difficile: + a mistake sends the player back two words and the keyboard is ignored for half a second.

The delays, sizes and messages of the popups are at the top of `src/PopupManager.cpp`.

## Structure

```
src/       C++ sources (main, Game, IntroVideo, ParametresScreen, NiveauScreen, PopupManager, TypingTest, TextLoader)
include/   headers (+ nlohmann/json.hpp and pl_mpeg.h, two third-party single-header libraries)
assets/    images/ (backgrounds, Retour button, volume images, popUps/), fonts/, sounds/ (buzzer), video/ (intro.mpg + intro.ogg), textes.json
SFML-2.5.1/  SFML (include, lib, DLLs)
```

- `Game`: window + state machine (menu, settings, level selection, game).
  The game uses a fixed logical screen of 1920 x 1080 (`TAILLE_VUE` in `Outils.h`),
  adapted to any resolution with black bars if the ratio is not 16:9.
- `NiveauScreen`: base class of every level (background, Retour button, time / combo / score
  boxes, text, status bar). `Niveau1Screen.h` is the template to copy for the next levels
  (the steps are written at the top of that file).
- `IntroVideo`: plays the intro (picture from `intro.mpg` decoded by pl_mpeg, sound from `intro.ogg`
  played by `sf::Music`; the picture follows the sound to stay in sync). SFML has no video support.
- `TypingTest`: the typing engine (colors, errors, timer), shared by all levels.
- `PopupManager`: the popups and the insects that hide the text.
- `TextLoader`: reads `assets/textes.json`.

## Texts (assets/textes.json)

```json
{ "facile":    { "extraits": [ { "id": 1, "texte": "My text..." } ] },
  "moyen":     { "extraits": [ { "id": 1, "texte": "Another one..." } ] },
  "difficile": { "extraits": [ { "id": 1, "texte": "A third one..." } ] } }
```

Each difficulty has its own list; a text is picked at random in the list of the chosen difficulty.
A new text only needs a new entry in the right `extraits` list.

## Current state

- Only level 1 is playable (the other boxes of the selection screen do nothing yet).
- The time limit is 240 s (`tempsLimite()` in `NiveauScreen.h`, can be overridden per level).
- "Combo actuel" and "Score actuel" are displayed but always 0: the rules are not written yet
  (`definirCombo()` / `definirScore()` in `NiveauScreen.h` are ready for that).
- The volume of the settings is used by the buzzer. The text size is stored but not used by the levels yet.
