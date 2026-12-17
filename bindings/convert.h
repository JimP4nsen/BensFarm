#pragma once

#include <string>

#include <godot_cpp/variant/char_string.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

inline std::string to_std(const String &text) {
    const CharString utf8 = text.utf8();
    return {utf8.get_data(), static_cast<std::size_t>(utf8.length())};
}

inline String to_godot(const std::string &text) { return String::utf8(text.c_str()); }

} // namespace godot
