#include "replay.h"

#include <sstream>

namespace bf {

std::string format_replay(const Replay &replay) {
    std::ostringstream out;
    out << "seed " << replay.seed << '\n';
    const Setup &s = replay.setup;
    out << "setup " << s.room << ' ' << s.weapon << ' ' << s.health << ' ' << s.food[0] << ' ' << s.food[1] << ' '
        << s.spiced << ' ' << s.loot[0] << ' ' << s.loot[1] << ' ' << s.depth << ' ' << static_cast<int>(s.held) << ' '
        << static_cast<int>(s.skill) << ' ' << s.practice << ' ' << s.cleared << ' ' << s.food[2] << ' ' << s.oiled << ' ' << s.layout << ' '
        << static_cast<int>(s.active) << ' ' << s.xp << '\n';
    std::istringstream map(replay.map);
    for (std::string row; std::getline(map, row);) {
        if (!row.empty() && row.back() == '\r') row.pop_back();
        if (!row.empty()) out << "row " << row << '\n';
    }
    for (std::size_t i = 0; i < replay.inputs.size();) {
        std::size_t end = i;
        while (end < replay.inputs.size() && replay.inputs[end] == replay.inputs[i]) ++end;
        const Input &in = replay.inputs[i];
        out << end - i << ' ' << in.x << ' ' << in.y << ' ' << in.aim_x << ' ' << in.aim_y << ' ' << in.buttons << '\n';
        i = end;
    }
    out << "expect " << replay.expect << '\n';
    return out.str();
}

std::string parse_replay(std::string_view text, Replay &out) {
    constexpr std::size_t kMaxSteps = 60 * 60 * 60; // an hour
    Replay replay;
    std::istringstream lines{std::string(text)};
    int number = 0;
    for (std::string line; std::getline(lines, line);) {
        ++number;
        const std::string problem = "line " + std::to_string(number) + ": ";
        std::istringstream words(line);
        std::string first;
        if (!(words >> first)) continue;
        if (first == "seed") {
            words >> replay.seed;
        } else if (first == "setup") {
            Setup &s = replay.setup;
            words >> s.room >> s.weapon >> s.health >> s.food[0] >> s.food[1] >> s.spiced >> s.loot[0] >> s.loot[1] >> s.depth;
            if (!words) return problem + "value missing";
            // Recorded before there was a choice of weapons or skills: what is missing is the scythe, no skill.
            int held = 0;
            int skill = 0;
            if (words >> held && (held < 0 || held >= kWeaponCount)) return problem + "unknown weapon";
            if (words >> skill && (skill < 0 || skill >= kSkillCount)) return problem + "unknown skill";
            if (words >> s.practice && (s.practice < 0 || s.practice > kWaveKinds)) return problem + "unknown enemy";
            words >> s.cleared;
            words >> s.food[2] >> s.oiled; // recorded before the pepper oil: none
            words >> s.layout;             // recorded before shuffled rooms: the fixed order
            int active = 0;                // recorded before R2: nothing on it, no experience yet
            if (words >> active && (active < 0 || active >= kActiveCount)) return problem + "unknown skill on R2";
            words >> s.xp;
            s.active = static_cast<Active>(active);
            s.held = static_cast<Weapon>(held);
            s.skill = static_cast<Skill>(skill);
            words.clear();
        } else if (first == "row") {
            std::string row;
            words >> row;
            replay.map += row + '\n';
        } else if (first == "expect") {
            words >> replay.expect;
        } else {
            std::istringstream again(line);
            std::size_t count = 0;
            Input in;
            if (!(again >> count >> in.x >> in.y >> in.aim_x >> in.aim_y >> in.buttons)) return problem + "not understood";
            if (count > kMaxSteps - replay.inputs.size()) return problem + "too long";
            replay.inputs.insert(replay.inputs.end(), count, in);
            continue;
        }
        if (!words) return problem + "value missing";
    }
    TileMap map;
    if (const std::string problem = map.load(replay.map); !problem.empty()) return "map: " + problem;
    out = std::move(replay);
    return {};
}

World run_replay(const Replay &replay) {
    World world;
    world.load_map(replay.map, replay.seed, replay.setup);
    for (const Input &input : replay.inputs) world.step(input);
    return world;
}

} // namespace bf
