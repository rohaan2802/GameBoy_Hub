#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "core/rng.hpp"

namespace gameboy {

enum class HangmanCategory { Fruits = 1, Vegetables = 2, General = 3 };

const char* category_label(HangmanCategory category);

enum class GuessOutcome {
    Ignored,   // not a letter, or the game is already over
    Repeated,  // letter was already tried
    Correct,
    Wrong,
};

class HangmanModel {
public:
    static constexpr int kMaxWrongGuesses = 6;

    HangmanModel(HangmanCategory category, std::uint32_t seed);

    void restart(std::uint32_t seed);

    GuessOutcome guess(char letter);

    // Reveals the first hidden letter. Returns false when no hints are left.
    bool reveal_hint();

    HangmanCategory category() const { return category_; }
    const std::string& secret() const { return secret_; }
    std::string masked_word() const;

    bool won() const;
    bool lost() const { return wrong_guesses_ >= kMaxWrongGuesses; }
    bool over() const { return won() || lost(); }

    int wrong_guesses() const { return wrong_guesses_; }
    int hints_left() const { return hints_left_; }
    int gallows_stage() const { return wrong_guesses_; }

    bool letter_tried(char letter) const;
    bool letter_revealed(char letter) const;

private:
    void select_word();

    HangmanCategory category_;
    Rng rng_;
    std::uint32_t seed_ = 1;
    std::string secret_;
    std::array<bool, 26> tried_{};
    std::array<bool, 26> revealed_{};
    int wrong_guesses_ = 0;
    int hints_left_ = 0;
};

}  // namespace gameboy
