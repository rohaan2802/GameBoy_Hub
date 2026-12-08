#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "core/hangman_model.hpp"
#include "core/records.hpp"
#include "core/snake_model.hpp"
#include "core/wordle_model.hpp"
#include "ui/theme.hpp"

namespace gameboy::ui {

enum class Screen { Menu, Instructions, Records, GameSelect, Snake, Hangman, Wordle };
enum class SnakePhase { LevelSelect, Playing, Paused, GameOver };
enum class HangmanPhase { CategorySelect, Playing, Result };
enum class WordlePhase { Playing, Result };

struct UiState {
    Screen screen = Screen::Menu;
    SnakePhase snake_phase = SnakePhase::LevelSelect;
    HangmanPhase hangman_phase = HangmanPhase::CategorySelect;
    WordlePhase wordle_phase = WordlePhase::Playing;
    int menu_index = 0;
    int game_index = 0;
    int category_index = 0;
    int level_index = 1;
    std::string notice;
    Records records;
};

// Draws every screen. Rendering is a pure function of the state passed in, which
// lets the headless capture tool render any screen without opening a window.
class Renderer {
public:
    Renderer();

    // Looks for a usable font. Returns false when none of the usual locations
    // has one; the app reports this instead of crashing.
    bool load_font(const std::string& explicit_path = "");
    bool has_font() const { return font_ok_; }
    const std::string& font_path() const { return font_path_; }

    void draw(sf::RenderTarget& target, const UiState& state, const SnakeModel& snake,
              const HangmanModel& hangman, const WordleModel& wordle) const;

    void draw_menu(sf::RenderTarget& target, int highlight = -1) const;
    void draw_instructions(sf::RenderTarget& target) const;
    void draw_records(sf::RenderTarget& target, const Records& records) const;
    void draw_game_select(sf::RenderTarget& target, int highlight) const;
    void draw_snake(sf::RenderTarget& target, const SnakeModel& snake, SnakePhase phase,
                    int level_highlight) const;
    void draw_hangman(sf::RenderTarget& target, const HangmanModel& hangman, HangmanPhase phase,
                      int category_highlight) const;
    void draw_wordle(sf::RenderTarget& target, const WordleModel& wordle) const;

private:
    sf::Text make_text(const std::string& value, unsigned size, sf::Color color) const;
    void text_at(sf::RenderTarget& target, const std::string& value, unsigned size, float x, float y,
                 sf::Color color) const;
    void text_centered(sf::RenderTarget& target, const std::string& value, unsigned size, float center_x,
                       float y, sf::Color color) const;
    void text_right(sf::RenderTarget& target, const std::string& value, unsigned size, float right_x,
                    float y, sf::Color color) const;

    // right_margin keeps the right-hand label clear of the MENU chip.
    void draw_header(sf::RenderTarget& target, const std::string& title, const std::string& right,
                     float right_margin = 0.f) const;
    void draw_menu_chip(sf::RenderTarget& target) const;
    void draw_button(sf::RenderTarget& target, float x, float y, float width, float height,
                     const std::string& label, bool highlighted) const;
    void draw_overlay(sf::RenderTarget& target) const;

    sf::Font font_;
    bool font_ok_ = false;
    std::string font_path_;
};

// Maps a level index (0..2) to the model level and label.
Level level_from_index(int index);
const char* level_index_label(int index);

}  // namespace gameboy::ui
