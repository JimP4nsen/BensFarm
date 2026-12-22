cmake_minimum_required(VERSION 3.24)
project(BensFarm LANGUAGES CXX)

set(GODOTCPP_API_VERSION "4.7" CACHE STRING "Godot API version to target")
add_subdirectory(godot-cpp EXCLUDE_FROM_ALL)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Game core: rules and simulation. No Godot dependency.
add_library(bf_core STATIC
    core/boss.cpp
    core/enemy.cpp
    core/farm.cpp
    core/mill.cpp
    core/music/loop_generator.cpp
    core/music/sketches.cpp
    core/music/song_player.cpp
    core/music/theory.cpp
    core/player.cpp
    core/replay.cpp
    core/rng.cpp
    core/story.cpp
    core/tile_map.cpp
    core/renovation.cpp
    core/winch.cpp
    core/world.cpp
)
target_include_directories(bf_core PUBLIC core)
set_target_properties(bf_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Strict warnings for our own code (not for godot-cpp).
set(BF_WARNINGS $<IF:$<CXX_COMPILER_ID:MSVC>,/W4 /permissive-,-Wall -Wextra -Wpedantic -Wconversion -Wno-sign-conversion>)
target_compile_options(bf_core PRIVATE ${BF_WARNINGS})

# GDExtension library loaded by Godot.
add_library(bensfarm SHARED
    bindings/farm_sim.cpp
    bindings/music_synth.cpp
    bindings/register_types.cpp
    bindings/world_sim.cpp
)
target_include_directories(bensfarm PRIVATE bindings)
target_link_libraries(bensfarm PRIVATE bf_core godot-cpp)

# File name must match godot/bin/bensfarm.gdextension.
get_target_property(GDEXT_SUFFIX godot-cpp GODOTCPP_SUFFIX)
set_target_properties(bensfarm PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "bensfarm${GDEXT_SUFFIX}"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}/godot/bin>"
    LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}/godot/bin>"
)

# Unit tests for the core run on the host only.
if(NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    add_executable(core_tests
        tests/test_main.cpp
        tests/test_music.cpp
        tests/test_story.cpp
        tests/test_combat.cpp
        tests/test_boss.cpp
        tests/test_mill.cpp
        tests/test_farm.cpp
        tests/test_world.cpp
    )
    target_link_libraries(core_tests PRIVATE bf_core)
    target_compile_options(core_tests PRIVATE ${BF_WARNINGS})
    target_compile_definitions(core_tests PRIVATE
        BF_MAP_DIR="${CMAKE_SOURCE_DIR}/godot/maps"
        BF_STORY_DIR="${CMAKE_SOURCE_DIR}/godot/story"
        BF_SAVE_DIR="${CMAKE_SOURCE_DIR}/tests/saves"
    )
    add_test(NAME core COMMAND core_tests)
endif()
