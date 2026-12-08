#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "core/hangman_model.hpp"
#include "core/snake_model.hpp"
#include "core/wordle_model.hpp"
#include "ui/renderer.hpp"

namespace gameboy::ui {

class App {
public:
    App();

    bool load_font(const std::string& explicit_path = "");
    const std::string& font_path() const { return renderer_.font_path(); }

    // Opens the window and runs until it is closed. Returns a process exit code.
    int run();

private:
    void handle_event(const sf::Event& event, sf::RenderWindow& window);
    void toggle_fullscreen(sf::RenderWindow& window);
    void update();
    void click(int x, int y);
    void press_key(sf::Keyboard::Key key);
    void type_character(char32_t unicode);

    void persist_records();
    void start_selected_game();
    void return_to_game_select();
    void back_to_menu();
    void open_snake_level(int level_index);
    void open_hangman_category(int category_index);

    Renderer renderer_;
    UiState state_;
    SnakeModel snake_;
    HangmanModel hangman_;
    WordleModel wordle_;
    float notice_timer_ = 0.f;
    bool quit_requested_ = false;
    bool fullscreen_ = false;
    sf::Vector2u windowed_size_{static_cast<unsigned>(kWindowWidth), static_cast<unsigned>(kWindowHeight)};
    sf::Vector2i windowed_position_{200, 80};
    std::string records_path_ = kRecordsFileName;
};

}  // namespace gameboy::ui
