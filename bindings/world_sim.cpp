#include "world_sim.h"

#include <godot_cpp/core/class_db.hpp>

#include <cmath>

namespace godot {

String WorldSim::load_map(const String &text) {
    const CharString utf8 = text.utf8();
    return String::utf8(world_.load_map({utf8.get_data(), static_cast<std::size_t>(utf8.length())}).c_str());
}

void WorldSim::step(const Vector2 &move) {
    world_.step({static_cast<int>(std::lround(move.x * bf::kAxisMax)), static_cast<int>(std::lround(move.y * bf::kAxisMax))});
}

Vector2i WorldSim::get_map_size() const {
    return {world_.map().width(), world_.map().height()};
}

String WorldSim::get_tile(int x, int y) const {
    return String::chr(world_.map().at(x, y));
}

Vector2 WorldSim::get_player_position() const {
    constexpr real_t sub = bf::kSub;
    return {world_.player().x / sub, world_.player().y / sub};
}

int WorldSim::get_player_facing() const {
    return static_cast<int>(world_.player().facing);
}

bool WorldSim::is_player_moving() const {
    return world_.player().moving;
}

void WorldSim::_bind_methods() {
    ClassDB::bind_method(D_METHOD("load_map", "text"), &WorldSim::load_map);
    ClassDB::bind_method(D_METHOD("step", "move"), &WorldSim::step);
    ClassDB::bind_method(D_METHOD("get_map_size"), &WorldSim::get_map_size);
    ClassDB::bind_method(D_METHOD("get_tile", "x", "y"), &WorldSim::get_tile);
    ClassDB::bind_method(D_METHOD("get_player_position"), &WorldSim::get_player_position);
    ClassDB::bind_method(D_METHOD("get_player_facing"), &WorldSim::get_player_facing);
    ClassDB::bind_method(D_METHOD("is_player_moving"), &WorldSim::is_player_moving);
    BIND_CONSTANT(FACING_DOWN);
    BIND_CONSTANT(FACING_UP);
    BIND_CONSTANT(FACING_LEFT);
    BIND_CONSTANT(FACING_RIGHT);
}

} // namespace godot
