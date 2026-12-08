// Headless capture: renders every screen of the hub into PNG files without
// opening a window, and records the data behind the snake run so the figures in
// the documentation come from real program output.
//
//   gameboy_capture <output-directory>

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "core/hangman_model.hpp"
#include "core/records.hpp"
#include "core/snake_model.hpp"
#include "core/wordle_model.hpp"
#include "ui/renderer.hpp"
#include "ui/theme.hpp"

namespace {

using gameboy::Cell;
using gameboy::Direction;
using gameboy::HangmanCategory;
using gameboy::HangmanModel;
using gameboy::Level;
using gameboy::SnakeModel;
using gameboy::StepResult;
using gameboy::WordleModel;
using gameboy::ui::HangmanPhase;
using gameboy::ui::Renderer;
using gameboy::ui::SnakePhase;

constexpr unsigned kWidth = 960;
constexpr unsigned kHeight = 640;

Cell delta_of(Direction direction) {
    switch (direction) {
        case Direction::Up:
            return {0, -1};
        case Direction::Down:
            return {0, 1};
        case Direction::Left:
            return {-1, 0};
        case Direction::Right:
        default:
            return {1, 0};
    }
}

// Finds a seed that puts the snake near the middle of the board, so the captured
// frames show the whole body instead of a corner.
SnakeModel centered_snake(Level level) {
    for (std::uint32_t seed = 1; seed < 20000; ++seed) {
        SnakeModel candidate(level, seed);
        const Cell head = candidate.head();
        if (head.x >= 12 && head.x <= 18 && head.y >= 8 && head.y <= 12) {
            return candidate;
        }
    }
    return SnakeModel(level, 1u);
}

void grow_once(SnakeModel& snake) {
    const Cell head = snake.head();
    const Cell step = delta_of(snake.direction());
    snake.set_food({head.x + step.x, head.y + step.y});
    snake.advance_to_next_step(64);
}

// Grows the snake along an L-shaped path so the captured body is not a straight line.
void grow_to(SnakeModel& snake, int target_length) {
    struct Step {
        Direction direction;
        int moves;
    };
    const Step path[] = {{Direction::Right, 3}, {Direction::Down, 2}, {Direction::Left, 3},
                         {Direction::Right, 3}, {Direction::Up, 2}};

    for (const Step& leg : path) {
        if (static_cast<int>(snake.length()) >= target_length) {
            return;
        }
        snake.turn(leg.direction);
        for (int step = 0; step < leg.moves && static_cast<int>(snake.length()) < target_length; ++step) {
            grow_once(snake);
        }
    }
}

char absent_letter(const HangmanModel& game) {
    for (char candidate = 'a'; candidate <= 'z'; ++candidate) {
        if (game.secret().find(candidate) == std::string::npos) {
            return candidate;
        }
    }
    return 'q';
}

std::string repeat_absent(const HangmanModel& game, int count) {
    std::string letters;
    for (char candidate = 'a'; candidate <= 'z' && static_cast<int>(letters.size()) < count; ++candidate) {
        if (game.secret().find(candidate) == std::string::npos) {
            letters.push_back(candidate);
        }
    }
    return letters;
}

std::string wrong_wordle_guess(const std::string& secret, int offset) {
    static const char* kCandidates[] = {"plums", "dates", "pears", "berry", "melon",
                                        "grape", "lemon", "mango", "apple", "peach"};
    for (const char* candidate : kCandidates) {
        const std::string word(candidate);
        if (word != secret) {
            if (offset <= 0) {
                return word;
            }
            --offset;
        }
    }
    return "zzzzz";
}

class Canvas {
public:
    Canvas() {
        if (!texture_.resize({kWidth, kHeight})) {
            std::cerr << "Failed to create the offscreen render target\n";
        }
    }

    sf::RenderTarget& target() { return texture_; }

    bool save(const std::string& path) {
        texture_.display();
        if (!texture_.getTexture().copyToImage().saveToFile(path)) {
            std::cerr << "Failed to write " << path << "\n";
            return false;
        }
        return true;
    }

private:
    sf::RenderTexture texture_;
};

int write_snake_run(const std::string& path) {
    // A scripted feeding run: the snake follows a serpentine path and the food is
    // placed one cell ahead each time. Everything below is produced by the same
    // model the game uses, so the numbers in the chart are real program output.
    SnakeModel snake = centered_snake(Level::Normal);

    std::ofstream out(path);
    if (!out) {
        std::cerr << "Failed to open " << path << "\n";
        return 1;
    }

    out << "step,direction,score,length,eaten\n";
    out << "0,start," << snake.score() << "," << snake.length() << ",0\n";

    struct Leg {
        Direction direction;
        int moves;
        const char* label;
    };
    const Leg legs[] = {{Direction::Right, 4, "right"}, {Direction::Down, 1, "down"},
                        {Direction::Left, 4, "left"},   {Direction::Down, 1, "down"},
                        {Direction::Right, 4, "right"},  {Direction::Down, 1, "down"},
                        {Direction::Left, 4, "left"}};

    int step = 0;
    for (const Leg& leg : legs) {
        if (!snake.turn(leg.direction)) {
            continue;
        }
        for (int move = 0; move < leg.moves; ++move) {
            grow_once(snake);
            if (!snake.alive()) {
                std::cerr << "Scripted run ended early at step " << step << "\n";
                return 1;
            }
            ++step;
            out << step << "," << leg.label << "," << snake.score() << "," << snake.length() << ","
                << snake.eaten() << "\n";
        }
    }

    return 0;
}

int write_wordle_matrix(const std::string& path) {
    WordleModel game(2327u);
    const std::string secret = game.secret();

    // Four guesses that are deliberately not the answer, then the winning guess.
    std::vector<std::string> guesses;
    for (const char* candidate : {"crane", "melon", "berry", "apple", "grape", "lemon", "peach"}) {
        if (guesses.size() < 4 && std::string(candidate) != secret) {
            guesses.emplace_back(candidate);
        }
    }
    guesses.push_back(secret);

    std::ofstream out(path);
    if (!out) {
        std::cerr << "Failed to open " << path << "\n";
        return 1;
    }

    out << "{\n  \"secret\": \"" << secret << "\",\n  \"guesses\": [\n";
    for (std::size_t index = 0; index < guesses.size(); ++index) {
        const std::vector<gameboy::TileState> states = game.evaluate_guess(guesses[index]);
        out << "    {\"guess\": \"" << guesses[index] << "\", \"tiles\": [";
        for (std::size_t tile = 0; tile < states.size(); ++tile) {
            out << "\"" << gameboy::tile_state_name(states[tile]) << "\"";
            if (tile + 1 < states.size()) {
                out << ", ";
            }
        }
        out << "]}";
        if (index + 1 < guesses.size()) {
            out << ",";
        }
        out << "\n";
    }
    out << "  ]\n}\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string directory = argc > 1 ? argv[1] : "data/captures";

    Renderer renderer;
    if (!renderer.load_font()) {
        std::cerr << "No usable font found; cannot render captures\n";
        return 1;
    }

    Canvas canvas;
    int written = 0;

    auto render_and_save = [&](const std::string& name, const std::function<void(sf::RenderTarget&)>& draw) {
        draw(canvas.target());
        if (canvas.save(directory + "/" + name)) {
            ++written;
        }
    };

    // ---- Hub screens -------------------------------------------------------
    render_and_save("01_menu.png", [&](sf::RenderTarget& t) { renderer.draw_menu(t, 0); });
    render_and_save("02_instructions.png", [&](sf::RenderTarget& t) { renderer.draw_instructions(t); });
    render_and_save("03_game_select.png", [&](sf::RenderTarget& t) { renderer.draw_game_select(t, 1); });

    // ---- Snake -------------------------------------------------------------
    SnakeModel snake = centered_snake(Level::Normal);
    render_and_save("04_snake_levels.png",
                    [&](sf::RenderTarget& t) { renderer.draw_snake(t, snake, SnakePhase::LevelSelect, 1); });

    SnakeModel playing = centered_snake(Level::Normal);
    const Cell start = playing.head();
    playing.set_food({start.x + 5, start.y + 2});
    render_and_save("05_snake_playing.png",
                    [&](sf::RenderTarget& t) { renderer.draw_snake(t, playing, SnakePhase::Playing, 1); });

    SnakeModel grown = centered_snake(Level::Normal);
    grow_to(grown, 9);
    grown.set_food({grown.head().x + 3, grown.head().y - 2});
    render_and_save("06_snake_grown.png",
                    [&](sf::RenderTarget& t) { renderer.draw_snake(t, grown, SnakePhase::Playing, 1); });

    render_and_save("07_snake_paused.png",
                    [&](sf::RenderTarget& t) { renderer.draw_snake(t, grown, SnakePhase::Paused, 1); });

    SnakeModel dead = centered_snake(Level::Hard);
    dead.turn(Direction::Right);
    while (dead.alive()) {
        if (dead.advance_to_next_step(64) == StepResult::Waiting) {
            break;
        }
    }
    render_and_save("08_snake_gameover.png",
                    [&](sf::RenderTarget& t) { renderer.draw_snake(t, dead, SnakePhase::GameOver, 1); });

    // ---- Hangman -----------------------------------------------------------
    HangmanModel hangman(HangmanCategory::General, 2202u);
    render_and_save("09_hangman_categories.png", [&](sf::RenderTarget& t) {
        renderer.draw_hangman(t, hangman, HangmanPhase::CategorySelect, 2);
    });

    HangmanModel early(HangmanCategory::General, 2202u);
    early.guess(early.secret().front());
    early.guess(absent_letter(early));
    render_and_save("10_hangman_playing.png", [&](sf::RenderTarget& t) {
        renderer.draw_hangman(t, early, HangmanPhase::Playing, 2);
    });

    HangmanModel gallows(HangmanCategory::General, 2202u);
    for (char letter : repeat_absent(gallows, 4)) {
        gallows.guess(letter);
    }
    render_and_save("11_hangman_gallows.png", [&](sf::RenderTarget& t) {
        renderer.draw_hangman(t, gallows, HangmanPhase::Playing, 2);
    });

    HangmanModel solved(HangmanCategory::General, 2202u);
    for (char letter : solved.secret()) {
        solved.guess(letter);
    }
    render_and_save("12_hangman_won.png", [&](sf::RenderTarget& t) {
        renderer.draw_hangman(t, solved, HangmanPhase::Result, 2);
    });

    HangmanModel beaten(HangmanCategory::General, 2202u);
    for (char letter : repeat_absent(beaten, 6)) {
        beaten.guess(letter);
    }
    render_and_save("13_hangman_lost.png", [&](sf::RenderTarget& t) {
        renderer.draw_hangman(t, beaten, HangmanPhase::Result, 2);
    });

    // ---- Wordle ------------------------------------------------------------
    WordleModel wordle_start(2327u);
    render_and_save("14_wordle_start.png",
                    [&](sf::RenderTarget& t) { renderer.draw_wordle(t, wordle_start); });

    WordleModel wordle_progress(2327u);
    auto submit_word = [](WordleModel& model, const std::string& word) {
        for (char letter : word) {
            model.type_letter(letter);
        }
        model.submit();
    };
    submit_word(wordle_progress, wrong_wordle_guess(wordle_progress.secret(), 0));
    submit_word(wordle_progress, wrong_wordle_guess(wordle_progress.secret(), 2));
    for (char letter : wordle_progress.secret().substr(0, 3)) {
        wordle_progress.type_letter(letter);
    }
    render_and_save("15_wordle_progress.png",
                    [&](sf::RenderTarget& t) { renderer.draw_wordle(t, wordle_progress); });

    WordleModel wordle_won(2327u);
    for (char letter : wordle_won.secret()) {
        wordle_won.type_letter(letter);
    }
    wordle_won.submit();
    render_and_save("16_wordle_won.png", [&](sf::RenderTarget& t) { renderer.draw_wordle(t, wordle_won); });

    WordleModel wordle_lost(2327u);
    for (int attempt = 0; attempt < WordleModel::kRows; ++attempt) {
        for (char letter : wrong_wordle_guess(wordle_lost.secret(), attempt)) {
            wordle_lost.type_letter(letter);
        }
        wordle_lost.submit();
    }
    render_and_save("17_wordle_lost.png",
                    [&](sf::RenderTarget& t) { renderer.draw_wordle(t, wordle_lost); });

    // ---- Records ----------------------------------------------------------
    // Written first, then read back through load_records, so the captured screen
    // shows what the game would show for that file rather than hand-built state.
    const std::string records_path = directory + "/records.txt";
    gameboy::Records sample;
    sample.snake_best = 190;
    sample.hangman_solved = 3;
    sample.wordle_solved = 2;
    if (!gameboy::save_records(records_path, sample)) {
        std::cerr << "Failed to open " << records_path << "\n";
        return 1;
    }
    gameboy::Records records;
    gameboy::load_records(records_path, records);
    render_and_save("18_records.png",
                    [&](sf::RenderTarget& t) { renderer.draw_records(t, records); });

    // ---- Data behind the figures ------------------------------------------
    if (write_snake_run(directory + "/snake_run.csv") != 0) {
        return 1;
    }
    if (write_wordle_matrix(directory + "/wordle_matrix.json") != 0) {
        return 1;
    }

    std::cout << "Captured " << written << " frames into " << directory << "\n";
    std::cout << "Font used: " << renderer.font_path() << "\n";
    return written == 18 ? 0 : 1;
}
