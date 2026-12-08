#pragma once

#include <string>
#include <vector>

namespace gameboy {

// Word banks carried over from the original submission.
const std::vector<std::string>& fruit_words();
const std::vector<std::string>& vegetable_words();
const std::vector<std::string>& general_words();

// The five-letter bank used by Wordle (every entry is exactly five letters).
const std::vector<std::string>& wordle_words();

}  // namespace gameboy
