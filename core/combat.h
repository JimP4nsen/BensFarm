#pragma once

// Numbers of the fight, all in one place for tuning. Times are in steps (60 per second),
// distances in pixels unless the name says otherwise.

#include <array>
#include <cstdint>

#include "vec.h"

namespace bf {

inline constexpr int kStepsPerSecond = 60;
inline constexpr int kSub = 256; // sub-pixels per pixel

constexpr int px(int pixels) { return pixels * kSub; }
// Pixels per second to sub-pixels per step.
constexpr int speed(int pixels_per_second) { return pixels_per_second * kSub / kStepsPerSecond; }

// --- Ben -----------------------------------------------------------------------
inline constexpr int kWalkSpeed = speed(84);
inline constexpr int kPlayerHealth = 100;
inline constexpr int kPlayerRadius = 6;   // for being hit
inline constexpr int kHurtSteps = 14;
inline constexpr int kHurtSafeSteps = 50; // cannot be hit again that soon
inline constexpr int kPressBuffer = 10;   // a press this much too early still counts

inline constexpr int kDodgeSteps = 20;
inline constexpr int kDodgeSafeSteps = 14; // cannot be hit in the first steps of the roll
inline constexpr int kDodgePause = 8;      // before the next roll
inline constexpr int kDodgeSpeed = speed(230);

// The scythe: three swings in a row, and the heavy one after holding the button.
struct Swing {
    int windup, active, recover;
    int chain;   // the next swing may start this many steps after the start
    int reach;
    int cos_arc; // hits where the cosine to the swing direction is at least this (times kUnit)
    int damage;
    int poise;   // how much it unbalances
    int knock;   // sub-pixels per step, fading
    int lunge;   // step forward, sub-pixels per step
    int stop;    // hit stop
};
inline constexpr std::array<Swing, 4> kSwings{{
    {3, 4, 11, 11, 32, 66, 10, 10, speed(150), speed(70), 3},     // 75 degrees to each side
    {3, 4, 11, 11, 32, 66, 10, 10, speed(150), speed(70), 3},
    {7, 5, 16, 22, 38, -88, 18, 26, speed(280), speed(130), 5},   // 110 degrees
    {5, 6, 20, 31, 46, -kUnit, 36, 60, speed(380), speed(60), 8}, // all round
}};
inline constexpr int kHeavy = 3;
inline constexpr int kComboWindow = 18; // after a swing, the next press continues the combo
inline constexpr int kChargeSteps = 26;

// Aim help: turns the swing to the closest enemy inside this cone.
inline constexpr int kAimHelpExtra = 22; // beyond the reach
inline constexpr int kAimHelpCos = 181;  // 45 degrees

// Hitch: the rope. Light enemies come to Ben, Ben flies to heavy ones and to posts.
inline constexpr int kHitchRange = 140;
inline constexpr int kHitchSpeed = px(8);
inline constexpr int kHitchPull = px(6);
inline constexpr int kHitchPause = 120;
inline constexpr int kHitchCos = 222; // 30 degrees
inline constexpr int kHitchStagger = 36;
inline constexpr int kHitchDamage = 5; // against a heavy enemy, on arrival
inline constexpr int kHitchPoise = 45; // enough to stop a cask that is rolling
inline constexpr int kHitchArrive = 20;

// --- Enemies ---------------------------------------------------------------------
enum class EnemyKind : std::uint8_t { Turnip = 0, Cask, Onion };
inline constexpr int kEnemyKindCount = 3;

struct EnemySpec {
    int health, poise, radius;
    int half_width, height; // the box that collides with walls
    int speed;
    bool heavy;             // barely knocked back, not pulled by the rope
    int attack_range;
    int windup, act, recover;
    int act_speed;
    int damage;
    int pause;              // between two attacks
};
inline constexpr std::array<EnemySpec, kEnemyKindCount> kEnemies{{
    // Turnip: comes in numbers, crouches and leaps.
    {20, 8, 7, 5, 6, speed(54), false, 42, 26, 14, 34, speed(190), 8, 50},
    // Cask: rolls over everything. Dodge, and it stuns itself on the wall.
    {90, 45, 11, 8, 10, speed(36), true, 150, 44, 60, 40, speed(240), 22, 80},
    // Onion: keeps away and spits. Its seeds can be batted back.
    {30, 12, 7, 5, 6, speed(48), false, 150, 36, 1, 30, 0, 10, 90},
}};
constexpr const EnemySpec &spec(EnemyKind kind) { return kEnemies[static_cast<std::size_t>(kind)]; }

inline constexpr int kEmergeSteps = 36;
inline constexpr int kStaggerSteps = 26;
inline constexpr int kStunSteps = 100;      // a cask against the wall, takes double damage
inline constexpr int kAimLockSteps = 14;    // the last steps of a windup no longer follow Ben
inline constexpr int kMaxAttackers = 3;     // at the same time, so fights stay readable
inline constexpr int kCaskShoveDamage = 12; // what a rolling cask does to other enemies
inline constexpr int kOnionNear = 80;
inline constexpr int kOnionFar = 130;

inline constexpr int kShotSpeed = speed(115);
inline constexpr int kShotRadius = 4;
inline constexpr int kShotSteps = 150;
inline constexpr int kReflectedSpeed = speed(260);
inline constexpr int kReflectedDamage = 20;

// --- Waves of the training room ----------------------------------------------------
inline constexpr int kWavePause = 100;
inline constexpr int kSpawnPause = 18;
inline constexpr int kWaveHeal = 30;
inline constexpr int kMaxAlive = 16;
struct Wave {
    int turnips, casks, onions;
};
inline constexpr std::array<Wave, 6> kWaves{{{3, 0, 0}, {5, 0, 0}, {3, 0, 2}, {2, 1, 0}, {4, 1, 2}, {5, 2, 1}}};
constexpr Wave wave_spec(int wave) { // the first is 1
    if (wave <= static_cast<int>(kWaves.size())) return kWaves[static_cast<std::size_t>(wave - 1)];
    return {3 + wave / 2, wave / 3, wave / 3};
}

} // namespace bf
