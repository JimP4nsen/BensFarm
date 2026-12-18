#pragma once

#include <cstdint>

namespace bf {

// Integer geometry. Positions and speeds are in sub-pixels (see combat.h); directions are
// vectors kUnit long.
inline constexpr int kUnit = 256;

struct Vec {
    int x = 0;
    int y = 0;

    bool operator==(const Vec &) const = default;
    constexpr Vec operator+(Vec o) const { return {x + o.x, y + o.y}; }
    constexpr Vec operator-(Vec o) const { return {x - o.x, y - o.y}; }
    constexpr Vec operator-() const { return {-x, -y}; }
    constexpr bool zero() const { return x == 0 && y == 0; }
};

constexpr int int_sqrt(std::int64_t v) {
    std::int64_t root = 0;
    for (std::int64_t bit = std::int64_t{1} << 30; bit != 0; bit >>= 1) {
        const std::int64_t next = root + bit;
        if (next * next <= v) root = next;
    }
    return static_cast<int>(root);
}

constexpr std::int64_t dot(Vec a, Vec b) {
    return std::int64_t{a.x} * b.x + std::int64_t{a.y} * b.y;
}

constexpr int length(Vec v) { return int_sqrt(dot(v, v)); }

// The same direction with another length; zero stays zero.
constexpr Vec with_length(Vec v, int wanted) {
    const int now = length(v);
    if (now == 0) return {};
    return {static_cast<int>(std::int64_t{v.x} * wanted / now), static_cast<int>(std::int64_t{v.y} * wanted / now)};
}

// Cosine of the angle between two vectors, times kUnit. kUnit if one of them is zero.
constexpr int cosine(Vec a, Vec b) {
    const std::int64_t lengths = std::int64_t{length(a)} * length(b);
    return lengths == 0 ? kUnit : static_cast<int>(dot(a, b) * kUnit / lengths);
}

// The point of the line from a to b that is closest to p.
constexpr Vec closest_on_line(Vec a, Vec b, Vec p) {
    const Vec ab = b - a;
    const std::int64_t whole = dot(ab, ab);
    if (whole == 0) return a;
    std::int64_t part = dot(p - a, ab);
    part = part < 0 ? 0 : part > whole ? whole : part;
    return {a.x + static_cast<int>(ab.x * part / whole), a.y + static_cast<int>(ab.y * part / whole)};
}

} // namespace bf
