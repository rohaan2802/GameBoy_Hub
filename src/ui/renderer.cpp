#include "ui/renderer.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

namespace gameboy::ui {
namespace {

constexpr float kHeaderHeight = 40.f;

void fill_rect(sf::RenderTarget& target, float x, float y, float width, float height, sf::Color color) {
    sf::RectangleShape shape({width, height});
    shape.setPosition({x, y});
    shape.setFillColor(color);
    target.draw(shape);
}

void stroke_rect(sf::RenderTarget& target, float x, float y, float width, float height, sf::Color fill,
                 sf::Color border, float thickness) {
    sf::RectangleShape shape({width, height});
    shape.setPosition({x, y});
    shape.setFillColor(fill);
    shape.setOutlineThickness(thickness);
    shape.setOutlineColor(border);
    target.draw(shape);
}

void draw_disc(sf::RenderTarget& target, float center_x, float center_y, float radius, sf::Color color) {
    sf::CircleShape circle(radius);
    circle.setFillColor(color);
    circle.setOrigin({radius, radius});
    circle.setPosition({center_x, center_y});
    target.draw(circle);
}

// Rounded plate: a rectangle with a lighter top edge, used for buttons and tiles.
void draw_plate(sf::RenderTarget& target, float x, float y, float width, float height, sf::Color fill,
                sf::Color edge, float edge_thickness) {
    stroke_rect(target, x, y, width, height, fill, edge, edge_thickness);
    fill_rect(target, x + edge_thickness, y + edge_thickness, width - 2 * edge_thickness, 3.f,
              sf::Color(edge.r, edge.g, edge.b, 90));
}

std::string pad_score(int score) {
    std::string digits = std::to_string(score);
    while (digits.size() < 4) {
        digits.insert(digits.begin(), '0');
    }
    return digits;
}

}  // namespace

Level level_from_index(int index) {
    switch (index) {
        case 0:
            return Level::Easy;
        case 2:
            return Level::Hard;
        case 1:
        default:
            return Level::Normal;
    }
}

const char* level_index_label(int index) {
    switch (index) {
        case 0:
            return "Level 1";
        case 2:
            return "Level 3";
        case 1:
        default:
            return "Level 2";
    }
}

Renderer::Renderer() = default;

bool Renderer::load_font(const std::string& explicit_path) {
    std::vector<std::string> candidates;
    if (!explicit_path.empty()) {
        candidates.push_back(explicit_path);
    }

    candidates.push_back("assets/fonts/GameBoySans.ttf");
    candidates.push_back("../assets/fonts/GameBoySans.ttf");
    candidates.push_back("C:/Windows/Fonts/arialbd.ttf");
    candidates.push_back("C:/Windows/Fonts/segoeuib.ttf");
    candidates.push_back("C:/Windows/Fonts/arial.ttf");
    candidates.push_back("/System/Library/Fonts/Supplemental/Arial Bold.ttf");
    candidates.push_back("/System/Library/Fonts/Helvetica.ttc");
    candidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
    candidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    for (const std::string& candidate : candidates) {
        // Probe first: SFML prints a warning to stderr for every missing path.
        const std::ifstream probe(candidate, std::ios::binary);
        if (!probe) {
            continue;
        }
        if (font_.openFromFile(candidate)) {
            font_path_ = candidate;
            font_ok_ = true;
            return true;
        }
    }

    font_ok_ = false;
    font_path_.clear();
    return false;
}

sf::Text Renderer::make_text(const std::string& value, unsigned size, sf::Color color) const {
    sf::Text text(font_, value, size);
    text.setFillColor(color);
    return text;
}

void Renderer::text_at(sf::RenderTarget& target, const std::string& value, unsigned size, float x, float y,
                       sf::Color color) const {
    if (!font_ok_) {
        return;
    }
    sf::Text text = make_text(value, size, color);
    text.setPosition({x, y});
    target.draw(text);
}

void Renderer::text_centered(sf::RenderTarget& target, const std::string& value, unsigned size, float center_x,
                             float y, sf::Color color) const {
    if (!font_ok_) {
        return;
    }
    sf::Text text = make_text(value, size, color);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setPosition({center_x - bounds.size.x / 2.f - bounds.position.x, y});
    target.draw(text);
}

void Renderer::text_right(sf::RenderTarget& target, const std::string& value, unsigned size, float right_x,
                          float y, sf::Color color) const {
    if (!font_ok_) {
        return;
    }
    sf::Text text = make_text(value, size, color);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setPosition({right_x - bounds.size.x - bounds.position.x, y});
    target.draw(text);
}

void Renderer::draw_header(sf::RenderTarget& target, const std::string& title, const std::string& right,
                           float right_margin) const {
    fill_rect(target, 0, 0, kWindowWidth, kHeaderHeight, Theme::shell);
    fill_rect(target, 0, kHeaderHeight - 4, kWindowWidth, 4, Theme::shell_shadow);
    text_at(target, title, kBodySize, 16, 6, Theme::ink);
    if (!right.empty()) {
        text_right(target, right, kSmallSize, kWindowWidth - 16 - right_margin, 11, Theme::ink);
    }
}

void Renderer::draw_menu_chip(sf::RenderTarget& target) const {
    draw_plate(target, layout::kMenuChipX, layout::kMenuChipY, layout::kMenuChipWidth,
               layout::kMenuChipHeight, Theme::screen_deep, Theme::leaf, 2.f);
    text_centered(target, "MENU", kTinySize, layout::kMenuChipX + layout::kMenuChipWidth / 2.f,
                  layout::kMenuChipY + 5.f, Theme::cream);
}

void Renderer::draw_button(sf::RenderTarget& target, float x, float y, float width, float height,
                           const std::string& label, bool highlighted) const {
    const sf::Color fill = highlighted ? Theme::leaf : Theme::screen_deep;
    const sf::Color edge = highlighted ? Theme::cream : Theme::leaf;
    draw_plate(target, x, y, width, height, fill, edge, 3.f);
    text_centered(target, label, kBodySize, x + width / 2.f, y + (height - 28.f) / 2.f,
                  highlighted ? Theme::ink : Theme::cream);
}

void Renderer::draw_overlay(sf::RenderTarget& target) const {
    fill_rect(target, 0, kHeaderHeight, kWindowWidth, kWindowHeight - kHeaderHeight,
              sf::Color(18, 22, 12, 214));
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------
void Renderer::draw_menu(sf::RenderTarget& target, int highlight) const {
    target.clear(Theme::shell);
    fill_rect(target, 24, 24, kWindowWidth - 48, 6, Theme::shell_shadow);

    text_centered(target, "GAMEBOY", kTitleSize, kWindowWidth / 2.f, 40, Theme::cream);
    text_centered(target, "Snake  -  Hangman  -  Wordle", kBodySize, kWindowWidth / 2.f, 150, Theme::ink);

    static const char* kMenuLabels[] = {"Play", "Records", "Instructions", "Quit"};
    for (int index = 0; index < layout::kMenuButtonCount; ++index) {
        draw_button(target, layout::kMenuButtonX, layout::kMenuButtonTop + index * layout::kMenuButtonGap,
                    layout::kMenuButtonWidth, layout::kMenuButtonHeight, kMenuLabels[index],
                    index == highlight);
    }

    text_centered(target, "Three classics in one 960x640 window", kSmallSize, kWindowWidth / 2.f, 520,
                  Theme::ink);
    text_centered(target, "Mouse or W/S + Enter.     F11 - full screen.     Esc - quit", kTinySize,
                  kWindowWidth / 2.f, 552, Theme::ink);
    text_centered(target, "22I-2327  -  Mohammad Rohaan", kTinySize, kWindowWidth / 2.f, 584, Theme::ink);
}

// ---------------------------------------------------------------------------
// Instructions
// ---------------------------------------------------------------------------
void Renderer::draw_instructions(sf::RenderTarget& target) const {
    target.clear(Theme::shell);
    stroke_rect(target, 60, 30, kWindowWidth - 120, 520, Theme::screen, Theme::screen_deep, 4.f);

    text_centered(target, "How to play", kHeadingSize, kWindowWidth / 2.f, 52, Theme::cream);

    const std::array<std::pair<const char*, const char*>, 3> kBlocks = {{
        {"SNAKE", "Pick a level, steer with W A S D, eat to grow. P pauses, walls and your own tail end the run."},
        {"HANGMAN", "Choose a category, then type letters. Six wrong guesses loses. Hint reveals one letter."},
        {"WORDLE", "Type five letters and press Enter. Green is exact, yellow is elsewhere, grey is absent."},
    }};

    float y = 120;
    for (const auto& block : kBlocks) {
        text_at(target, block.first, kBodySize, 100, y, Theme::leaf_bright);
        text_at(target, block.second, kSmallSize, 100, y + 32, Theme::cream);
        y += 108;
    }

    text_centered(target, "Click or Esc - main menu.     F11 - full screen", kSmallSize, kWindowWidth / 2.f, 570,
                  Theme::ink);
}

// ---------------------------------------------------------------------------
// Records
// ---------------------------------------------------------------------------
void Renderer::draw_records(sf::RenderTarget& target, const Records& records) const {
    target.clear(Theme::shell);
    draw_header(target, "GameBoy", "Esc - main menu");
    fill_rect(target, 0, kHeaderHeight, kWindowWidth, kWindowHeight - kHeaderHeight, Theme::screen);
    text_centered(target, "Records", kHeadingSize, kWindowWidth / 2.f, 64, Theme::cream);

    stroke_rect(target, 120, 118, kWindowWidth - 240, 332, Theme::screen_deep, Theme::grid_line, 3.f);

    struct Row {
        const char* label;
        const char* note;
        std::string value;
    };
    const std::array<Row, 3> rows = {{
        {"SNAKE", "best score", pad_score(records.snake_best)},
        {"HANGMAN", "words solved", std::to_string(records.hangman_solved)},
        {"WORDLE", "words solved", std::to_string(records.wordle_solved)},
    }};

    float y = 146;
    for (const Row& row : rows) {
        text_at(target, row.label, kBodySize, 160, y + 8, Theme::leaf_bright);
        text_at(target, row.note, kSmallSize, 160, y + 42, Theme::muted);
        text_right(target, row.value, kHeadingSize, kWindowWidth - 160, y + 10, Theme::cream);
        fill_rect(target, 160, y + 82, kWindowWidth - 320, 1, Theme::grid_line);
        y += 100;
    }

    text_centered(target, "Saved in gameboy_scores.txt next to the executable", kSmallSize, kWindowWidth / 2.f,
                  486, Theme::cream);
    text_centered(target, "Delete that file to reset every record", kTinySize, kWindowWidth / 2.f, 516,
                  Theme::muted);
    text_centered(target, "Click or Esc - main menu.  F11 - full screen", kTinySize, kWindowWidth / 2.f, 566,
                  Theme::muted);
}

// ---------------------------------------------------------------------------
// Game select
// ---------------------------------------------------------------------------
void Renderer::draw_game_select(sf::RenderTarget& target, int highlight) const {
    target.clear(Theme::shell);
    draw_header(target, "GameBoy", "Esc - main menu");

    fill_rect(target, 0, kHeaderHeight, kWindowWidth, kWindowHeight - kHeaderHeight, Theme::screen);
    text_centered(target, "Choose a game", kHeadingSize, kWindowWidth / 2.f, 66, Theme::cream);

    struct Card {
        const char* title;
        const char* tagline;
    };
    static const Card kCards[] = {
        {"HANGMAN", "Guess the word"},
        {"SNAKE", "Eat, grow, survive"},
        {"WORDLE", "Five letters, five tries"},
    };

    for (int index = 0; index < 3; ++index) {
        const float x = 60.f + index * 300.f;
        const float width = 260.f;
        const bool active = index == highlight;
        draw_plate(target, x, 150, width, 340, active ? Theme::leaf : Theme::screen_deep,
                   active ? Theme::cream : Theme::grid_line, 3.f);

        text_centered(target, kCards[index].title, kBodySize, x + width / 2.f, 190,
                      active ? Theme::ink : Theme::cream);
        text_centered(target, kCards[index].tagline, kSmallSize, x + width / 2.f, 230,
                      active ? Theme::ink : Theme::muted);

        const float cx = x + width / 2.f;
        const float art_y = 330;

        if (index == 0) {  // gallows
            fill_rect(target, cx - 60, art_y + 54, 120, 8, Theme::cream);
            fill_rect(target, cx - 20, art_y - 60, 8, 114, Theme::cream);
            fill_rect(target, cx - 20, art_y - 60, 62, 8, Theme::cream);
            draw_disc(target, cx + 58, art_y - 30, 22, Theme::cream);
        } else if (index == 1) {  // snake body
            const sf::Color body = active ? Theme::screen_deep : Theme::leaf;
            const sf::Color head = active ? Theme::ink : Theme::leaf_bright;
            for (int segment = 0; segment < 5; ++segment) {
                const float sx = cx - 70 + segment * 28.f;
                const float sy = art_y + (segment % 2 == 0 ? 0.f : 22.f);
                fill_rect(target, sx, sy, 24, 24, segment == 4 ? head : body);
            }
            draw_disc(target, cx + 62, art_y + 10, 11, Theme::cherry);
        } else {  // wordle tiles
            for (int row = 0; row < 2; ++row) {
                for (int column = 0; column < 3; ++column) {
                    const sf::Color color =
                        (row == 0 && column == 0) ? Theme::correct
                        : (row == 0 && column == 1) ? Theme::present
                                                    : Theme::tile_empty;
                    fill_rect(target, cx - 62 + column * 44, art_y + row * 44, 38, 38, color);
                }
            }
        }
    }

    text_centered(target, "Press 1, 2 or 3 to start.   Esc - main menu", kSmallSize, kWindowWidth / 2.f, 540,
                  Theme::muted);
}

// ---------------------------------------------------------------------------
// Snake
// ---------------------------------------------------------------------------
void Renderer::draw_snake(sf::RenderTarget& target, const SnakeModel& snake, SnakePhase phase,
                          int level_highlight) const {
    target.clear(Theme::shell);
    draw_header(target, "SNAKE",
                std::string("Score ") + pad_score(snake.score()) + "   Length " +
                    std::to_string(snake.length()),
                layout::kMenuChipWidth + 14.f);
    draw_menu_chip(target);

    fill_rect(target, 0, kBoardOriginY, kBoardWidth, kBoardHeight, Theme::screen);

    // Grid
    for (int column = 1; column < kBoardColumns; ++column) {
        fill_rect(target, column * kCellSize, kBoardOriginY, 1, kBoardHeight, Theme::grid_line);
    }
    for (int row = 1; row < kBoardRows; ++row) {
        fill_rect(target, 0, kBoardOriginY + row * kCellSize, kBoardWidth, 1, Theme::grid_line);
    }

    // Border
    stroke_rect(target, 0, kBoardOriginY, kBoardWidth, kBoardHeight, sf::Color::Transparent, Theme::screen_deep,
                4.f);

    // Food
    if (snake.has_food()) {
        const float fx = snake.food().x * kCellSize + kCellSize / 2.f;
        const float fy = kBoardOriginY + snake.food().y * kCellSize + kCellSize / 2.f;
        draw_disc(target, fx, fy, 11.f, Theme::cherry);
        fill_rect(target, fx - 2, fy - 16, 4, 8, Theme::leaf_bright);
    }

    // Snake, tail first so the head sits on top
    const std::vector<Cell>& body = snake.body();
    for (std::size_t index = body.size(); index-- > 0;) {
        const Cell& cell = body[index];
        const float px = cell.x * kCellSize;
        const float py = kBoardOriginY + cell.y * kCellSize;
        const bool is_head = index == 0;
        const float inset = is_head ? 1.f : 2.f;
        fill_rect(target, px + inset, py + inset, kCellSize - inset * 2, kCellSize - inset * 2,
                  is_head ? Theme::leaf_bright : Theme::leaf);

        if (is_head) {
            // Two eyes, placed on the leading edge of the head.
            constexpr float kEye = 5.f;
            float ex1 = px + 19, ey1 = py + 8, ex2 = px + 19, ey2 = py + 17;
            switch (snake.direction()) {
                case Direction::Up:
                    ex1 = px + 8; ey1 = py + 6; ex2 = px + 17; ey2 = py + 6;
                    break;
                case Direction::Down:
                    ex1 = px + 8; ey1 = py + 19; ex2 = px + 17; ey2 = py + 19;
                    break;
                case Direction::Left:
                    ex1 = px + 6; ey1 = py + 8; ex2 = px + 6; ey2 = py + 17;
                    break;
                case Direction::Right:
                default:
                    ex1 = px + 19; ey1 = py + 8; ex2 = px + 19; ey2 = py + 17;
                    break;
            }
            fill_rect(target, ex1, ey1, kEye, kEye, Theme::ink);
            fill_rect(target, ex2, ey2, kEye, kEye, Theme::ink);
        }
    }

    if (phase == SnakePhase::LevelSelect) {
        draw_overlay(target);
        text_centered(target, "Choose a level", kHeadingSize, 480, 120, Theme::cream);
        for (int index = 0; index < 3; ++index) {
            const bool active = index == level_highlight;
            draw_button(target, 190, 210 + index * 78, 580, 60,
                        std::string(level_index_label(index)) + "  -  " +
                            (index == 0 ? "slow" : index == 1 ? "steady" : "fast"),
                        active);
        }
        text_centered(target, "Press 1, 2 or 3.   Esc - main menu", kSmallSize, 480, 500, Theme::muted);
        return;
    }

    if (phase == SnakePhase::Paused) {
        draw_overlay(target);
        stroke_rect(target, 280, 170, 400, 300, Theme::screen, Theme::cream, 4.f);
        text_centered(target, "PAUSED", kHeadingSize, 480, 195, Theme::cream);
        draw_button(target, 330, 270, 300, 58, "Resume  [P]", false);
        draw_button(target, 330, 350, 300, 58, "Restart", false);
        text_centered(target, "Esc - main menu", kSmallSize, 480, 430, Theme::muted);
    } else if (phase == SnakePhase::GameOver) {
        draw_overlay(target);
        text_centered(target, "GAME OVER", 88, 480, 190, Theme::cherry);
        text_centered(target, "Score " + pad_score(snake.score()) + "   -   Length " + std::to_string(snake.length()),
                      kBodySize, 480, 320, Theme::cream);
        text_centered(target, "Click to choose another game.   Esc - main menu", kSmallSize, 480, 380,
                      Theme::muted);
    }
}

// ---------------------------------------------------------------------------
// Hangman
// ---------------------------------------------------------------------------
void Renderer::draw_hangman(sf::RenderTarget& target, const HangmanModel& hangman, HangmanPhase phase,
                            int category_highlight) const {
    target.clear(Theme::shell);
    const bool choosing_category = phase == HangmanPhase::CategorySelect;
    draw_header(target, "HANGMAN",
                choosing_category ? std::string("Esc - main menu")
                                  : std::string(category_label(hangman.category())),
                choosing_category ? 0.f : layout::kMenuChipWidth + 14.f);
    if (!choosing_category) {
        draw_menu_chip(target);
    }

    fill_rect(target, 0, kBoardOriginY, kWindowWidth, kWindowHeight - kBoardOriginY, Theme::screen);

    if (phase == HangmanPhase::CategorySelect) {
        text_centered(target, "Select a category", kHeadingSize, kWindowWidth / 2.f, 90, Theme::cream);
        for (int index = 0; index < 3; ++index) {
            const bool active = index == category_highlight;
            const char* label = index == 0 ? "Fruits" : index == 1 ? "Vegetables" : "General words";
            draw_button(target, 300, 200 + index * 84, 360, 62, label, active);
        }
        text_centered(target, "Press 1, 2 or 3.   Esc - main menu", kSmallSize, kWindowWidth / 2.f, 470,
                      Theme::muted);
        return;
    }

    // Word and counters
    text_centered(target, hangman.masked_word(), 46, 300, 70, Theme::cream);
    text_at(target, "Wrong: " + std::to_string(hangman.wrong_guesses()) + " / " +
                        std::to_string(HangmanModel::kMaxWrongGuesses),
            22, 44, 170, Theme::muted);
    text_at(target, "Hints left: " + std::to_string(hangman.hints_left()), 22, 44, 200, Theme::muted);

    // Gallows, same proportions as the original DisplayManager::drawHangman
    const float cx = 620.f;
    const float cy = 330.f;
    fill_rect(target, cx - 100, cy + 210, 180, 8, Theme::cream);
    fill_rect(target, cx - 20, cy - 50, 8, 260, Theme::cream);
    fill_rect(target, cx - 20, cy - 58, 100, 8, Theme::cream);

    const int stage = hangman.gallows_stage();
    if (stage > 0) {
        draw_disc(target, cx + 75, cy - 33, 25, Theme::cream);
    }
    if (stage > 1) {
        fill_rect(target, cx + 67, cy - 30, 10, 120, Theme::cream);
    }
    if (stage > 2) {
        sf::RectangleShape arm({80.f, 10.f});
        arm.setPosition({cx + 10, cy + 35});
        arm.setRotation(sf::degrees(-45));
        arm.setFillColor(Theme::cream);
        target.draw(arm);
    }
    if (stage > 3) {
        sf::RectangleShape arm({80.f, 10.f});
        arm.setPosition({cx + 70, cy - 25});
        arm.setRotation(sf::degrees(45));
        arm.setFillColor(Theme::cream);
        target.draw(arm);
    }
    if (stage > 4) {
        sf::RectangleShape leg({10.f, 80.f});
        leg.setPosition({cx + 68, cy + 90});
        leg.setRotation(sf::degrees(-30));
        leg.setFillColor(Theme::cream);
        target.draw(leg);
    }
    if (stage > 5) {
        sf::RectangleShape leg({10.f, 80.f});
        leg.setPosition({cx + 68, cy + 90});
        leg.setRotation(sf::degrees(30));
        leg.setFillColor(Theme::cream);
        target.draw(leg);
    }

    // Letter status
    const std::string alphabet = "abcdefghijklmnopqrstuvwxyz";
    for (std::size_t index = 0; index < alphabet.size(); ++index) {
        const int column = static_cast<int>(index) % 9;
        const int row = static_cast<int>(index) / 9;
        const float x = 60.f + column * 40.f;
        const float y = 300.f + row * 40.f;
        const char letter = alphabet[index];
        sf::Color fill = Theme::tile_empty;
        if (hangman.letter_revealed(letter)) {
            fill = Theme::correct;
        } else if (hangman.letter_tried(letter)) {
            fill = Theme::absent;
        }
        fill_rect(target, x, y, 32, 32, fill);
        text_centered(target, std::string(1, static_cast<char>(std::toupper(letter))), 18, x + 16, y + 6,
                      Theme::cream);
    }

    draw_button(target, 760, 520, 150, 50, std::string("Hint ") + std::to_string(hangman.hints_left()), false);

    if (phase == HangmanPhase::Result) {
        draw_overlay(target);
        stroke_rect(target, 200, 190, 560, 250, Theme::screen, Theme::cream, 4.f);
        if (hangman.won()) {
            text_centered(target, "SOLVED", kHeadingSize, 480, 215, Theme::correct);
        } else {
            text_centered(target, "OUT OF LIVES", kHeadingSize, 480, 215, Theme::cherry);
        }
        text_centered(target, "The word was " + hangman.secret(), kBodySize, 480, 285, Theme::cream);
        text_centered(target, "R - play again     Esc - main menu", kSmallSize, 480, 350, Theme::muted);
    }
}

// ---------------------------------------------------------------------------
// Wordle
// ---------------------------------------------------------------------------
void Renderer::draw_wordle(sf::RenderTarget& target, const WordleModel& wordle) const {
    target.clear(Theme::shell);
    draw_header(target, "WORDLE",
                "Guess " + std::to_string(wordle.current_row() + (wordle.over() ? 0 : 1)) + " / " +
                    std::to_string(WordleModel::kRows),
                layout::kMenuChipWidth + 14.f);
    draw_menu_chip(target);

    fill_rect(target, 0, kBoardOriginY, kWindowWidth, kWindowHeight - kBoardOriginY, Theme::screen);

    constexpr float kTile = 62.f;
    constexpr float kGap = 8.f;
    const float grid_width = WordleModel::kColumns * kTile + (WordleModel::kColumns - 1) * kGap;
    const float origin_x = (kWindowWidth - grid_width) / 2.f;
    const float origin_y = 62.f;

    for (int row = 0; row < WordleModel::kRows; ++row) {
        const std::vector<TileState> states = wordle.row_states(row);
        const bool active_row = row == wordle.current_row() && !wordle.over();

        for (int column = 0; column < WordleModel::kColumns; ++column) {
            const float x = origin_x + column * (kTile + kGap);
            const float y = origin_y + row * (kTile + kGap);

            char letter = ' ';
            sf::Color fill = Theme::screen_deep;
            sf::Color border = Theme::grid_line;

            if (row < wordle.current_row()) {
                const std::string& guess = wordle.guesses()[static_cast<std::size_t>(row)];
                if (column < static_cast<int>(guess.size())) {
                    letter = static_cast<char>(std::toupper(guess[static_cast<std::size_t>(column)]));
                }
                const TileState state = column < static_cast<int>(states.size())
                                            ? states[static_cast<std::size_t>(column)]
                                            : TileState::Absent;
                fill = state == TileState::Correct   ? Theme::correct
                       : state == TileState::Present ? Theme::present
                                                     : Theme::absent;
                border = fill;
            } else if (active_row && column < static_cast<int>(wordle.current_guess().size())) {
                letter = static_cast<char>(
                    std::toupper(wordle.current_guess()[static_cast<std::size_t>(column)]));
                fill = Theme::screen_deep;
                border = Theme::cream;
            }

            stroke_rect(target, x, y, kTile, kTile, fill, border, 2.f);
            if (letter != ' ') {
                text_centered(target, std::string(1, letter), 30, x + kTile / 2.f, y + 14, Theme::cream);
            }
        }
    }

    // On-screen keyboard
    static const char* kRows[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    for (int row = 0; row < 3; ++row) {
        const std::string keys = kRows[row];
        const float key = 44.f;
        const float gap = 6.f;
        const float width = keys.size() * key + (keys.size() - 1) * gap;
        const float x0 = (kWindowWidth - width) / 2.f;
        const float y = 452.f + row * (key + gap);

        for (std::size_t index = 0; index < keys.size(); ++index) {
            const float x = x0 + index * (key + gap);
            fill_rect(target, x, y, key, key, Theme::tile_empty);
            text_centered(target, std::string(1, keys[index]), 18, x + key / 2.f, y + 12, Theme::cream);
        }
    }

    if (wordle.over()) {
        draw_overlay(target);
        stroke_rect(target, 210, 200, 540, 230, Theme::screen, Theme::cream, 4.f);
        if (wordle.won()) {
            text_centered(target, "SOLVED", kHeadingSize, 480, 222, Theme::correct);
        } else {
            text_centered(target, "NO MORE TRIES", kHeadingSize, 480, 222, Theme::cherry);
        }
        text_centered(target, "The word was " + wordle.secret(), kBodySize, 480, 288, Theme::cream);
        text_centered(target, "R - play again     Esc - main menu", kSmallSize, 480, 350, Theme::muted);
    }
}

void Renderer::draw(sf::RenderTarget& target, const UiState& state, const SnakeModel& snake,
                    const HangmanModel& hangman, const WordleModel& wordle) const {
    switch (state.screen) {
        case Screen::Menu:
            draw_menu(target, state.menu_index);
            break;
        case Screen::Instructions:
            draw_instructions(target);
            break;
        case Screen::Records:
            draw_records(target, state.records);
            break;
        case Screen::GameSelect:
            draw_game_select(target, state.game_index);
            break;
        case Screen::Snake:
            draw_snake(target, snake, state.snake_phase, state.level_index);
            break;
        case Screen::Hangman:
            draw_hangman(target, hangman, state.hangman_phase, state.category_index);
            break;
        case Screen::Wordle:
            draw_wordle(target, wordle);
            break;
    }
}

}  // namespace gameboy::ui
