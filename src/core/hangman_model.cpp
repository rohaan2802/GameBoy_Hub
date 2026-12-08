#include "core/hangman_model.hpp"

#include <algorithm>
#include <cctype>

#include "core/words.hpp"

namespace gameboy {
namespace {

int letter_index(char letter) {
    const unsigned char lower = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(letter)));
    if (lower < 'a' || lower > 'z') {
        return -1;
    }
    return static_cast<int>(lower - 'a');
}

}  // namespace

const char* category_label(HangmanCategory category) {
    switch (category) {
        case HangmanCategory::Fruits:
            return "Fruits";
        case HangmanCategory::Vegetables:
            return "Vegetables";
        case HangmanCategory::General:
        default:
            return "General words";
    }
}

HangmanModel::HangmanModel(HangmanCategory category, std::uint32_t seed)
    : category_(category), rng_(seed), seed_(seed) {
    restart(seed);
}

void HangmanModel::restart(std::uint32_t seed) {
    seed_ = seed;
    rng_.seed(seed);
    tried_.fill(false);
    revealed_.fill(false);
    wrong_guesses_ = 0;
    select_word();
    hints_left_ = std::min(static_cast<int>(secret_.size()) / 2, 5);
}

void HangmanModel::select_word() {
    const std::vector<std::string>* bank = &general_words();
    if (category_ == HangmanCategory::Fruits) {
        bank = &fruit_words();
    } else if (category_ == HangmanCategory::Vegetables) {
        bank = &vegetable_words();
    }

    if (bank->empty()) {
        secret_.clear();
        return;
    }

    secret_ = (*bank)[static_cast<std::size_t>(rng_.below(static_cast<int>(bank->size())))];
    for (char& letter : secret_) {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
}

std::string HangmanModel::masked_word() const {
    std::string masked;
    masked.reserve(secret_.size() * 2);
    for (char letter : secret_) {
        const int index = letter_index(letter);
        const bool shown = index >= 0 && revealed_[static_cast<std::size_t>(index)];
        masked.push_back(shown ? letter : '_');
        masked.push_back(' ');
    }
    if (!masked.empty()) {
        masked.pop_back();
    }
    return masked;
}

GuessOutcome HangmanModel::guess(char letter) {
    if (over()) {
        return GuessOutcome::Ignored;
    }

    const int index = letter_index(letter);
    if (index < 0) {
        return GuessOutcome::Ignored;
    }

    auto slot = static_cast<std::size_t>(index);
    if (tried_[slot]) {
        return GuessOutcome::Repeated;
    }
    tried_[slot] = true;

    if (secret_.find(static_cast<char>('a' + index)) == std::string::npos) {
        ++wrong_guesses_;
        return GuessOutcome::Wrong;
    }

    revealed_[slot] = true;
    return GuessOutcome::Correct;
}

bool HangmanModel::reveal_hint() {
    if (over() || hints_left_ <= 0) {
        return false;
    }

    for (char letter : secret_) {
        const int index = letter_index(letter);
        if (index < 0) {
            continue;
        }
        auto slot = static_cast<std::size_t>(index);
        if (!revealed_[slot]) {
            revealed_[slot] = true;
            tried_[slot] = true;
            --hints_left_;
            return true;
        }
    }
    return false;
}

bool HangmanModel::won() const {
    if (secret_.empty()) {
        return false;
    }
    for (char letter : secret_) {
        const int index = letter_index(letter);
        if (index < 0 || !revealed_[static_cast<std::size_t>(index)]) {
            return false;
        }
    }
    return true;
}

bool HangmanModel::letter_tried(char letter) const {
    const int index = letter_index(letter);
    return index >= 0 && tried_[static_cast<std::size_t>(index)];
}

bool HangmanModel::letter_revealed(char letter) const {
    const int index = letter_index(letter);
    return index >= 0 && revealed_[static_cast<std::size_t>(index)];
}

}  // namespace gameboy
