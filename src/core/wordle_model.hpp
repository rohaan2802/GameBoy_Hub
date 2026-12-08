#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/rng.hpp"

namespace gameboy {

enum class TileState { Empty, Absent, Present, Correct };

const char* tile_state_name(TileState state);

class WordleModel {
public:
    static constexpr int kRows = 5;
    static constexpr int kColumns = 5;

    explicit WordleModel(std::uint32_t seed = 1);

    void restart(std::uint32_t seed);

    bool type_letter(char letter);
    bool backspace();
    bool submit();

    const std::string& current_guess() const { return current_; }
    const std::vector<std::string>& guesses() const { return guesses_; }
    const std::string& secret() const { return secret_; }

    int current_row() const { return static_cast<int>(guesses_.size()); }
    bool won() const { return won_; }
    bool lost() const { return lost_; }
    bool over() const { return won_ || lost_; }

    // Tile colours for a submitted row (0-based). Empty rows return Absent tiles.
    std::vector<TileState> row_states(int row) const;

    // Scores an arbitrary five-letter guess against the secret word.
    std::vector<TileState> evaluate_guess(const std::string& guess) const;

private:
    Rng rng_;
    std::string secret_;
    std::string current_;
    std::vector<std::string> guesses_;
    std::vector<std::vector<TileState>> states_;
    bool won_ = false;
    bool lost_ = false;
};

}  // namespace gameboy
