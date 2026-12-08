# Captured data

Everything in `data/captures/` is written by `gameboy_capture`, the headless tool in
`src/tools/capture.cpp`. Nothing here is typed by hand.

## Frames

`01_menu.png` … `18_records.png` are 960×640 renders of the real screens. Each one is produced
by building a specific game state, drawing it through `ui::Renderer` into an `sf::RenderTexture`
and saving the result. The figure builder scales them onto 1440×900 canvases and creates the
960×600 thumbnails used by the site.

| File | State |
|------|-------|
| `01_menu.png` | Main menu, Play highlighted |
| `02_instructions.png` | Instructions |
| `03_game_select.png` | Game picker, Snake highlighted |
| `04_snake_levels.png` | Snake level select |
| `05_snake_playing.png` | Snake, fresh run, food placed ahead |
| `06_snake_grown.png` | Snake after six meals, L-shaped body |
| `07_snake_paused.png` | Pause panel |
| `08_snake_gameover.png` | Wall collision |
| `09_hangman_categories.png` | Category select |
| `10_hangman_playing.png` | One correct and one wrong guess |
| `11_hangman_gallows.png` | Four wrong guesses |
| `12_hangman_won.png` | Solved |
| `13_hangman_lost.png` | Six wrong guesses |
| `14_wordle_start.png` | Empty grid |
| `15_wordle_progress.png` | Two scored rows, three typed letters |
| `16_wordle_won.png` | Answer on the first row |
| `17_wordle_lost.png` | Five scored rows |
| `18_records.png` | Records screen, drawn from the records file below |

## `snake_run.csv`

One scripted feeding run on level 2 (5 frames per step). The snake follows a serpentine path and the
food is placed one cell ahead for each step, so the run is deterministic and can be reproduced.

| Column | Meaning |
|--------|---------|
| `step` | Snake steps taken, 0 is the starting state |
| `direction` | Direction used for that step |
| `score` | Score after the step (10 points per meal) |
| `length` | Segments after the step |
| `eaten` | Meals eaten so far |

Final state: 19 steps, 190 points, 22 segments. Read by `tools/build_figures.py` to draw figure 22.

## `wordle_matrix.json`

Five guesses scored against one answer, written by `WordleModel::evaluate_guess`:

```json
{
  "secret": "plums",
  "guesses": [
    { "guess": "crane", "tiles": ["absent", "absent", "absent", "absent", "absent"] }
  ]
}
```

Each `tiles` array has one entry per letter: `correct`, `present` or `absent`. The first four
guesses are deliberately wrong; the last one is the answer. Read by `tools/build_figures.py` to draw
figure 23.

## `records.txt`

Written by the capture tool with `save_records`, then read back with `load_records` before the
Records screen is rendered, so the figure shows what the game would show for that file:

```text
# GameBoy hub records - deleting this file resets every best result
snake_best=190
hangman_solved=3
wordle_solved=2
```

The game itself writes the same format to `gameboy_scores.txt` in its working directory. Values below
zero are clamped and unknown keys are ignored, which the test suite checks.

## `test_output.txt` and `build_output.txt`

Plain transcripts of the test run and the CMake/Ninja build, captured so the two console figures show
real output rather than a retyped version.
