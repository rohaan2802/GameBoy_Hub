<div align="center">

# GameBoy hub — Snake, Hangman and Wordle in C++

**Three classic games behind one menu, in a single window that opens maximized, resizes or goes full screen. A tested core, persistent records, a thin SFML 3 front end and a headless capture pipeline that produces the screenshots below.**

[![Language](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://github.com/rohaan2802/GameBoy_Hub)
[![SFML](https://img.shields.io/badge/SFML-3.0.2-8CC445?style=for-the-badge)](https://github.com/rohaan2802/GameBoy_Hub)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://github.com/rohaan2802/GameBoy_Hub)
[![Tests](https://img.shields.io/badge/Core%20tests-172%20passing-2f7d32?style=for-the-badge)](#tests-and-results)
[![Figures](https://img.shields.io/badge/Figures-24%20from%20real%20output-1f3a5f?style=for-the-badge)](#figures)

[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20macOS%20%7C%20Linux-3b6ea5?style=for-the-badge&logo=linux&logoColor=white)](#build-and-run)
[![GUI](https://img.shields.io/badge/GUI-SFML%20window%20%26%20menus-6b4fa0?style=for-the-badge&logo=windowsterminal&logoColor=white)](#what-the-project-does)
[![Assets](https://img.shields.io/badge/Runtime%20assets-none%20needed-2f6d6a?style=for-the-badge)](#what-is-inside)
[![Docs](https://img.shields.io/badge/Docs-GitHub%20Pages-1f6feb?style=for-the-badge&logo=githubpages&logoColor=white)](https://rohaan2802.github.io/GameBoy_Hub/)
[![License](https://img.shields.io/badge/License-MIT-d6b24c?style=for-the-badge)](LICENSE)

</div>

---

## Live Links

| What | Link |
|------|------|
| Repository | [https://github.com/rohaan2802/GameBoy_Hub](https://github.com/rohaan2802/GameBoy_Hub) |
| GitHub Pages | [https://rohaan2802.github.io/GameBoy_Hub/](https://rohaan2802.github.io/GameBoy_Hub/) |
| Maintained source | [https://github.com/rohaan2802/GameBoy_Hub/tree/main/src](https://github.com/rohaan2802/GameBoy_Hub/tree/main/src) |

---

## Contents

1. [Overview and problem statement](#overview-and-problem-statement)
2. [What the project does](#what-the-project-does)
3. [What is inside](#what-is-inside)
4. [Architecture and workflow](#architecture-and-workflow)
5. [Folder structure](#folder-structure)
6. [Technologies](#technologies)
7. [Inputs, methods and saved results](#inputs-methods-and-saved-results)
8. [Build and run](#build-and-run)
9. [Demo without a window](#demo-without-a-window)
10. [Tests and results](#tests-and-results)
11. [Figures](#figures)
12. [Limitations](#limitations)
13. [Verification](#verification)
14. [Author](#author)

---

## Overview and problem statement

This repository holds a C++ course project: a GameBoy-style launcher that opens on a maximized window with a 960×640 playfield and lets the player pick between Snake, Hangman and Wordle. Every game is a class behind a small `Game` interface, the menu, records screen and game picker share one event loop, and the three games are deliberately different in shape — a real-time grid game, a turn-based word game, and a puzzle with per-letter feedback.

The submitted version was one 1,354-line file. It loaded `Images/grid.png`, five WAV files and `Images/arial.ttf` from the working directory, and none of those assets were committed. A fresh clone could not start: the first missing file ended the process with `exit(EXIT_FAILURE)`. The rules also lived inside the drawing code, so nothing could be checked without a display and a person clicking through menus.

Two problems came out of that audit:

- **The project did not run from a clean checkout.** Missing runtime assets are a reproducibility problem, not a detail.
- **Nothing was testable.** Movement, collision, scoring and word state were tangled with event polling and sprite drawing.

This version fixes both. The rules moved into a dependency-free core that the tests and a capture tool drive directly; the front end draws with shapes and one font instead of missing sprite sheets; best results are stored in a small text file; and every screenshot in this README was produced by running that capture tool.

---

## What the project does

| Game | Rules as implemented |
|------|----------------------|
| **Snake** | 32×20 cell board, three levels at 18, 13 and 9 frames per cell (about 3.3, 4.6 and 6.7 cells per second), food worth 10 points, one extra segment per meal, wall and self collisions, pause, restart, food respawn delay, best score kept between runs |
| **Hangman** | Three word banks (51 fruits, 50 vegetables, 50 general words), six wrong guesses, hints capped at half the word length or five, gallows drawn one part per mistake, letter grid showing what has been tried, solved-word counter |
| **Wordle** | Ten five-letter answers, 5×5 grid, typed or clicked letters, green/yellow/grey feedback with repeated letters counted correctly, five rows then the answer is revealed, solved-word counter |
| **Records** | One screen listing the best Snake score and the rounds solved in each word game, read from `gameboy_scores.txt` at launch and updated when a round ends |

Why it is worth looking at: the three games exercise very different state machines — continuous movement, turn-based letter guessing, and row-by-row validation — while sharing one window, one renderer and one event loop. That makes it a compact example of separating rules from presentation in C++, and the records file shows how persistence can stay inside the tested core instead of leaking into the UI.

---

## What is inside

| Location | Contents |
|----------|----------|
| `src/core/` | Snake, Hangman and Wordle rules, the records file format, word banks, seeded random-number generator. No SFML. |
| `src/ui/` | SFML 3 front end: application state machine, screen renderer, palette and shared hit boxes. |
| `src/tools/capture.cpp` | Headless tool that renders every screen offscreen and writes the data behind the figures. |
| `tests/test_core.cpp` | 172 checks over the three models and the records format, no test framework. |
| `data/captures/` | Saved program output: 18 frames, one recorded run, one scoring matrix, one records file. |
| `tools/` | Figure builder, figure manifest, and the script that keeps this README and the site in sync. |
| `docs/` | The GitHub Pages site: one page, stylesheet, script, favicon, 24 figures and 24 thumbnails. |
| `archive/original_single_file/` | The original submission and its README, unchanged, for comparison. |

---

## Architecture and workflow

<a href="docs/assets/figures/22_architecture.png"><img src="docs/assets/figures/22_architecture.png" width="690" alt="Code structure"></a>

| Unit | Responsibility |
|------|----------------|
| `gameboy_core` | All rules and state: movement and collision, word state and hints, tile scoring, the records file format, word banks, deterministic RNG |
| `ui::App` | Screen state machine, keyboard and mouse handling, level timing, pause, restart, saving records when a round ends |
| `ui::Renderer` | Draws each screen from state alone, into a window or an offscreen texture |
| `gameboy_capture` | Builds scripted states, renders them to PNG, records CSV, JSON and the sample records file |
| `test_core` | Drives the core directly and exits non-zero on failure |

**Frame loop:** drain the event queue, update the active game, clear, draw once. In Snake the model decides when a step is due, so level speed lives in the core instead of the drawing code. Rendering is a pure function of state, which is why the same renderer draws both a live window and an offscreen documentation frame.

**Records path:** the app loads `gameboy_scores.txt` before the first frame. When a Snake run ends, or a Hangman/Wordle round is won, the numbers are updated in memory and written back. The file is plain text, so it can be inspected, edited or deleted to reset progress.

**Workflow for the figures:** capture tool → raw 960×640 frames, data files and records sample → figure builder → 1440×900 figures plus 960×600 thumbnails → sync script → this README and the site.

---

## Folder structure

```text
GameBoy_Hub/
├── README.md
├── LICENSE
├── CMakeLists.txt
├── run.bat                configure, build, test and launch the game
├── src/
│   ├── main.cpp           entry point and argument parsing
│   ├── core/              rules, records, word banks, seeded RNG (no SFML)
│   │   ├── snake_model.cpp/.hpp
│   │   ├── hangman_model.cpp/.hpp
│   │   ├── wordle_model.cpp/.hpp
│   │   ├── records.cpp/.hpp
│   │   ├── words.cpp/.hpp
│   │   └── rng.hpp
│   ├── ui/                app state machine, renderer, palette
│   └── tools/capture.cpp  headless frame and data capture
├── tests/
│   └── test_core.cpp      172 checks, no framework
├── data/
│   ├── README.md          what each capture file is
│   └── captures/          18 frames, snake_run.csv, wordle_matrix.json, records.txt
├── docs/
│   ├── index.html
│   └── assets/            css, js, favicon, figures (24), thumbs (24)
├── tools/
│   ├── build_figures.py   builds the 1440x900 figures
│   ├── figures.json       figure titles and captions
│   └── sync_figures.py    keeps README and site in sync
└── archive/
    └── original_single_file/
        ├── i222327_SnakeGame.cpp
        └── README_original.md
```

---

## Technologies

| Piece | Version | Used for |
|-------|---------|----------|
| C++ | 17 | All game and tooling code, built with `-Wall -Wextra` |
| SFML | 3.0.2 | Window, rendering, shapes, text, offscreen render targets |
| CMake | 3.16 or newer | One build that produces four targets |
| Ninja or Make | any | Build backend |
| Python | 3.10 or newer | Figure generation with Pillow and matplotlib |
| HTML, CSS, JavaScript | current browsers | The documentation site, no framework, no build step |

Runtime assets: none. The games draw with shapes and a single TrueType font found on the system, so a clone runs without any image or sound file.

---

## Inputs, methods and saved results

| Stage | Detail |
|-------|--------|
| Inputs | Keyboard and mouse in the window; a seed per model; three Hangman word banks and a ten-word Wordle bank; the records file from the previous session |
| Methods | Cell-based movement on a 32×20 board, level timing in frames per step, exact grid collision, two-pass Wordle scoring with letter counts, seeded xorshift RNG, `key=value` records file with clamping and junk tolerance |
| Outputs | On screen: score, length, masked word, wrong guesses, tile colours, best results. On disk: 18 PNG frames, a CSV of one run, a JSON scoring matrix, a sample records file |
| Saved results | `data/captures/snake_run.csv` — 19 steps, 190 points, 22 segments. `data/captures/wordle_matrix.json` — five guesses against one answer. `data/captures/records.txt` — the file the Records screen was rendered from |

The recorded run follows a scripted serpentine path with the food placed one cell ahead each time. Every number comes from the same model the game uses.

<a href="docs/assets/figures/23_snake_run.png"><img src="docs/assets/figures/23_snake_run.png" width="690" alt="Recorded snake run"></a>

---

## Build and run

SFML 3 is the only external dependency. The core and the tests build without it.

### Windows

Double-click `run.bat` — or run it from a terminal. It checks the machine first and installs only what is missing: CMake, the Visual Studio C++ build tools and SFML 3 (downloaded once into `.deps/`). Anything already present — CMake, MSVC, or an SFML 3 package found through `SFML_DIR`, vcpkg, MSYS2 or the usual install folders — is reused as it is, so a second run goes straight to configuring. Then it builds every target, runs the core test suite and opens the game window.

Point it at a specific SFML 3 install when you have one:

```bat
set SFML_DIR=C:\path\to\SFML
run.bat
```

Any extra arguments are passed to CMake, so `run.bat -DCMAKE_PREFIX_PATH=C:\path\to\SFML` works too. The launcher tries a static SFML link first and falls back to the shared libraries automatically. Set `GAMEBOY_NO_RUN=1` to build and test without opening the window.

Or drive CMake directly:

```bat
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/path/to/SFML"
cmake --build build
build\gameboy.exe
```

If SFML was built as a static library, add `-DSFML_STATIC_LIBRARIES=ON` to the configure step.

### macOS and Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/test_core
./build/gameboy
```

### Controls

| Screen | Input |
|--------|-------|
| Menu | Mouse, or W/S to move between Play, Records, Instructions and Quit, Enter to pick |
| Game select | Click a card, or press 1, 2 or 3 |
| Snake | W A S D or arrow keys, P to pause, R to restart |
| Hangman | Type letters, click Hint, R to replay once the round ends |
| Wordle | Type five letters and press Enter, Backspace to correct |
| Window | Opens maximized on the primary display; resize it, or press F11 for full screen. The playfield keeps its 3:2 shape and clicks still land on the right button |
| Anywhere | Esc goes back one screen, or click the MENU chip in a game header; on the main menu Esc (or Quit) closes the window |

The renderer looks for a TrueType font in `assets/fonts`, then in the usual system locations. Pass one explicitly with `gameboy --font path/to/font.ttf` if none is found.

---

## Demo without a window

The capture tool runs the same models and renderer offscreen, so the documentation can be regenerated on a machine with no display:

```bash
mkdir -p data/captures
./build/gameboy_capture data/captures
python tools/build_figures.py
python tools/sync_figures.py
```

The first command writes the 18 frames, the two data files and a records sample, the second composes the 1440×900 figures and their thumbnails, and the third rewrites the figure blocks here and on the site from `tools/figures.json`.

---

## Tests and results

```bash
g++ -std=c++17 -Isrc src/core/*.cpp tests/test_core.cpp -o test_core
./test_core
```

| Area | Checks |
|------|--------|
| Level pacing | 18, 13 and 9 frames per step, and that the ordering of difficulties holds |
| Snake start state | Three segments, zero score, food never under the body, head inside the board |
| Direction rules | Reversals rejected, valid turns accepted |
| Eating and growth | +10 points, one extra segment, food cleared |
| Food respawn | Absent after a meal, back within the respawn window |
| Collisions | Wall ends the run, a tight loop ends the run on its own body |
| Hangman | Masking, repeat guesses, six mistakes, hints, win and loss |
| Wordle | Typing limits, short guess rejected, five rows, win, loss, repeated-letter scoring |
| Records file | Format round-trip, junk and negative values ignored, best score only improves, missing file starts clean |

**Result on this machine:** 172 of 172 checks passed with GCC 15.2, exit code 0. The build produced `gameboy`, `gameboy_capture` and `test_core` with SFML 3.0.2 in release mode.

<a href="docs/assets/figures/19_test_suite.png"><img src="docs/assets/figures/19_test_suite.png" width="690" alt="Core test suite output"></a>

---

## Figures

Every image below was produced by this project: 18 screens from the capture tool, two console transcripts, two diagrams derived from the source layout, and two charts built from saved run data. Nothing here is a mock-up.

<!-- figures:start -->
#### 1. Main menu

<a href="docs/assets/figures/01_menu.png"><img src="docs/assets/figures/01_menu.png" width="690" alt="Main menu of the GameBoy hub with Play, Instructions and Quit"></a>

The hub on launch: one 960x640 window with Play, Instructions and Quit, and the pink shell colour taken from the original submission.

#### 2. Instructions screen

<a href="docs/assets/figures/02_instructions.png"><img src="docs/assets/figures/02_instructions.png" width="690" alt="Instructions screen listing the controls for Snake, Hangman and Wordle"></a>

Controls for all three games on one screen; a click or Esc goes back to the main menu, and a MENU chip sits in every game header.

#### 3. Game select

<a href="docs/assets/figures/03_game_select.png"><img src="docs/assets/figures/03_game_select.png" width="690" alt="Three game cards for Hangman, Snake and Wordle with the Snake card highlighted"></a>

Game select with the Snake card highlighted, drawn entirely from shapes so no sprite sheet has to be shipped with the source.

#### 4. Snake level select

<a href="docs/assets/figures/04_snake_levels.png"><img src="docs/assets/figures/04_snake_levels.png" width="690" alt="Snake level select overlay with three levels labelled slow, steady and fast"></a>

The three Snake levels as they map to timing: 18, 13 and 9 frames per cell, about 3.3, 4.6 and 6.7 cells per second.

#### 5. Snake at the start of a run

<a href="docs/assets/figures/05_snake_playing.png"><img src="docs/assets/figures/05_snake_playing.png" width="690" alt="Snake board with a three segment snake and a food item ahead of the head"></a>

A fresh run: three segments on the 32x20 cell board, the score strip across the top and the food two rows below the head.

#### 6. Snake after feeding

<a href="docs/assets/figures/06_snake_grown.png"><img src="docs/assets/figures/06_snake_grown.png" width="690" alt="Snake board with a nine segment snake that has turned a corner, score sixty"></a>

After six meals the snake is nine segments long and has scored 60 points; the body has just turned the corner of its L-shaped path.

#### 7. Pause overlay

<a href="docs/assets/figures/07_snake_paused.png"><img src="docs/assets/figures/07_snake_paused.png" width="690" alt="Pause panel with Resume and Restart options over the Snake board"></a>

Pause freezes movement and offers Resume and Restart on a panel that matches the 400x300 overlay from the original code.

#### 8. Snake game over

<a href="docs/assets/figures/08_snake_gameover.png"><img src="docs/assets/figures/08_snake_gameover.png" width="690" alt="Game over screen showing the final score and snake length"></a>

The run ending against the wall, with the final score and length kept on screen until the player leaves.

#### 9. Hangman categories

<a href="docs/assets/figures/09_hangman_categories.png"><img src="docs/assets/figures/09_hangman_categories.png" width="690" alt="Category selection for Hangman showing fruits, vegetables and general words"></a>

The three word banks carried over from the original: 51 fruits, 50 vegetables and 50 general words, all lower case.

#### 10. Hangman in play

<a href="docs/assets/figures/10_hangman_playing.png"><img src="docs/assets/figures/10_hangman_playing.png" width="690" alt="Hangman round with one revealed letter, one wrong guess and the letter grid"></a>

One correct and one wrong guess, with the letter grid showing which letters have been tried and which are part of the word.

#### 11. Hangman gallows at stage four

<a href="docs/assets/figures/11_hangman_gallows.png"><img src="docs/assets/figures/11_hangman_gallows.png" width="690" alt="Hangman gallows drawing with head, body and both arms after four wrong guesses"></a>

Stage four of six: head, body and both arms, using the same arm rotations and offsets as the original gallows routine.

#### 12. Hangman solved

<a href="docs/assets/figures/12_hangman_won.png"><img src="docs/assets/figures/12_hangman_won.png" width="690" alt="Result panel showing a solved Hangman word"></a>

Every letter revealed ends the round as solved, and the result panel names the word and offers a replay.

#### 13. Hangman lost

<a href="docs/assets/figures/13_hangman_lost.png"><img src="docs/assets/figures/13_hangman_lost.png" width="690" alt="Hangman loss screen after six wrong guesses with the answer revealed"></a>

Six different wrong letters finish the round; repeating a letter no longer counts twice, which it did in the original.

#### 14. Wordle at the start

<a href="docs/assets/figures/14_wordle_start.png"><img src="docs/assets/figures/14_wordle_start.png" width="690" alt="Empty Wordle grid and the on-screen keyboard"></a>

An empty 5x5 grid with the on-screen keyboard, ready for typed or clicked letters.

#### 15. Wordle in progress

<a href="docs/assets/figures/15_wordle_progress.png"><img src="docs/assets/figures/15_wordle_progress.png" width="690" alt="Wordle grid with two scored rows and three letters typed into the third"></a>

Two scored rows and three typed letters: green marks the exact position, yellow marks a letter that belongs elsewhere, grey marks an absent letter.

#### 16. Wordle solved

<a href="docs/assets/figures/16_wordle_won.png"><img src="docs/assets/figures/16_wordle_won.png" width="690" alt="Wordle win panel after submitting the correct five letter word"></a>

Submitting the answer on the first row ends the round immediately and shows the solved panel.

#### 17. Wordle lost

<a href="docs/assets/figures/17_wordle_lost.png"><img src="docs/assets/figures/17_wordle_lost.png" width="690" alt="Wordle loss panel after five incorrect guesses"></a>

Five scored rows and no match: the round ends and the answer is revealed.

#### 18. Records screen

<a href="docs/assets/figures/18_records.png"><img src="docs/assets/figures/18_records.png" width="690" alt="Records screen listing the best Snake score and the Hangman and Wordle rounds solved"></a>

Persistent records: the best Snake score plus the number of Hangman and Wordle rounds solved, read back from gameboy_scores.txt whenever the game starts.

#### 19. Core test suite output

<a href="docs/assets/figures/19_test_suite.png"><img src="docs/assets/figures/19_test_suite.png" width="690" alt="Console output from the core test suite showing 172 passing checks"></a>

The dependency-free test suite: 172 checks over level pacing, movement, collision, scoring, Hangman state, Wordle tile rules and the records file format.

#### 20. CMake and Ninja build

<a href="docs/assets/figures/20_build_output.png"><img src="docs/assets/figures/20_build_output.png" width="690" alt="Console output from configuring and building the project with CMake and Ninja"></a>

One configure and build produces the core library, the game, the capture tool and the test runner.

#### 21. Repository layout

<a href="docs/assets/figures/21_project_structure.png"><img src="docs/assets/figures/21_project_structure.png" width="690" alt="Folder tree of the reorganised repository"></a>

The final layout: source split into core and UI, tests, capture data, the documentation site and the archived original submission.

#### 22. Code structure

<a href="docs/assets/figures/22_architecture.png"><img src="docs/assets/figures/22_architecture.png" width="690" alt="Diagram of the app, renderer, models, tests and SFML dependencies"></a>

How the pieces depend on each other; the outlined band is the core, which uses no SFML types and is what the tests exercise.

#### 23. Recorded snake run

<a href="docs/assets/figures/23_snake_run.png"><img src="docs/assets/figures/23_snake_run.png" width="690" alt="Chart of score and snake length across the recorded feeding run"></a>

Score and length across the scripted 19-step feeding run recorded by the capture tool: 190 points and 22 segments.

#### 24. Wordle tile scoring

<a href="docs/assets/figures/24_wordle_matrix.png"><img src="docs/assets/figures/24_wordle_matrix.png" width="690" alt="Table of five Wordle guesses with each tile coloured by its score"></a>

The scoring rule applied to five guesses against the same answer, including repeated letters counting only as often as they appear.
<!-- figures:end -->
---

## Limitations

- The build is silent. The original played five WAV cues; this version drops audio so it runs on any machine and captures frames without an audio device.
- The window opens at 960×640 and can be resized, maximized or taken full screen with F11. Every screen is laid out in pixels, so a larger window letterboxes the 960×640 canvas instead of reflowing it.
- Records are one number per game: the best Snake score and a solved-round count for the two word games. There is no per-level or per-category breakdown.
- Wordle accepts any five letters rather than checking a dictionary, matching the original behaviour.
- The archived original file is kept for comparison and is not buildable against SFML 3.
- The renderer needs a TrueType font and stops with a clear message if none is found.

---

## Verification

What was actually run before this was handed over:

| Check | Result |
|-------|--------|
| CMake configure and build of all four targets (GCC 15.2, SFML 3.0.2, release) | Passed |
| Core test suite, 172 checks | Passed, exit code 0 |
| Capture tool, 18 frames plus two data files and a records sample | Passed, exit code 0 |
| Figure builder, 24 figures and 24 thumbnails | Passed |
| Site at desktop, tablet and phone widths in both themes | Checked in a browser |

What this does not prove: the tests cover game rules and the records format, not pixels. Nobody played every level to the end on every platform, and the window was verified through rendered frames rather than a long interactive session.

---

## Author

**Mohammad Rohaan**
BS Computer Science, FAST-NUCES — roll number 22I-2327, which is also the identifier in the original source file name.

[github.com/rohaan2802](https://github.com/rohaan2802)
