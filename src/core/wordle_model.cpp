#include "core/wordle_model.hpp"

#include <algorithm>
#include <array>
#include <cctype>

#include "core/words.hpp"

namespace gameboy {
namespace {

int index_of(char letter) {
    const unsigned char lower = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(letter)));
    if (lower < 'a' || lower > 'z') {
        return -1;
    }
    return static_cast<int>(lower - 'a');
}

}  // namespace

const char* tile_state_name(TileState state) {
    switch (state) {
        case TileState::Correct:
            return "correct";
        case TileState::Present:
            return "present";
        case TileState::Absent:
            return "absent";
        case TileState::Empty:
        default:
            return "empty";
    }
}

WordleModel::WordleModel(std::uint32_t seed) : rng_(seed) {
    restart(seed);
}

void WordleModel::restart(std::uint32_t seed) {
    rng_.seed(seed);
    current_.clear();
    guesses_.clear();
    states_.clear();
    won_ = false;
    lost_ = false;

    const std::vector<std::string>& bank = wordle_words();
    secret_ = bank.empty() ? std::string("apple")
                           : bank[static_cast<std::size_t>(rng_.below(static_cast<int>(bank.size())))];
    for (char& letter : secret_) {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
}

bool WordleModel::type_letter(char letter) {
    if (over() || static_cast<int>(current_.size()) >= kColumns) {
        return false;
    }
    const int index = index_of(letter);
    if (index < 0) {
        return false;
    }
    current_.push_back(static_cast<char>('a' + index));
    return true;
}

bool WordleModel::backspace() {
    if (over() || current_.empty()) {
        return false;
    }
    current_.pop_back();
    return true;
}

bool WordleModel::submit() {
    if (over() || static_cast<int>(current_.size()) != kColumns) {
        return false;
    }

    guesses_.push_back(current_);
    states_.push_back(evaluate_guess(current_));

    if (current_ == secret_) {
        won_ = true;
    } else if (static_cast<int>(guesses_.size()) >= kRows) {
        lost_ = true;
    }

    current_.clear();
    return true;
}

std::vector<TileState> WordleModel::evaluate_guess(const std::string& guess) const {
    std::vector<TileState> result(guess.size(), TileState::Absent);
    if (guess.size() != secret_.size()) {
        return result;
    }

    // Two passes: exact matches first, then remaining letters in order. This is
    // the rule Wordle uses; the original scored a repeated letter as yellow even
    // when the secret only contained it once.
    std::array<int, 26> remaining{};
    for (char letter : secret_) {
        const int index = index_of(letter);
        if (index >= 0) {
            ++remaining[static_cast<std::size_t>(index)];
        }
    }

    for (std::size_t position = 0; position < guess.size(); ++position) {
        if (guess[position] == secret_[position]) {
            result[position] = TileState::Correct;
            const int index = index_of(guess[position]);
            if (index >= 0) {
                --remaining[static_cast<std::size_t>(index)];
            }
        }
    }

    for (std::size_t position = 0; position < guess.size(); ++position) {
        if (result[position] == TileState::Correct) {
            continue;
        }
        const int index = index_of(guess[position]);
        if (index >= 0 && remaining[static_cast<std::size_t>(index)] > 0) {
            result[position] = TileState::Present;
            --remaining[static_cast<std::size_t>(index)];
        }
    }

    return result;
}

std::vector<TileState> WordleModel::row_states(int row) const {
    if (row >= 0 && row < static_cast<int>(states_.size())) {
        return states_[static_cast<std::size_t>(row)];
    }
    return std::vector<TileState>(static_cast<std::size_t>(kColumns), TileState::Empty);
}

}  // namespace gameboy
