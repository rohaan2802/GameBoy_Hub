#pragma once

#include <string>

namespace gameboy {

// ---------------------------------------------------------------------------
// Persistent records
//
// Three numbers survive between sessions: the best Snake score and how many
// rounds of Hangman and Wordle have been solved. They live in a small text file
// next to the executable, one `key=value` per line, so the file can be read,
// edited or deleted without touching the code.
//
// The module has no SFML dependency and no hidden I/O: load and save take a
// path, which is what lets the tests use a temporary file instead of the real
// one.
// ---------------------------------------------------------------------------
struct Records {
    int snake_best = 0;
    int hangman_solved = 0;
    int wordle_solved = 0;
};

constexpr const char* kRecordsFileName = "gameboy_scores.txt";

// Parses the file format. Unknown keys, blank lines and malformed values are
// ignored rather than treated as errors, and values below zero are clamped, so
// a hand-edited file cannot put the game into a strange state.
Records parse_records(const std::string& text);

// Serialises back to the same format, always writing all three keys in a stable
// order so the file diffs cleanly.
std::string format_records(const Records& records);

// Reads a file. Returns false when the file does not exist, in which case the
// output keeps its default values.
bool load_records(const std::string& path, Records& out);

// Writes a file, creating or replacing it. Returns false when the path cannot
// be opened for writing.
bool save_records(const std::string& path, const Records& records);

// Records a finished Snake run. Only a better score replaces the stored best.
void note_snake_score(Records& records, int score);

}  // namespace gameboy
