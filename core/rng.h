#pragma once

#include <array>
#include <cstdint>

namespace bf {

// xoshiro256** seeded through splitmix64. Fully specified integer arithmetic,
// so a seed gives the same sequence on every platform. std:: distributions are
// avoided on purpose: their output differs between standard libraries.
class Rng {
public:
    using State = std::array<std::uint64_t, 4>;

    explicit Rng(std::uint64_t seed = 0);

    std::uint64_t next();
    // Uniform integer in [lo, hi], both inclusive. Requires lo <= hi.
    std::int64_t uniform(std::int64_t lo, std::int64_t hi);
    // True with the given chance in basis points (0 = never, 10000 = always).
    bool chance(int basis_points);

    const State &state() const { return s_; }
    void set_state(const State &state) { s_ = state; }

    bool operator==(const Rng &) const = default;

private:
    State s_{};
};

} // namespace bf
