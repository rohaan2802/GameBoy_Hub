#include "core/records.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace gameboy {
namespace {

// Reads `key=value`, trims nothing complicated: the format is written by this
// file, so only the value needs a defensive parse.
bool split_entry(const std::string& line, std::string& key, int& value) {
    const std::size_t equals = line.find('=');
    if (equals == std::string::npos) {
        return false;
    }

    key = line.substr(0, equals);
    const std::string raw = line.substr(equals + 1);
    if (raw.empty()) {
        return false;
    }

    // std::stoi accepts leading whitespace and a sign, and throws on junk.
    try {
        std::size_t used = 0;
        value = std::stoi(raw, &used);
        return used > 0;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

Records parse_records(const std::string& text) {
    Records records;
    std::istringstream stream(text);
    std::string line;

    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::string key;
        int value = 0;
        if (!split_entry(line, key, value)) {
            continue;
        }

        value = std::max(0, value);
        if (key == "snake_best") {
            records.snake_best = value;
        } else if (key == "hangman_solved") {
            records.hangman_solved = value;
        } else if (key == "wordle_solved") {
            records.wordle_solved = value;
        }
    }

    return records;
}

std::string format_records(const Records& records) {
    std::ostringstream out;
    out << "# GameBoy hub records - deleting this file resets every best result\n";
    out << "snake_best=" << std::max(0, records.snake_best) << "\n";
    out << "hangman_solved=" << std::max(0, records.hangman_solved) << "\n";
    out << "wordle_solved=" << std::max(0, records.wordle_solved) << "\n";
    return out.str();
}

bool load_records(const std::string& path, Records& out) {
    std::ifstream in(path);
    if (!in) {
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    out = parse_records(buffer.str());
    return true;
}

bool save_records(const std::string& path, const Records& records) {
    std::ofstream out(path, std::ios::trunc);
    if (!out) {
        return false;
    }
    out << format_records(records);
    return static_cast<bool>(out);
}

void note_snake_score(Records& records, int score) {
    records.snake_best = std::max(records.snake_best, std::max(0, score));
}

}  // namespace gameboy
