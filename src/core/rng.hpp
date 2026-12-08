#pragma once

#include <cstdint>

namespace gameboy {

// Small deterministic random-number generator (xorshift32).
//
// The original program seeded rand() with time(0) on every frame, so a given run
// could never be replayed. Using an explicit, seedable generator keeps gameplay
// identical while making runs reproducible for tests and for the headless demo.
class Rng {
public:
    explicit Rng(std::uint32_t seed = 0x9E3779B9u) : state_(seed == 0u ? 0x9E3779B9u : seed) {}

    void seed(std::uint32_t value) { state_ = value == 0u ? 0x9E3779B9u : value; }

    std::uint32_t next() {
        std::uint32_t x = state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state_ = x;
        return x;
    }

    // Uniform value in [0, bound).
    int below(int bound) {
        if (bound <= 1) {
            return 0;
        }
        return static_cast<int>(next() % static_cast<std::uint32_t>(bound));
    }

private:
    std::uint32_t state_;
};

}  // namespace gameboy
