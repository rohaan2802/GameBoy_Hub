#pragma once

#include <cstdint>
#include <vector>

#include "core/rng.hpp"

namespace gameboy {

// ---------------------------------------------------------------------------
// Playfield geometry
//
// The window is 960x640 (unchanged from the original GameBoy hub). The snake
// moves in whole cells of 30 px, so the playfield is 32 x 20 cells = 960 x 600
// and starts at y = 40, which leaves a strip at the top for the score. Every
// element shares this lattice, which makes collisions exact instead of
// approximate.
// ---------------------------------------------------------------------------
constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 640;
constexpr int kCellSize = 30;
constexpr int kBoardColumns = 32;
constexpr int kBoardRows = 20;
constexpr int kBoardWidth = kBoardColumns * kCellSize;
constexpr int kBoardHeight = kBoardRows * kCellSize;
constexpr int kBoardOriginX = 0;
constexpr int kBoardOriginY = 40;
constexpr int kInitialLength = 3;
constexpr int kFoodValue = 10;
constexpr int kFoodRespawnFrames = 100;

struct Cell {
    int x = 0;
    int y = 0;
};

inline bool operator==(const Cell& a, const Cell& b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(const Cell& a, const Cell& b) { return !(a == b); }

enum class Direction { Up, Down, Left, Right };

enum class Level { Easy = 1, Normal = 2, Hard = 3 };

// Frames of game time needed for one cell of movement. Smaller is faster.
struct LevelSpec {
    Level level;
    const char* label;
    int frames_per_step;
};

const LevelSpec& level_spec(Level level);

enum class StepResult {
    Waiting,   // frame consumed, snake has not moved yet
    Moved,
    Ate,
    HitWall,
    HitSelf,
};

class SnakeModel {
public:
    SnakeModel(Level level, std::uint32_t seed);

    void restart();
    void set_level(Level level, std::uint32_t seed);

    // Requests a direction change. Reversing onto the neck is rejected.
    bool turn(Direction direction);

    // Call once per rendered frame. Advances the game clock and, when the level
    // timing is due, moves the snake one cell.
    StepResult update();

    // Runs up to max_frames frames until the snake moves or dies.
    StepResult advance_to_next_step(int max_frames = 64);

    // Places the food on a specific cell. Used by the tests and by the demo
    // capture so that a run can be scripted and replayed.
    void set_food(Cell cell);

    Level level() const { return level_; }
    int score() const { return score_; }
    std::size_t length() const { return body_.size(); }
    const std::vector<Cell>& body() const { return body_; }
    Cell head() const { return body_.front(); }
    Direction direction() const { return direction_; }
    bool alive() const { return alive_; }
    bool has_food() const { return has_food_; }
    Cell food() const { return food_; }
    int frames_until_step() const;
    int eaten() const { return eaten_; }

private:
    void place_food();
    void reset_body();
    bool occupies(Cell cell) const;

    std::uint32_t seed_ = 1;
    Level level_;
    Rng rng_;
    std::vector<Cell> body_;
    Cell food_{};
    Direction direction_ = Direction::Right;
    bool has_food_ = false;
    bool alive_ = true;
    int score_ = 0;
    int eaten_ = 0;
    int frame_counter_ = 0;
    int respawn_counter_ = 0;
};

}  // namespace gameboy
