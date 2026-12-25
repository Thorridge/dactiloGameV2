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

- Videos (intro at startup, Orlando before the final boss): Space, Enter, Esc or the "Passer" button skip them.
- Mouse: buttons of the menu, the settings and the level selection.
- Typing screen: type the text shown. Green letter = correct, red letter = mistake, Backspace corrects.
- Popups and insects: click anywhere on them to make them disappear.
- Start typing to dismiss the rules and start the clock. Use the result button to return to level selection.
- Esc: back one screen (level -> level selection -> menu -> quit).
- Final boss: after all 15 victories, click on the door of the menu (it never starts by itself). For the presentation, 3 clicks on the pile of books of the menu unlock the 15 levels and the door. Type the whole code without mistakes in 100 seconds, 3 attempts. Enter = next line, Esc = leave (costs an attempt).

## Constraints of each difficulty

- Facile: a hair stays on the screen.
- Moyen: popups and insects that hide the text until they are clicked. A buzzer sounds on each mistake.
- Difficile: both previous sets of distractions. A mistake sends the player back two words and the keyboard is ignored for half a second.

The delays, sizes and messages of the popups are at the top of `src/PopupManager.cpp`.

## Structure

```
src/       C++ sources (main, Game, IntroVideo, ParametresScreen, NiveauScreen, PopupManager, TypingTest, TextLoader)
include/   headers (+ nlohmann/json.hpp and pl_mpeg.h, two third-party single-header libraries)
assets/    images/ (backgrounds, Retour button, volume images, popUps/), fonts/, sounds/, video/ (intro and boss, .mpg + .ogg), textes.json
SFML-2.5.1/  SFML (include, lib, DLLs)
```

- `Game`: window + state machine (menu, settings, level selection, game).
  The game uses a fixed logical screen of 1920 x 1080 (`TAILLE_VUE` in `Outils.h`),
  adapted to any resolution with black bars if the ratio is not 16:9.
- `NiveauScreen`: base class of every level (background, Retour button, time / combo / score
  boxes, text, status bar). `Niveau1Screen.h` is the template to copy for the next levels
  (the steps are written at the top of that file).
- `IntroVideo`: plays the intro and the boss video (picture from the `.mpg` decoded by pl_mpeg, sound from the `.ogg`
  played by `sf::Music`; the picture follows the sound to stay in sync). SFML has no video support.
- `TypingTest`: the typing engine (colors, errors, timer), shared by all levels.
- `PopupManager`: the popups and the insects that hide the text.
- `ResourceFactory`: Flyweight design pattern. Loads each image, font, sound and list of texts once, and shares it
  between the five levels and the boss. The numbers are printed in the console at startup.
- `TextLoader`: reads `assets/textes.json`.

## Texts (assets/textes.json)

```json
{ "facile":    { "extraits": [ { "id": 1, "texte": "My text..." } ] },
  "moyen":     { "extraits": [ { "id": 1, "texte": "Another one..." } ] },
  "difficile": { "extraits": [ { "id": 1, "texte": "A third one..." } ] } }
```

Each difficulty has its own list; a text is picked at random in the list of the chosen difficulty.
A new text only needs a new entry in the right `extraits` list.

## Progression

Each difficulty starts at level 1. Complete levels in order, with 90, 80, 70, 60 and 50 seconds respectively.
Earn 400 points before the timer expires or the passage runs out. The last word counts.
A correct word earns 5 points times the current multiplier. It starts at x1, rises by 0.5
up to x3 and resets to x1 on a typo. Replaying a word after a forced rewind earns no extra points.

Progress and boss attempts last only for the current session. Returning to the menu keeps them.
Restarting the game resets all three tracks and restores all three boss attempts.
Losing the third boss attempt resets all three difficulty tracks.
