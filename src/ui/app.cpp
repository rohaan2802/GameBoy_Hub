#include "ui/app.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/theme.hpp"

namespace gameboy::ui {
namespace {

constexpr const char* kTitle = "GameBoy - Snake, Hangman, Wordle";
constexpr unsigned kFrameRate = 60;

// The window is resizable and can go full screen, but every screen is laid out
// in 960x640 pixels. This view keeps that layout and letterboxes it, so the
// game never stretches however the window is sized.
sf::View letterbox_view(sf::Vector2u size) {
    const float width = static_cast<float>(std::max(size.x, 1u));
    const float height = static_cast<float>(std::max(size.y, 1u));
    const float scale = std::min(width / kWindowWidth, height / kWindowHeight);
    const float viewport_width = (kWindowWidth * scale) / width;
    const float viewport_height = (kWindowHeight * scale) / height;

    sf::View view;
    view.setSize({static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)});
    view.setCenter({kWindowWidth / 2.f, kWindowHeight / 2.f});
    view.setViewport({{(1.f - viewport_width) / 2.f, (1.f - viewport_height) / 2.f},
                      {viewport_width, viewport_height}});
    return view;
}

bool inside(float x, float y, float left, float top, float width, float height) {
    return x >= left && x <= left + width && y >= top && y <= top + height;
}

int menu_index_at(float x, float y) {
    for (int index = 0; index < layout::kMenuButtonCount; ++index) {
        const float top = layout::kMenuButtonTop + index * layout::kMenuButtonGap;
        if (inside(x, y, layout::kMenuButtonX, top, layout::kMenuButtonWidth, layout::kMenuButtonHeight)) {
            return index;
        }
    }
    return -1;
}

int card_index_at(float x, float y) {
    for (int index = 0; index < 3; ++index) {
        const float left = layout::kCardLeft + index * layout::kCardGap;
        if (inside(x, y, left, layout::kCardTop, layout::kCardWidth, layout::kCardHeight)) {
            return index;
        }
    }
    return -1;
}

int level_index_at(float x, float y) {
    for (int index = 0; index < 3; ++index) {
        const float top = layout::kLevelButtonTop + index * layout::kLevelButtonGap;
        if (inside(x, y, layout::kLevelButtonX, top, layout::kLevelButtonWidth, layout::kLevelButtonHeight)) {
            return index;
        }
    }
    return -1;
}

int category_index_at(float x, float y) {
    for (int index = 0; index < 3; ++index) {
        const float top = layout::kCategoryButtonTop + index * layout::kCategoryButtonGap;
        if (inside(x, y, layout::kCategoryButtonX, top, layout::kCategoryButtonWidth,
                   layout::kCategoryButtonHeight)) {
            return index;
        }
    }
    return -1;
}

bool hint_button_at(float x, float y) {
    return inside(x, y, layout::kHintButtonX, layout::kHintButtonY, layout::kHintButtonWidth,
                  layout::kHintButtonHeight);
}

bool menu_chip_at(float x, float y) {
    return inside(x, y, layout::kMenuChipX, layout::kMenuChipY, layout::kMenuChipWidth,
                  layout::kMenuChipHeight);
}

// The game opens filling the primary display, so it cannot start half hidden
// behind the console or on another monitor. Windows gets a real maximized
// window (title bar and taskbar still usable); elsewhere it is grown to 94% of
// the display and centred. F11 still switches to true full screen.
void open_maximized(sf::RenderWindow& window) {
#ifdef _WIN32
    ::ShowWindow(static_cast<HWND>(window.getNativeHandle()), SW_MAXIMIZE);
#else
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    const sf::Vector2u size{desktop.x * 94u / 100u, desktop.y * 94u / 100u};
    window.setSize(size);
    window.setPosition({static_cast<int>((desktop.x - size.x) / 2u),
                        static_cast<int>((desktop.y - size.y) / 2u)});
#endif
}

}  // namespace

App::App()
    : snake_(Level::Normal, 20221222u), hangman_(HangmanCategory::Fruits, 22u), wordle_(2327u) {}

bool App::load_font(const std::string& explicit_path) {
    return renderer_.load_font(explicit_path);
}

int App::run() {
    // Best results survive between sessions; a missing file simply starts clean.
    load_records(records_path_, state_.records);

    sf::RenderWindow window(sf::VideoMode({static_cast<unsigned>(kWindowWidth), static_cast<unsigned>(kWindowHeight)}),
                            kTitle, sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
    window.setPosition(windowed_position_);
    // Snake timing is counted in frames, so the frame clock has to be steady.
    // Without a cap the snake speed follows the machine's drawing speed.
    window.setFramerateLimit(kFrameRate);
    window.setView(letterbox_view(window.getSize()));
    open_maximized(window);
    window.requestFocus();

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            handle_event(*event, window);
        }

        if (quit_requested_) {
            window.close();
            continue;
        }

        update();

        window.clear(Theme::shell);
        renderer_.draw(window, state_, snake_, hangman_, wordle_);
        window.display();
    }

    return 0;
}

void App::update() {
    if (state_.screen == Screen::Snake && state_.snake_phase == SnakePhase::Playing) {
        const StepResult result = snake_.update();
        if (result == StepResult::HitWall || result == StepResult::HitSelf) {
            state_.snake_phase = SnakePhase::GameOver;
            note_snake_score(state_.records, snake_.score());
            persist_records();
        }
    }

    if (notice_timer_ > 0.f) {
        notice_timer_ = std::max(0.f, notice_timer_ - 1.f / 60.f);
        if (notice_timer_ == 0.f) {
            state_.notice.clear();
        }
    }
}

void App::persist_records() { save_records(records_path_, state_.records); }

void App::return_to_game_select() {
    state_.screen = Screen::GameSelect;
    state_.snake_phase = SnakePhase::LevelSelect;
    state_.hangman_phase = HangmanPhase::CategorySelect;
    state_.wordle_phase = WordlePhase::Playing;
    state_.notice.clear();
}

void App::back_to_menu() {
    state_.screen = Screen::Menu;
    state_.snake_phase = SnakePhase::LevelSelect;
    state_.hangman_phase = HangmanPhase::CategorySelect;
    state_.wordle_phase = WordlePhase::Playing;
    state_.notice.clear();
}

void App::start_selected_game() {
    switch (state_.game_index) {
        case 0:
            state_.screen = Screen::Hangman;
            state_.hangman_phase = HangmanPhase::CategorySelect;
            break;
        case 2:
            state_.screen = Screen::Wordle;
            state_.wordle_phase = WordlePhase::Playing;
            wordle_.restart(2327u);
            break;
        case 1:
        default:
            state_.screen = Screen::Snake;
            state_.snake_phase = SnakePhase::LevelSelect;
            break;
    }
}

void App::open_snake_level(int level_index) {
    state_.level_index = level_index;
    state_.screen = Screen::Snake;
    state_.snake_phase = SnakePhase::Playing;
    snake_.set_level(level_from_index(level_index), 20221222u + static_cast<std::uint32_t>(level_index));
}

void App::open_hangman_category(int category_index) {
    state_.category_index = category_index;
    const HangmanCategory category = category_index == 0   ? HangmanCategory::Fruits
                                     : category_index == 1 ? HangmanCategory::Vegetables
                                                           : HangmanCategory::General;
    hangman_ = HangmanModel(category, 2200u + static_cast<std::uint32_t>(category_index));
    state_.hangman_phase = HangmanPhase::Playing;
}

void App::click(int x, int y) {
    // The MENU chip in a game header is the mouse way back to the main menu.
    const bool in_game = state_.screen == Screen::Snake || state_.screen == Screen::Hangman ||
                         state_.screen == Screen::Wordle;
    if (in_game && menu_chip_at(static_cast<float>(x), static_cast<float>(y))) {
        back_to_menu();
        return;
    }

    switch (state_.screen) {
        case Screen::Menu: {
            const int index = menu_index_at(static_cast<float>(x), static_cast<float>(y));
            if (index == 0) {
                state_.screen = Screen::GameSelect;
                state_.game_index = 1;
            } else if (index == 1) {
                state_.screen = Screen::Records;
            } else if (index == 2) {
                state_.screen = Screen::Instructions;
            } else if (index == 3) {
                quit_requested_ = true;
            }
            break;
        }

        case Screen::Instructions:
        case Screen::Records:
            state_.screen = Screen::Menu;
            break;

        case Screen::GameSelect: {
            const int index = card_index_at(static_cast<float>(x), static_cast<float>(y));
            if (index >= 0) {
                state_.game_index = index;
                start_selected_game();
            }
            break;
        }

        case Screen::Snake:
            if (state_.snake_phase == SnakePhase::LevelSelect) {
                const int index = level_index_at(static_cast<float>(x), static_cast<float>(y));
                if (index >= 0) {
                    open_snake_level(index);
                }
            } else if (state_.snake_phase == SnakePhase::Paused) {
                if (inside(static_cast<float>(x), static_cast<float>(y), layout::kPauseButtonX,
                           layout::kPauseResumeY, layout::kPauseButtonWidth, layout::kPauseButtonHeight)) {
                    state_.snake_phase = SnakePhase::Playing;
                } else if (inside(static_cast<float>(x), static_cast<float>(y), layout::kPauseButtonX,
                                  layout::kPauseRestartY, layout::kPauseButtonWidth,
                                  layout::kPauseButtonHeight)) {
                    snake_.restart();
                    state_.snake_phase = SnakePhase::Playing;
                }
            } else if (state_.snake_phase == SnakePhase::GameOver) {
                return_to_game_select();
            }
            break;

        case Screen::Hangman:
            if (state_.hangman_phase == HangmanPhase::CategorySelect) {
                const int index = category_index_at(static_cast<float>(x), static_cast<float>(y));
                if (index >= 0) {
                    open_hangman_category(index);
                }
            } else if (state_.hangman_phase == HangmanPhase::Playing) {
                if (hint_button_at(static_cast<float>(x), static_cast<float>(y))) {
                    if (!hangman_.reveal_hint()) {
                        state_.notice = "No hints left";
                        notice_timer_ = 1.5f;
                    }
                }
            }
            break;

        case Screen::Wordle:
            break;
    }
}

void App::press_key(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Escape) {
        // Esc steps back one screen, so a game never traps the player, and only
        // the main menu closes the window (there Quit and the title bar X do
        // the same).
        if (state_.screen == Screen::Menu) {
            quit_requested_ = true;
        } else {
            back_to_menu();
        }
        return;
    }

    switch (state_.screen) {
        case Screen::Menu: {
            constexpr int kCount = layout::kMenuButtonCount;
            if (key == sf::Keyboard::Key::Up) {
                state_.menu_index = (state_.menu_index + kCount - 1) % kCount;
            } else if (key == sf::Keyboard::Key::Down) {
                state_.menu_index = (state_.menu_index + 1) % kCount;
            } else if (key == sf::Keyboard::Key::Enter || key == sf::Keyboard::Key::Space) {
                if (state_.menu_index == 0) {
                    state_.screen = Screen::GameSelect;
                } else if (state_.menu_index == 1) {
                    state_.screen = Screen::Records;
                } else if (state_.menu_index == 2) {
                    state_.screen = Screen::Instructions;
                } else {
                    quit_requested_ = true;
                }
            }
            break;
        }

        case Screen::Instructions:
        case Screen::Records:
            state_.screen = Screen::Menu;
            break;

        case Screen::GameSelect:
            if (key == sf::Keyboard::Key::Num1) {
                state_.game_index = 0;
                start_selected_game();
            } else if (key == sf::Keyboard::Key::Num2) {
                state_.game_index = 1;
                start_selected_game();
            } else if (key == sf::Keyboard::Key::Num3) {
                state_.game_index = 2;
                start_selected_game();
            } else if (key == sf::Keyboard::Key::Left) {
                state_.game_index = (state_.game_index + 2) % 3;
            } else if (key == sf::Keyboard::Key::Right) {
                state_.game_index = (state_.game_index + 1) % 3;
            } else if (key == sf::Keyboard::Key::Enter) {
                start_selected_game();
            }
            break;

        case Screen::Snake:
            if (state_.snake_phase == SnakePhase::LevelSelect) {
                if (key == sf::Keyboard::Key::Num1) {
                    open_snake_level(0);
                } else if (key == sf::Keyboard::Key::Num2) {
                    open_snake_level(1);
                } else if (key == sf::Keyboard::Key::Num3) {
                    open_snake_level(2);
                }
            } else if (state_.snake_phase == SnakePhase::Playing) {
                if (key == sf::Keyboard::Key::W || key == sf::Keyboard::Key::Up) {
                    snake_.turn(Direction::Up);
                } else if (key == sf::Keyboard::Key::S || key == sf::Keyboard::Key::Down) {
                    snake_.turn(Direction::Down);
                } else if (key == sf::Keyboard::Key::A || key == sf::Keyboard::Key::Left) {
                    snake_.turn(Direction::Left);
                } else if (key == sf::Keyboard::Key::D || key == sf::Keyboard::Key::Right) {
                    snake_.turn(Direction::Right);
                } else if (key == sf::Keyboard::Key::P) {
                    state_.snake_phase = SnakePhase::Paused;
                }
            } else if (state_.snake_phase == SnakePhase::Paused) {
                if (key == sf::Keyboard::Key::P || key == sf::Keyboard::Key::Enter) {
                    state_.snake_phase = SnakePhase::Playing;
                } else if (key == sf::Keyboard::Key::R) {
                    snake_.restart();
                    state_.snake_phase = SnakePhase::Playing;
                }
            } else if (state_.snake_phase == SnakePhase::GameOver) {
                if (key == sf::Keyboard::Key::R) {
                    snake_.restart();
                    state_.snake_phase = SnakePhase::Playing;
                } else if (key == sf::Keyboard::Key::Enter) {
                    return_to_game_select();
                }
            }
            break;

        case Screen::Hangman:
            if (state_.hangman_phase == HangmanPhase::CategorySelect) {
                if (key == sf::Keyboard::Key::Num1) {
                    open_hangman_category(0);
                } else if (key == sf::Keyboard::Key::Num2) {
                    open_hangman_category(1);
                } else if (key == sf::Keyboard::Key::Num3) {
                    open_hangman_category(2);
                }
            } else if (state_.hangman_phase == HangmanPhase::Result) {
                if (key == sf::Keyboard::Key::R) {
                    hangman_.restart(2299u);
                    state_.hangman_phase = HangmanPhase::Playing;
                }
            }
            break;

        case Screen::Wordle:
            if (key == sf::Keyboard::Key::Backspace) {
                wordle_.backspace();
            } else if (key == sf::Keyboard::Key::Enter) {
                wordle_.submit();
                if (wordle_.over()) {
                    state_.wordle_phase = WordlePhase::Result;
                    if (wordle_.won()) {
                        ++state_.records.wordle_solved;
                        persist_records();
                    }
                }
            } else if (key == sf::Keyboard::Key::R && wordle_.over()) {
                wordle_.restart(2327u);
                state_.wordle_phase = WordlePhase::Playing;
            }
            break;
    }
}

void App::type_character(char32_t unicode) {
    if (state_.screen != Screen::Hangman && state_.screen != Screen::Wordle) {
        return;
    }
    if (unicode > 127) {
        return;
    }

    const char letter = static_cast<char>(unicode);

    if (state_.screen == Screen::Wordle) {
        if (wordle_.over()) {
            return;
        }
        wordle_.type_letter(letter);
        return;
    }

    if (state_.hangman_phase != HangmanPhase::Playing) {
        return;
    }

    const GuessOutcome outcome = hangman_.guess(letter);
    if (outcome == GuessOutcome::Wrong) {
        state_.notice = "Not in the word";
        notice_timer_ = 1.2f;
    } else if (outcome == GuessOutcome::Repeated) {
        state_.notice = "Already tried";
        notice_timer_ = 1.2f;
    } else if (outcome == GuessOutcome::Correct) {
        state_.notice = "Good guess";
        notice_timer_ = 1.2f;
    }

    if (hangman_.over()) {
        state_.hangman_phase = HangmanPhase::Result;
        if (hangman_.won()) {
            ++state_.records.hangman_solved;
            persist_records();
        }
    }
}

void App::toggle_fullscreen(sf::RenderWindow& window) {
    // F11 flips between the maximized window and borderless full screen. The
    // letterbox view keeps the playfield's 3:2 shape in both.
    fullscreen_ = !fullscreen_;
    if (fullscreen_) {
        windowed_size_ = window.getSize();
        windowed_position_ = window.getPosition();
        window.create(sf::VideoMode::getDesktopMode(), kTitle, sf::Style::Default, sf::State::Fullscreen);
    } else {
        window.create(sf::VideoMode(windowed_size_), kTitle,
                      sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
        window.setPosition(windowed_position_);
        open_maximized(window);
    }
    window.setFramerateLimit(kFrameRate);
    window.setView(letterbox_view(window.getSize()));
}

void App::handle_event(const sf::Event& event, sf::RenderWindow& window) {
    if (event.is<sf::Event::Closed>()) {
        window.close();
        return;
    }

    if (const auto* resized = event.getIf<sf::Event::Resized>()) {
        window.setView(letterbox_view(resized->size));
        return;
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::F11) {
            toggle_fullscreen(window);
            return;
        }
        press_key(key->code);
        return;
    }

    if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        type_character(text->unicode);
        return;
    }

    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouse->button == sf::Mouse::Button::Left) {
            // Window pixels -> layout pixels, so clicks still land on the right
            // button in a resized or full screen window.
            const sf::Vector2f point = window.mapPixelToCoords(mouse->position, window.getView());
            click(static_cast<int>(std::lround(point.x)), static_cast<int>(std::lround(point.y)));
        }
        return;
    }

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f point = window.mapPixelToCoords(moved->position, window.getView());
        const float mx = point.x;
        const float my = point.y;
        if (state_.screen == Screen::GameSelect) {
            const int index = card_index_at(mx, my);
            if (index >= 0) {
                state_.game_index = index;
            }
        } else if (state_.screen == Screen::Menu) {
            const int index = menu_index_at(mx, my);
            if (index >= 0) {
                state_.menu_index = index;
            }
        }
    }
}

}  // namespace gameboy::ui
