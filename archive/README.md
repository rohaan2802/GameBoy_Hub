# Archived original submission

`original_single_file/` holds the project exactly as it was submitted for the course, kept so the
rebuild can be compared against it.

| File | What it is |
|------|------------|
| `i222327_SnakeGame.cpp` | The complete submission: 1,354 lines, all three games, the hub and the drawing code in one translation unit |
| `README_original.md` | The README written for that version, including its own notes on the code and its known limitations |

## Why it is kept

The rewrite moved the rules into `src/core/` and the drawing into `src/ui/`. Without the original,
there is no way to check what behaviour came from the submission and what changed during the rebuild.

## What it needs to build

It targets SFML 2.x and expects these files in the working directory, none of which were ever
committed:

```text
Images/grid.png, snake.png, food.png, snakeLevels.png, buttons.png,
       background.jpg, load1.png, 3.png, arial.ttf
game.wav, snake.wav, sound.wav, happy.wav, sound1.wav
```

Because those assets are missing and the code calls `exit(EXIT_FAILURE)` on several failed loads, the
file does not run from a clean checkout. It is reference material, not a build target: nothing in
`CMakeLists.txt` compiles it.

## Behaviour that changed in the maintained version

| Original | Maintained |
|----------|------------|
| `Menu::navigate` falls off the end without a return value | Returns a value on every path |
| Instructions say "click anywhere to return", with no handler | Click or Escape returns to the menu |
| Snake restart resets the length to 3 but keeps the larger array | Restart reallocates the body |
| Self collision starts at body index 4 | Checked against every segment except the one the tail vacates |
| `foodTimer` is a static shared by every instance | Per-instance counter |
| Grid texture reloaded from disk every frame | Loaded once |
| Wordle marks repeated letters as present without counting | Two-pass scoring with per-letter counts |
| Hangman counts a repeated wrong letter as another mistake | Repeat guesses are ignored |
| A wrong guess on a word with one letter closes the window | Games return to the picker |
