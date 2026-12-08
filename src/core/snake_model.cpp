#include "core/snake_model.hpp"

namespace gameboy {
namespace {

// Frames of game time per cell. The window runs at 60 fps, so these are 3.3,
// 4.6 and 6.7 cells per second: an easy pace, a normal one and a quick one,
// each a step faster than the last instead of a jump.
const LevelSpec kLevels[] = {
    {Level::Easy, "Level 1 - Gentle", 18},
    {Level::Normal, "Level 2 - Steady", 13},
    {Level::Hard, "Level 3 - Swift", 9},
};

Cell offset_for(Direction direction) {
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

bool is_reversal(Direction current, Direction requested) {
    return (current == Direction::Up && requested == Direction::Down) ||
           (current == Direction::Down && requested == Direction::Up) ||
           (current == Direction::Left && requested == Direction::Right) ||
           (current == Direction::Right && requested == Direction::Left);
}

}  // namespace

const LevelSpec& level_spec(Level level) {
    for (const LevelSpec& spec : kLevels) {
        if (spec.level == level) {
            return spec;
        }
    }
    return kLevels[0];
}

SnakeModel::SnakeModel(Level level, std::uint32_t seed) : seed_(seed), level_(level), rng_(seed) { restart(); }

void SnakeModel::set_level(Level level, std::uint32_t seed) {
    level_ = level;
    seed_ = seed;
    restart();
}

void SnakeModel::restart() {
    rng_.seed(seed_);
    score_ = 0;
    eaten_ = 0;
    alive_ = true;
    direction_ = Direction::Right;
    frame_counter_ = 0;
    respawn_counter_ = 0;
    has_food_ = false;
    reset_body();
    place_food();
}

void SnakeModel::reset_body() {
    body_.clear();

    // Keep the spawn away from the border so the snake always has room to run.
    const int min_x = 3;
    const int max_x = kBoardColumns - 4;
    const int min_y = 1;
    const int max_y = kBoardRows - 2;

    const int head_x = min_x + rng_.below(max_x - min_x + 1);
    const int head_y = min_y + rng_.below(max_y - min_y + 1);

    for (int index = 0; index < kInitialLength; ++index) {
        body_.push_back({head_x - index, head_y});
    }
}

bool SnakeModel::occupies(Cell cell) const {
    for (const Cell& segment : body_) {
        if (segment == cell) {
            return true;
        }
    }
    return false;
}

void SnakeModel::place_food() {
    const int cell_count = kBoardColumns * kBoardRows;
    const int max_attempts = cell_count * 4;

    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        const Cell candidate{rng_.below(kBoardColumns), rng_.below(kBoardRows)};
        if (!occupies(candidate)) {
            food_ = candidate;
            has_food_ = true;
            return;
        }
    }

    // Fall back to a linear scan so the board is usable even when it is almost full.
    for (int y = 0; y < kBoardRows; ++y) {
        for (int x = 0; x < kBoardColumns; ++x) {
            const Cell candidate{x, y};
            if (!occupies(candidate)) {
                food_ = candidate;
                has_food_ = true;
                return;
            }
        }
    }

    has_food_ = false;
}

void SnakeModel::set_food(Cell cell) {
    food_ = cell;
    has_food_ = true;
    respawn_counter_ = 0;
}

bool SnakeModel::turn(Direction direction) {
    if (!alive_ || is_reversal(direction_, direction)) {
        return false;
    }
    direction_ = direction;
    return true;
}

StepResult SnakeModel::update() {
    if (!alive_) {
        return StepResult::Waiting;
    }

    StepResult result = StepResult::Waiting;
    const int frames_per_step = level_spec(level_).frames_per_step;

    if (++frame_counter_ >= frames_per_step) {
        frame_counter_ = 0;

        const Cell delta = offset_for(direction_);
        const Cell next{head().x + delta.x, head().y + delta.y};

        if (next.x < 0 || next.x >= kBoardColumns || next.y < 0 || next.y >= kBoardRows) {
            alive_ = false;
            return StepResult::HitWall;
        }

        const bool growing = has_food_ && next == food_;
        const std::size_t segments_to_check = growing ? body_.size() : body_.size() - 1;
        for (std::size_t index = 0; index < segments_to_check; ++index) {
            if (body_[index] == next) {
                alive_ = false;
                return StepResult::HitSelf;
            }
        }

        body_.insert(body_.begin(), next);
        if (growing) {
            score_ += kFoodValue;
            ++eaten_;
            has_food_ = false;
            respawn_counter_ = 0;
            result = StepResult::Ate;
        } else {
            body_.pop_back();
            result = StepResult::Moved;
        }
    }

    if (!has_food_ && alive_) {
        if (++respawn_counter_ >= kFoodRespawnFrames) {
            place_food();
            respawn_counter_ = 0;
        }
    }

    return result;
}

StepResult SnakeModel::advance_to_next_step(int max_frames) {
    for (int frame = 0; frame < max_frames; ++frame) {
        const StepResult result = update();
        if (result != StepResult::Waiting) {
            return result;
        }
    }
    return StepResult::Waiting;
}

int SnakeModel::frames_until_step() const {
    const int frames_per_step = level_spec(level_).frames_per_step;
    const int remaining = frames_per_step - frame_counter_;
    return remaining <= 0 ? 1 : remaining;
}

}  // namespace gameboy
