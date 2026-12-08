// Unit tests for the game core. No framework, no external dependencies:
//   g++ -std=c++17 -Isrc src/core/*.cpp tests/test_core.cpp -o tests/test_core
// Exit code is 0 only when every check passes.

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "core/hangman_model.hpp"
#include "core/records.hpp"
#include "core/snake_model.hpp"
#include "core/wordle_model.hpp"
#include "core/words.hpp"

namespace {

int g_checks = 0;
int g_failures = 0;
std::string g_section;

void section(const std::string& name) {
    g_section = name;
    std::cout << "\n[" << name << "]\n";
}

void check(bool condition, const std::string& description, int line) {
    ++g_checks;
    if (condition) {
        std::cout << "  pass  " << description << "\n";
    } else {
        ++g_failures;
        std::cout << "  FAIL  " << description << "  (line " << line << ")\n";
    }
}

#define CHECK(condition) check((condition), #condition, __LINE__)

#define CHECK_EQ(actual, expected)                                                        \
    do {                                                                                  \
        const auto actual_value = (actual);                                               \
        const auto expected_value = (expected);                                           \
        check(actual_value == expected_value, std::string(#actual) + " == " + #expected,   \
              __LINE__);                                                                  \
    } while (false)

using gameboy::Cell;
using gameboy::Direction;
using gameboy::GuessOutcome;
using gameboy::HangmanCategory;
using gameboy::HangmanModel;
using gameboy::Level;
using gameboy::SnakeModel;
using gameboy::StepResult;
using gameboy::TileState;
using gameboy::WordleModel;
using gameboy::level_spec;

// Moves the snake forward by one cell, ignoring intermediate frames.
StepResult step_once(SnakeModel& model) {
    return model.advance_to_next_step(64);
}

void test_levels() {
    section("Level pacing");
    CHECK_EQ(level_spec(Level::Easy).frames_per_step, 18);
    CHECK_EQ(level_spec(Level::Normal).frames_per_step, 13);
    CHECK_EQ(level_spec(Level::Hard).frames_per_step, 9);
    CHECK(level_spec(Level::Easy).frames_per_step > level_spec(Level::Normal).frames_per_step);
    CHECK(level_spec(Level::Normal).frames_per_step > level_spec(Level::Hard).frames_per_step);
    CHECK_EQ(std::string(level_spec(Level::Hard).label), std::string("Level 3 - Swift"));
}

void test_snake_start_state() {
    section("Snake - starting state");
    SnakeModel snake(Level::Normal, 1234u);
    CHECK_EQ(static_cast<int>(snake.length()), 3);
    CHECK_EQ(snake.score(), 0);
    CHECK(snake.alive());
    CHECK(snake.has_food());
    CHECK(snake.head() != snake.food());

    for (const Cell& segment : snake.body()) {
        CHECK(segment != snake.food());
    }

    CHECK(snake.head().x >= 0 && snake.head().x < gameboy::kBoardColumns);
    CHECK(snake.head().y >= 0 && snake.head().y < gameboy::kBoardRows);
}

void test_snake_frame_pacing() {
    section("Snake - level timing drives movement");
    SnakeModel easy(Level::Easy, 7u);
    for (int frame = 0; frame < 17; ++frame) {
        CHECK(easy.update() == StepResult::Waiting);
    }
    CHECK(easy.update() == StepResult::Moved);

    SnakeModel hard(Level::Hard, 7u);
    for (int frame = 0; frame < 8; ++frame) {
        CHECK(hard.update() == StepResult::Waiting);
    }
    CHECK(hard.update() == StepResult::Moved);
}

void test_snake_rejects_reversal() {
    section("Snake - direction rules");
    SnakeModel snake(Level::Normal, 99u);
    CHECK(snake.turn(Direction::Left) == false);  // reversal, facing right
    CHECK(snake.turn(Direction::Up) == true);
    CHECK(snake.direction() == Direction::Up);
    CHECK(snake.turn(Direction::Down) == false);  // reversal of the new heading
    CHECK(snake.direction() == Direction::Up);
}

void test_snake_eats_and_scores() {
    section("Snake - eating, scoring and growth");
    SnakeModel snake(Level::Hard, 5u);
    const Cell head = snake.head();
    snake.set_food({head.x + 1, head.y});

    CHECK(step_once(snake) == StepResult::Ate);
    CHECK_EQ(snake.score(), 10);
    CHECK_EQ(static_cast<int>(snake.length()), 4);
    CHECK_EQ(snake.eaten(), 1);
    CHECK(snake.has_food() == false);
}

void test_snake_food_respawns() {
    section("Snake - food respawn delay");

    // Pick a seed whose head starts well clear of the right wall, so the snake
    // survives the whole respawn window while it runs.
    std::uint32_t seed = 1;
    for (std::uint32_t candidate = 1; candidate < 200; ++candidate) {
        SnakeModel probe(Level::Normal, candidate);
        if (probe.head().x < 8) {
            seed = candidate;
            break;
        }
    }

    SnakeModel snake(Level::Normal, seed);
    const Cell head = snake.head();
    snake.set_food({head.x + 1, head.y});
    CHECK(step_once(snake) == StepResult::Ate);
    CHECK(snake.has_food() == false);

    int frames = 0;
    while (!snake.has_food() && frames < 400 && snake.alive()) {
        snake.update();
        ++frames;
    }
    CHECK(snake.alive());
    CHECK(snake.has_food());
    CHECK(frames <= gameboy::kFoodRespawnFrames + 8);
}

void test_snake_wall_collision() {
    section("Snake - wall collision ends the run");
    SnakeModel snake(Level::Hard, 3u);
    snake.turn(Direction::Right);

    StepResult result = StepResult::Waiting;
    int guard = 0;
    while (snake.alive() && guard < 200) {
        result = step_once(snake);
        ++guard;
    }
    CHECK(result == StepResult::HitWall);
    CHECK(snake.alive() == false);
}

void test_snake_self_collision() {
    section("Snake - self collision ends the run");
    SnakeModel snake(Level::Hard, 11u);

    // Grow to five segments by feeding straight ahead twice.
    for (int meal = 0; meal < 2; ++meal) {
        const Cell head = snake.head();
        snake.set_food({head.x + 1, head.y});
        CHECK(step_once(snake) == StepResult::Ate);
    }
    CHECK_EQ(static_cast<int>(snake.length()), 5);

    // Drive a tight square: the head comes back onto its own body.
    snake.turn(Direction::Down);
    step_once(snake);
    snake.turn(Direction::Left);
    step_once(snake);
    snake.turn(Direction::Up);
    const StepResult result = step_once(snake);

    CHECK(result == StepResult::HitSelf);
    CHECK(snake.alive() == false);
}

void test_snake_restart() {
    section("Snake - restart clears the run");
    SnakeModel snake(Level::Easy, 42u);
    const Cell head = snake.head();
    snake.set_food({head.x + 1, head.y});
    step_once(snake);
    CHECK_EQ(snake.score(), 10);

    snake.restart();
    CHECK_EQ(snake.score(), 0);
    CHECK_EQ(static_cast<int>(snake.length()), 3);
    CHECK(snake.alive());
    CHECK_EQ(snake.eaten(), 0);
}

void test_hangman_basics() {
    section("Hangman - word selection and masking");
    HangmanModel game(HangmanCategory::Fruits, 2024u);
    CHECK(!game.secret().empty());

    const std::string& bank_word = game.secret();
    const std::vector<std::string>& fruits = gameboy::fruit_words();
    CHECK(std::find(fruits.begin(), fruits.end(), bank_word) != fruits.end());

    const std::string masked = game.masked_word();
    CHECK(masked.find('_') != std::string::npos);
    CHECK_EQ(static_cast<int>(game.wrong_guesses()), 0);
    CHECK(!game.won());
    CHECK(!game.lost());
}

void test_hangman_guessing() {
    section("Hangman - guessing rules");
    HangmanModel game(HangmanCategory::General, 77u);
    const char first = game.secret().front();

    CHECK(game.guess(first) == GuessOutcome::Correct);
    CHECK(game.letter_revealed(first));
    CHECK_EQ(static_cast<int>(game.wrong_guesses()), 0);

    // Repeating a letter must not count as another mistake.
    CHECK(game.guess(first) == GuessOutcome::Repeated);
    CHECK_EQ(static_cast<int>(game.wrong_guesses()), 0);

    // A letter that is not in the word counts exactly once.
    char absent = 'q';
    for (char candidate = 'a'; candidate <= 'z'; ++candidate) {
        if (game.secret().find(candidate) == std::string::npos) {
            absent = candidate;
            break;
        }
    }
    CHECK(game.guess(absent) == GuessOutcome::Wrong);
    CHECK_EQ(static_cast<int>(game.wrong_guesses()), 1);

    // Nothing outside a-z is accepted.
    CHECK(game.guess('1') == GuessOutcome::Ignored);
    CHECK_EQ(static_cast<int>(game.wrong_guesses()), 1);
}

void test_hangman_loss_and_win() {
    section("Hangman - win and loss conditions");
    HangmanModel loser(HangmanCategory::Vegetables, 5u);
    int mistakes = 0;
    for (char candidate = 'a'; candidate <= 'z' && !loser.lost(); ++candidate) {
        if (loser.secret().find(candidate) == std::string::npos) {
            if (loser.guess(candidate) == GuessOutcome::Wrong) {
                ++mistakes;
            }
        }
    }
    CHECK_EQ(mistakes, HangmanModel::kMaxWrongGuesses);
    CHECK(loser.lost());
    CHECK(loser.over());
    CHECK_EQ(loser.gallows_stage(), HangmanModel::kMaxWrongGuesses);

    // Guessing every letter of the secret must finish the round without a loss.
    HangmanModel winner(HangmanCategory::General, 8u);
    for (char letter : winner.secret()) {
        winner.guess(letter);
    }
    CHECK(winner.won());
    CHECK(winner.over());
}

void test_hangman_hints() {
    section("Hangman - hints");
    HangmanModel game(HangmanCategory::Fruits, 15u);
    const int expected_hints = std::min(static_cast<int>(game.secret().size()) / 2, 5);
    CHECK_EQ(game.hints_left(), expected_hints);

    const int before = game.hints_left();
    CHECK(game.reveal_hint());
    CHECK_EQ(game.hints_left(), before - 1);
    CHECK(game.masked_word().find('_') != std::string::npos || game.won());

    for (int i = 0; i < 10; ++i) {
        game.reveal_hint();
    }
    CHECK_EQ(game.hints_left(), 0);
    CHECK(game.reveal_hint() == false);
}

void test_wordle_basics() {
    section("Wordle - typing rules");
    WordleModel game(314u);
    CHECK_EQ(static_cast<int>(game.secret().size()), 5);
    CHECK_EQ(game.current_row(), 0);

    CHECK(game.type_letter('a'));
    CHECK(game.type_letter('B'));  // upper case is folded to lower case
    CHECK_EQ(game.current_guess(), std::string("ab"));

    CHECK(game.backspace());
    CHECK_EQ(game.current_guess(), std::string("a"));

    CHECK(game.type_letter('#') == false);  // non-letters rejected

    while (static_cast<int>(game.current_guess().size()) < 5) {
        game.type_letter('x');
    }
    CHECK(game.type_letter('z') == false);  // the row holds five letters
    CHECK_EQ(static_cast<int>(game.current_guess().size()), 5);

    game.backspace();
    game.backspace();
    game.backspace();
    game.backspace();
    CHECK(game.submit() == false);  // too short to submit
    CHECK_EQ(game.current_row(), 0);
}

void test_wordle_scoring() {
    section("Wordle - tile scoring");
    WordleModel game(1u);
    const std::string secret = game.secret();

    const std::vector<TileState> exact = game.evaluate_guess(secret);
    CHECK_EQ(static_cast<int>(exact.size()), 5);
    for (TileState state : exact) {
        CHECK(state == TileState::Correct);
    }

    // Replacing the first letter with one that is not in the secret must leave
    // that single tile grey and keep the other four green.
    char unused = 'a';
    for (char candidate = 'a'; candidate <= 'z'; ++candidate) {
        if (secret.find(candidate) == std::string::npos) {
            unused = candidate;
            break;
        }
    }
    std::string altered = secret;
    altered[0] = unused;

    const std::vector<TileState> states = game.evaluate_guess(altered);
    CHECK(states[0] == TileState::Absent);
    for (std::size_t position = 1; position < states.size(); ++position) {
        CHECK(states[position] == TileState::Correct);
    }
}

void test_wordle_repeated_letters() {
    section("Wordle - repeated letters are counted once");
    // Drive the same scoring rule through the public API with a fixed secret by
    // scoring a guess that is known to over-use a letter.
    WordleModel game(1u);
    const std::string secret = game.secret();

    // Count available copies of each letter in the secret.
    std::vector<int> available(26, 0);
    for (char letter : secret) {
        ++available[static_cast<std::size_t>(letter - 'a')];
    }

    const std::string guess(5, secret[0]);
    const std::vector<TileState> states = game.evaluate_guess(guess);

    int greens = 0;
    int yellows = 0;
    for (TileState state : states) {
        greens += state == TileState::Correct ? 1 : 0;
        yellows += state == TileState::Present ? 1 : 0;
    }

    const int copies = available[static_cast<std::size_t>(secret[0] - 'a')];
    CHECK(greens + yellows <= copies);
}

void test_wordle_game_over() {
    section("Wordle - five rows and game over");
    WordleModel game(9u);
    const std::string secret = game.secret();

    std::string wrong = "zzzzz";
    if (wrong == secret) {
        wrong = "yyyyy";
    }

    for (int row = 0; row < WordleModel::kRows; ++row) {
        for (char letter : wrong) {
            game.type_letter(letter);
        }
        CHECK(game.submit());
    }

    CHECK(game.lost());
    CHECK(game.over());
    CHECK_EQ(game.current_row(), WordleModel::kRows);
    CHECK(game.type_letter('a') == false);

    game.restart(10u);
    CHECK_EQ(game.current_row(), 0);
    CHECK(!game.over());
}

void test_wordle_win() {
    section("Wordle - exact guess wins");
    WordleModel game(22u);
    for (char letter : game.secret()) {
        game.type_letter(letter);
    }
    CHECK(game.submit());
    CHECK(game.won());
    CHECK(!game.lost());
    CHECK_EQ(game.current_row(), 1);
}

void test_records_format() {
    section("Records - file format");

    const gameboy::Records fresh;
    CHECK_EQ(fresh.snake_best, 0);
    CHECK_EQ(fresh.hangman_solved, 0);
    CHECK_EQ(fresh.wordle_solved, 0);

    gameboy::Records written;
    written.snake_best = 120;
    written.hangman_solved = 4;
    written.wordle_solved = 2;

    const std::string text = gameboy::format_records(written);
    CHECK(text.find("snake_best=120") != std::string::npos);
    CHECK(text.find("hangman_solved=4") != std::string::npos);
    CHECK(text.find("wordle_solved=2") != std::string::npos);

    const gameboy::Records parsed = gameboy::parse_records(text);
    CHECK_EQ(parsed.snake_best, 120);
    CHECK_EQ(parsed.hangman_solved, 4);
    CHECK_EQ(parsed.wordle_solved, 2);

    // Junk, comments and impossible values must not break the parser.
    const gameboy::Records messy = gameboy::parse_records(
        "# comment\nnot-an-entry\nsnake_best=oops\nwordle_solved=-5\nhangman_solved=3\n");
    CHECK_EQ(messy.snake_best, 0);
    CHECK_EQ(messy.wordle_solved, 0);
    CHECK_EQ(messy.hangman_solved, 3);
}

void test_records_best_score() {
    section("Records - best score only improves");
    gameboy::Records records;

    gameboy::note_snake_score(records, 40);
    CHECK_EQ(records.snake_best, 40);

    gameboy::note_snake_score(records, 20);
    CHECK_EQ(records.snake_best, 40);

    gameboy::note_snake_score(records, 90);
    CHECK_EQ(records.snake_best, 90);

    gameboy::note_snake_score(records, -30);
    CHECK_EQ(records.snake_best, 90);
}

void test_records_round_trip() {
    section("Records - save and load");
    const std::string path = "test_records.tmp";

    gameboy::Records missing;
    missing.snake_best = 7;
    CHECK(gameboy::load_records(path, missing) == false);

    gameboy::Records saved;
    saved.snake_best = 190;
    saved.hangman_solved = 3;
    saved.wordle_solved = 1;
    CHECK(gameboy::save_records(path, saved));

    gameboy::Records loaded;
    CHECK(gameboy::load_records(path, loaded));
    CHECK_EQ(loaded.snake_best, 190);
    CHECK_EQ(loaded.hangman_solved, 3);
    CHECK_EQ(loaded.wordle_solved, 1);

    std::remove(path.c_str());
}

void test_word_banks() {
    section("Word banks");
    CHECK(!gameboy::fruit_words().empty());
    CHECK(!gameboy::vegetable_words().empty());
    CHECK(!gameboy::general_words().empty());
    CHECK_EQ(static_cast<int>(gameboy::wordle_words().size()), 10);

    for (const std::string& word : gameboy::wordle_words()) {
        CHECK_EQ(static_cast<int>(word.size()), 5);
    }
}

}  // namespace

int main() {
    std::cout << "GameBoy hub - core test suite\n";
    std::cout << "============================\n";

    test_levels();
    test_snake_start_state();
    test_snake_frame_pacing();
    test_snake_rejects_reversal();
    test_snake_eats_and_scores();
    test_snake_food_respawns();
    test_snake_wall_collision();
    test_snake_self_collision();
    test_snake_restart();
    test_hangman_basics();
    test_hangman_guessing();
    test_hangman_loss_and_win();
    test_hangman_hints();
    test_wordle_basics();
    test_wordle_scoring();
    test_wordle_repeated_letters();
    test_wordle_game_over();
    test_wordle_win();
    test_records_format();
    test_records_best_score();
    test_records_round_trip();
    test_word_banks();

    std::cout << "\n============================\n";
    std::cout << g_checks - g_failures << " / " << g_checks << " checks passed\n";
    if (g_failures > 0) {
        std::cout << g_failures << " FAILED\n";
        return 1;
    }
    std::cout << "ALL TESTS PASSED\n";
    return 0;
}
