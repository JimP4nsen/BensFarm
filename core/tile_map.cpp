#include "tile_map.h"

#include <array>
#include <cstdlib>
#include <utility>

namespace bf {

namespace {
constexpr std::string_view kSolid = "~T{rf-()#RDXCBWuHPbhwdkSAnixgYyNtIMG1234_jZaVKQ&*J+}!;[]^=|$?0`";
constexpr std::string_view kWalkable = ".,s@/clpmL:eoUqvzOE56789F%<>\"\\'";
} // namespace

std::string TileMap::load(std::string_view text) {
    std::vector<std::string> rows;
    int spawns = 0;
    int spawn_x = 0;
    int spawn_y = 0;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty()) continue;

        const std::string where = "row " + std::to_string(rows.size() + 1) + ": ";
        if (!rows.empty() && line.size() != rows.front().size()) return where + "length differs from row 1";
        for (std::size_t x = 0; x < line.size(); ++x) {
            const char c = line[x];
            if (kSolid.find(c) == std::string_view::npos && kWalkable.find(c) == std::string_view::npos) {
                return where + "unknown tile '" + c + "'";
            }
            if (c == '@') {
                ++spawns;
                spawn_x = static_cast<int>(x);
                spawn_y = static_cast<int>(rows.size());
            }
        }
        rows.emplace_back(line);
    }
    if (spawns != 1) return "the map needs exactly one '@'";

    width_ = static_cast<int>(rows.front().size());
    rows_ = std::move(rows);
    spawn_x_ = spawn_x;
    spawn_y_ = spawn_y;
    return {};
}

char TileMap::at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height()) return '#';
    return rows_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
}

bool TileMap::solid(int x, int y) const {
    return kSolid.find(at(x, y)) != std::string_view::npos;
}

void TileMap::break_crate(int x, int y) {
    if (dungeon_supply(at(x, y))) rows_[y][x] = ':';
}

bool TileMap::change_meadow(int x, int y, char tile) {
    const char before = at(x, y);
    const std::string_view buildings = ",f'(TK";
    const bool clear = (before == '?' || before == '0' || buildings.find(before) != std::string_view::npos) && tile == '\\';
    const bool develop = before == '\\' && (tile == 's' || buildings.find(tile) != std::string_view::npos);
    if (clear || develop) {
        rows_[y][x] = tile;
        return true;
    }
    return false;
}

bool TileMap::fence_preserves_access(int x, int y) const {
    using Cell = std::pair<int, int>;
    constexpr std::array<Cell, 4> sides{{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};
    std::vector<Cell> neighbors;
    for (const auto &[dx, dy] : sides) {
        if (!solid(x + dx, y + dy)) neighbors.emplace_back(x + dx, y + dy);
    }
    if (neighbors.size() < 2) return true;

    std::vector<bool> visited(static_cast<std::size_t>(width()) * height());
    const auto index = [this](int col, int row) { return row * width() + col; };
    visited[index(x, y)] = true; // the new fence
    std::vector<Cell> frontier{neighbors.front()};
    visited[index(frontier[0].first, frontier[0].second)] = true;
    std::size_t remaining = neighbors.size() - 1;
    for (std::size_t i = 0; i < frontier.size(); ++i) {
        const auto [col, row] = frontier[i];
        for (const auto &[dx, dy] : sides) {
            const Cell next{col + dx, row + dy};
            if (solid(next.first, next.second) || visited[index(next.first, next.second)]) continue;
            visited[index(next.first, next.second)] = true;
            if (std::abs(next.first - x) + std::abs(next.second - y) == 1 && --remaining == 0) return true;
            frontier.push_back(next);
        }
    }
    return false;
}

bool TileMap::soil(int x, int y) const {
    return std::string_view("sclpm").find(at(x, y)) != std::string_view::npos;
}

bool TileMap::hookable(int x, int y) const {
    return std::string_view("Pf)|\"").find(at(x, y)) != std::string_view::npos;
}

int TileMap::flow(int x, int y) const {
    const char c = at(x, y);
    if (c == '<') return -1;
    if (c == '>') return 1;
    if (c != '"') return 0;
    // Under a beam the water runs as it does beside it.
    for (int d = 1; d < width_; ++d) {
        for (const int side : {x - d, x + d}) {
            if (at(side, y) == '<') return -1;
            if (at(side, y) == '>') return 1;
        }
    }
    return 0;
}

bool TileMap::water(int x, int y) const {
    return std::string_view("<>\"").find(at(x, y)) != std::string_view::npos;
}

} // namespace bf
