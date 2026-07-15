#pragma once
#include <algorithm>
#include <random>

// Shared damage-roll RNG. A single engine (seeded once from random_device)
// is reused everywhere so successive rolls don't correlate by reseeding.
namespace rng {

inline std::mt19937& engine() {
    static std::mt19937 eng{std::random_device{}()};
    return eng;
}

// Applies +/-15% variance to a base damage/heal amount, floored at 1 so a
// hit can never roll down to zero.
inline int withVariance(int base) {
    std::uniform_int_distribution<int> dist(85, 115);
    return std::max(1, base * dist(engine()) / 100);
}

} // namespace rng
