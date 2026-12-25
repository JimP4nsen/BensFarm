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

// A swing of a weapon. Light swings follow each other in a combo; the heavy one comes after holding the button.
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
    int fling = 0; // steps in which a light enemy it knocked away hurts what it crashes into
    bool interrupt = false; // an enemy in the last kAimLockSteps of its windup is thrown off balance: its attack never comes
    int tip = 0;   // percent more damage for what is hit by the outer kTipDepth of the reach
    bool breaks = false; // like interrupt, but at any time of a windup, and a spud's lid does not stop it either
};
inline constexpr int kTipDepth = 20;

enum class Weapon : std::uint8_t { Scythe = 0, Hammer, Sword, Spear };
inline constexpr int kWeaponCount = 4;

struct WeaponSpec {
    std::array<Swing, 4> swings; // the light ones from 0, the heavy one at kHeavy
    int combo;                   // light swings in a row
    int charge;                  // steps of holding until the heavy one is ready
};
inline constexpr int kHeavy = 3;
inline constexpr int kComboWindow = 18; // after a swing, the next press continues the combo
inline constexpr std::array<WeaponSpec, kWeaponCount> kWeapons{{
    // The scythe moves while it cuts: wide sweeps that keep a crowd at bay.
    {{{
         {3, 4, 11, 11, 32, 66, 10, 10, speed(150), speed(70), 3},     // 75 degrees to each side
         {3, 4, 11, 11, 32, 66, 10, 10, speed(150), speed(70), 3},
         {7, 5, 16, 22, 38, -88, 18, 26, speed(280), speed(130), 5},   // 110 degrees
         {5, 6, 20, 31, 46, -kUnit, 36, 60, speed(380), speed(60), 8}, // all round
     }},
     3, 26},
    // The hammer: slow and narrow, but one blow fells a turnip, breaks through a spud's lid and sends what
    // it hits flying into the ones behind. The heavy blow shakes the ground all round.
    {{{
         {12, 4, 16, 22, 30, 181, 24, 40, speed(420), speed(40), 7, 16},  // 45 degrees to each side
         {14, 5, 18, 26, 32, 181, 30, 50, speed(480), speed(90), 8, 18},
         {},
         {10, 6, 26, 42, 44, -kUnit, 40, 80, speed(360), 0, 10, 12},     // all round
     }},
     2, 34},
    // The sword: quick and narrow. Struck just before an enemy attacks (when it no longer turns after Ben), it
    // breaks the attack off, through a spud's lid too: it pays to wait for that moment. The heavy one is a lunge.
    {{{
         {2, 4, 10, 9, 30, 128, 10, 12, speed(160), speed(80), 3, 0, true},   // 60 degrees to each side
         {2, 4, 10, 9, 30, 128, 10, 12, speed(160), speed(80), 3, 0, true},
         {4, 5, 14, 18, 34, 66, 15, 22, speed(260), speed(120), 5, 0, true},  // 75 degrees
         {5, 6, 20, 30, 42, 181, 30, 50, speed(340), speed(180), 7, 0, true}, // 45 degrees, far forward
     }},
     3, 22},
    // The spear: long thrusts along a narrow line, which hit everything on it. The tip does half as much
    // again, so it pays to keep them at its length: a turnip there falls in one thrust. The heavy one
    // runs forward through the line.
    {{{
         {5, 4, 12, 14, 52, 236, 14, 12, speed(240), speed(40), 4, 0, false, 50}, // 22 degrees to each side
         {5, 4, 12, 14, 52, 236, 14, 12, speed(240), speed(40), 4, 0, false, 50},
         {},
         {8, 10, 22, 40, 58, 222, 26, 40, speed(320), speed(240), 8, 0, false, 50}, // 30 degrees
     }},
     2, 30},
}};
constexpr const WeaponSpec &spec(Weapon weapon) { return kWeapons[static_cast<std::size_t>(weapon)]; }

// --- Skills ------------------------------------------------------------------------
// The first skill point changes what happens when the rope has brought Ben and something together:
// a pulled enemy arrives, or he lands at a post or a heavy enemy. None of them depends on the weapon.
enum class Skill : std::uint8_t { None = 0, Blade, Ward, Wild };
inline constexpr int kSkillCount = 4;

// Blade: a quick cut follows, towards what he caught or the closest enemy in front of him.
inline constexpr int kCut = 4; // its index among the swings
inline constexpr Swing kCutSwing{2, 4, 12, 18, 34, 128, 18, 30, speed(200), speed(60), 5}; // 60 degrees to each side

// Ward: he lands braced. What is close is shoved back off balance, and the next blow within a second
// is stopped; the one who struck it staggers.
inline constexpr int kWardReach = 36;
inline constexpr int kWardPoise = 40;
inline constexpr int kWardKnock = speed(300);
inline constexpr int kGuardSteps = 75;

// Wild: roots come up where he lands and hold everything near for a while. Held enemies neither walk
// nor attack, but they can still be hit, pushed and flung.
inline constexpr int kRootReach = 48;
inline constexpr int kRootSteps = 100;

// Rank 2 of a skill: a second point in it, and a choice of two variants, which the bag can swap at home.
// None: rank 1. The variants of each skill are named beside its numbers below.
enum class Variant : std::uint8_t { None = 0, A, B };
inline constexpr int kVariantCount = 3;

// Blade, rope A, Double cut: a second cut follows the first. B, Wide cut: the cut goes all round.
inline constexpr int kWideCut = 6; // its index among the swings
inline constexpr Swing kWideCutSwing{3, 5, 14, 22, 34, -kUnit, 14, 30, speed(220), speed(30), 5};
// Ward, rope A, Long guard: the guard holds longer. B, Wide shove: further, and what it shoves staggers.
inline constexpr int kLongGuardSteps = 150;
inline constexpr int kWideWardReach = 60;
inline constexpr int kWideWardPoise = 100;
// Wild, rope A, Deep roots: they hold twice as long. B, Wide roots: they come up further out.
inline constexpr int kDeepRootSteps = 2 * kRootSteps;
inline constexpr int kWideRootReach = 80;

// --- R2, L1 and L2: moves of their own -------------------------------------------------------
// Two moves per branch so far, learned with skill points like the rope's skill. The bag puts a learned one on any
// of the three buttons (the slots); each slot has its own pause after a use, as long as the move on it asks.
enum class Active : std::uint8_t { None = 0, Counter, Bash, Spores, Bleed, Thorns, Seedling };
inline constexpr int kActiveCount = 7;
inline constexpr int kSlots = 3; // R2, L1, L2
inline constexpr std::array<int, kActiveCount> kActivePauses{0, 150, 150, 150, 150, 360, 420};
inline constexpr int kActivePause = 150; // the shortest
// Which branch a move belongs to: Blade, Ward, Wild, Blade, ...
constexpr Skill branch_of(Active active) {
    return active == Active::None ? Skill::None : static_cast<Skill>((static_cast<int>(active) - 1) % 3 + 1);
}

// Counter (Blade): Ben stands ready for a moment. A blow that falls on him then is not taken: whoever struck is
// thrown off balance, and a quick cut answers it. Seeds, bursts and lashes are not taken either, but nobody is there to answer.
// A, Riposte: two cuts answer. B, Patience: he stands ready twice as long.
inline constexpr int kCounterSteps = 24;
inline constexpr int kLongCounterSteps = 48;

// Bash (Ward): a shove with the shoulder. What is in front is thrown off balance at once: a rolling cask stops,
// a spud's lid does not help. Roots do not care.
inline constexpr int kBashWindup = 5;
inline constexpr int kBashSteps = 18;
inline constexpr int kBashReach = 40;
inline constexpr int kBashCos = 128; // 60 degrees to each side
inline constexpr int kBashDamage = 6;
inline constexpr int kBashPoise = 100;
inline constexpr int kBashKnock = speed(380);
inline constexpr int kBashLunge = speed(120);
// A, Charge: he runs twice as far into it, nothing hurts him while he runs, and it hits twice as hard. B, Ring: all round, standing still.
inline constexpr int kChargeWindup = 10;
inline constexpr int kChargeDamage = 12;
constexpr int bash_windup(Variant v) { return v == Variant::A ? kChargeWindup : kBashWindup; }

// Spores (Wild): a cloud bursts a little ahead of Ben. Enemies in it cannot start an attack, and one that was
// winding up loses it. Roots and what they grow from do not breathe.
// A, Thick cloud: wider. B, Lingering: it stays twice as long.
inline constexpr int kSporeAhead = 44;
inline constexpr int kSporeReach = 40;
inline constexpr int kSporeSteps = 240;
inline constexpr int kThickSporeReach = 60;
inline constexpr int kLingerSteps = 480;

// Bleed (Blade): a quick notching cut. What it opens bleeds a little every half second for a while; roots do not.
// A, Deep wound: it bleeds twice as long. B, Spreading: when one that bleeds falls, those close to it start to bleed.
inline constexpr int kNotch = 5; // its index among the swings
inline constexpr Swing kNotchSwing{3, 4, 12, 16, 34, 128, 8, 8, speed(160), speed(60), 3}; // 60 degrees to each side
inline constexpr int kBleedSteps = 240;
inline constexpr int kDeepBleedSteps = 480;
inline constexpr int kBleedEvery = 30;
inline constexpr int kBleedDamage = 3;
inline constexpr int kSpreadReach = 40;

// Thorns (Ward): for a while, whoever strikes Ben in close combat is pricked and shoved off; he still takes the
// blow. A, Bark: the blows cost him half. B, Bramble: they also prick whoever stands close, every half second.
inline constexpr int kThornSteps = 180;
inline constexpr int kThornDamage = 16;
inline constexpr int kThornPoise = 30;
inline constexpr int kThornKnock = speed(260);
inline constexpr int kBrambleReach = 28; // enemies wait some 30 px from him, their middle
inline constexpr int kBrambleEvery = 30;
inline constexpr int kBrambleDamage = 4;

// Seedling (Wild): he plants a seed a little ahead; it sprouts and bites what comes near it, until it wilts.
// A, Quick: it bites twice as often. B, Old growth: it lives twice as long, so two can stand at once.
inline constexpr int kSproutAhead = 24;
inline constexpr int kSproutGrow = 30;   // before it bites
inline constexpr int kSproutSteps = 360; // with the growing
inline constexpr int kOldSproutSteps = 720;
inline constexpr int kSproutReach = 40;
inline constexpr int kSproutEvery = 45;
inline constexpr int kQuickSproutEvery = 22;
inline constexpr int kSproutDamage = 8;
inline constexpr int kSproutPoise = 12; // a turnip reels

// --- Special attacks: one for each weapon, learned by using it -----------------------------------------
// The damage of a weapon's blows that land is its mastery, counted at home for each weapon apart (by damage, so a slow
// heavy weapon learns as fast as a quick one); at kSpecialMastery Ben knows its special. In a fight, the same blows fill
// a bar (not the skills' cuts, nor the special itself); it starts empty in every room. With the bar full, holding the heavy attack on
// for kSpecialHold steps past its charge readies the special, and letting go then makes it: the bar empties. So it
// comes about once a fight and does not replace the combo.
inline constexpr int kSpecialMastery = 2400; // some three runs on the first floor with one weapon
inline constexpr int kPowerFull = 160;      // damage, before the weapon's level: a room of the first floor
inline constexpr int kSpecialHold = 6;
inline constexpr int kSpecial = 7; // its blow among the swings: a turn of the whirlwind, the quake, a cut of the flurry, the vault's thrust

// Scythe, Whirlwind: he spins and can walk slowly; every kWhirlEvery steps the blade goes all round. A roll ends it.
inline constexpr int kWhirlSteps = 96;
inline constexpr int kWhirlEvery = 12;
inline constexpr int kWhirlSpeed = kWalkSpeed / 2;
// Hammer, Earthquake: the blow cracks the floor in a line ahead, up to a wall. What stands on it is thrown off
// balance and flung (a heavy one only reels), and it crashes into what is beside it as the hammer's blows make it.
inline constexpr int kQuakeWindup = 16;
inline constexpr int kQuakeReach = 112;
inline constexpr int kQuakeWidth = 14; // from the line, beyond the enemy's radius
inline constexpr int kQuakeSpeed = 8;  // pixels per step that the crack runs
inline constexpr int kQuakeSteps = 50; // all of it, the windup too
inline constexpr int kQuakeKnock = speed(320);
// Sword, Flurry: three quick cuts. Each breaks off any attack being wound up, and goes through a spud's lid.
inline constexpr int kFlurryCuts = 3;
// Spear, Vault: he plants the spear and leaps over what is in front of him, safe in the air, then thrusts back at it
// as he lands. Over a cask that winds up, he is behind it when it rolls.
inline constexpr int kVaultSteps = 20;
inline constexpr int kVaultReach = 80; // looks this far ahead for something to leap over
inline constexpr int kVaultPast = 40;  // and lands this far beyond its middle
inline constexpr int kVaultPlain = 64; // with nothing in front
inline constexpr std::array<Swing, kWeaponCount> kSpecialSwings{{
    {0, 1, 0, 0, 40, -kUnit, 10, 24, speed(70), 0, 2},                                 // a turn of the whirlwind: keeps them close
    {kQuakeWindup, 1, 33, 0, kQuakeReach, 236, 22, 100, kQuakeKnock, 0, 8, 20},         // the crack (numbers for the views)
    {2, 4, 8, 10, 34, 128, 12, 12, speed(140), speed(90), 3, 0, true, 0, true},         // a cut of the flurry
    {3, 5, 14, 22, 54, 236, 30, 50, speed(280), 0, 8, 0, false, 50},                    // the thrust after the vault
}};

// The second special of each weapon, learned at kSecondMastery. The bag chooses which one a full bar makes.
inline constexpr int kSecondMastery = 6000;
// Scythe, Reaping arc: one wide cut that pulls what is light a step in, so that the next swings reach all of it. The
// blade comes from behind: a spud's lid does not help.
inline constexpr int kReapRoom = 20; // pixels: closer to Ben than this it pulls nobody
// Hammer, Hammer throw: it flies out and comes back to his hand, and flings what it meets on the way out. He can walk
// slowly meanwhile; a roll calls it back.
inline constexpr int kThrowWindup = 12;
inline constexpr int kThrowReach = 126;
inline constexpr int kThrowSpeed = px(7);
inline constexpr int kThrowWidth = 12; // beyond the enemy's radius
inline constexpr int kThrowMost = 150; // steps, should it never catch up with him
// Sword, Dash cut: a lunge through the closest one in front to its back, safe on the way. The cut opens when he stops,
// on all he passed.
inline constexpr int kDashWindup = 5;
inline constexpr int kDashSteps = 9;
inline constexpr int kDashRecover = 12;
inline constexpr int kDashReach = 90; // looks this far ahead for somebody
inline constexpr int kDashPast = 34;  // and stops this far beyond its middle
inline constexpr int kDashPlain = 80;
inline constexpr int kDashWidth = 14;
// Spear, Skewer: a run with the spear ahead. The first light one it meets is carried along; a wall or a post ends the
// run and pins it there (Rooted), otherwise it is thrown off the tip. A heavy one stops him.
inline constexpr int kSkewerWindup = 8;
inline constexpr int kSkewerSteps = 18; // of running
inline constexpr int kSkewerSpeed = px(6);
inline constexpr int kSkewerTip = 30;   // how far ahead of him he carries it
inline constexpr int kSkewerRecover = 10;
inline constexpr int kSkewerBump = 10;  // damage to those it is run into
inline constexpr int kPinDamage = 24;
inline constexpr int kPinSteps = 120;
inline constexpr std::array<Swing, kWeaponCount> kSecondSwings{{
    {9, 4, 12, 18, 62, 0, 20, 60, -speed(320), 0, 6},                        // the reaping arc
    {kThrowWindup, 1, 0, 0, kThrowReach, 236, 18, 100, speed(300), 0, 4, 20}, // the thrown hammer (numbers for the views)
    {kDashWindup, kDashSteps, kDashRecover, 0, kDashReach, 236, 34, 100, speed(120), 0, 8},
    {kSkewerWindup, kSkewerSteps, kSkewerRecover, 0, 40, 236, 18, 100, speed(280), 0, 5, 20},
}};

constexpr const Swing &swing_of(Weapon weapon, int index, bool second = false) {
    return index == kCut       ? kCutSwing
           : index == kNotch   ? kNotchSwing
           : index == kWideCut ? kWideCutSwing
           : index == kSpecial ? (second ? kSecondSwings : kSpecialSwings)[static_cast<std::size_t>(weapon)]
                               : spec(weapon).swings[static_cast<std::size_t>(index)];
}

// Critical hits: any blow of Ben's (the weapon's, the skills' cuts, the specials) may land half as hard again, by
// chance. Not what hurts over time or by itself: bleeding, thorns, sprouts, crashes.
inline constexpr int kCritChance = 1000; // basis points: one blow in ten
inline constexpr int kCritDamage = 50;   // percent more

// An enemy that the hammer sent flying.
inline constexpr int kFlingDamage = 14; // to what it crashes into, and to itself against a wall
inline constexpr int kFlingPoise = 30;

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
enum class EnemyKind : std::uint8_t { Turnip = 0, Cask, Onion, Puffball, Spud, Root, Rootmother, Snag, Miller, Stone, Snail };
inline constexpr int kEnemyKindCount = 11;
inline constexpr int kWaveKinds = 5; // the first kinds come in waves anywhere; the others are roots, bosses, and the Mill's water snail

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
    bool anchored = false;  // never moves, never staggers, the rope does not catch it
};
inline constexpr std::array<EnemySpec, kEnemyKindCount> kEnemies{{
    // Turnip: comes in numbers, crouches and leaps.
    {20, 8, 7, 5, 6, speed(54), false, 42, 26, 14, 34, speed(190), 8, 50},
    // Cask: rolls over everything. Dodge, and it stuns itself on the wall.
    {90, 45, 11, 8, 10, speed(36), true, 150, 44, 60, 40, speed(240), 22, 80},
    // Onion: keeps away and spits. Its seeds can be batted back.
    {30, 12, 7, 5, 6, speed(48), false, 150, 36, 1, 30, 0, 10, 90},
    // Puffball: swells and bursts all round, which hurts its friends too. Get out, or stagger it in time.
    {40, 24, 8, 6, 6, speed(40), false, 32, 54, 12, 70, 0, 16, 70},
    // Spud: its pot lid stops what comes from the front. Heavy swing, rope, or from behind.
    {50, 40, 8, 6, 6, speed(46), false, 46, 32, 14, 56, speed(200), 12, 70},
    // A root of the Rootmother: rises, lashes along a line, lies there to be cut, then sweeps back.
    // radius: how thick it is for Ben's blows; windup and recover are those of the first phase.
    {48, 1000, 6, 6, 6, 0, true, 0, 54, 6, 150, 0, 22, 0, true},
    // The Rootmother: a basket as big as a cart. Four progress marks from the first cut to the harvest.
    // Too close, and she shoves Ben away.
    {4, 1000, 30, 8, 8, 0, true, 52, 40, 1, 50, 0, 14, 0, true},
    // A snag: a stump in the cellar floor that roots grow out of, one on '^', or one on each '=' of a room,
    // braided together. Its health is its roots; it dies with the last one that burns.
    {1, 1000, 9, 8, 8, 0, true, 0, 0, 0, 0, 0, 0, 0, true},
    // The Miller: stands by his wheel and sends his grindstone down the room. Too close, and he swats Ben away.
    // health: what Ben's blows must take while the stone is jammed and he strains at its chain.
    {200, 1000, 18, 8, 8, 0, true, 50, 30, 1, 40, 0, 16, 0, true},
    // His grindstone, on its chain: it cannot be hurt. damage: when it rolls over Ben.
    {1, 1000, 12, 8, 8, 0, true, 0, 0, 0, 0, 0, 26, 0, true},
    // The water snail: sits in the race, clings to its floor and spits. In the water its shell stops everything; the
    // rope of somebody who stands dry pulls it out and onto its back (Stunned).
    {60, 24, 9, 6, 6, speed(30), false, 150, 44, 1, 40, 0, 9, 110},
}};
constexpr const EnemySpec &spec(EnemyKind kind) { return kEnemies[static_cast<std::size_t>(kind)]; }

inline constexpr int kEmergeSteps = 36;
inline constexpr int kStaggerSteps = 26;
inline constexpr int kStunSteps = 100;      // a cask against the wall, takes double damage
inline constexpr int kAimLockSteps = 14;    // the last steps of a windup no longer follow Ben
inline constexpr int kMaxAttackers = 3;     // at the same time, so fights stay readable
inline constexpr int kCaskShoveDamage = 12; // what a rolling cask does to other enemies
inline constexpr int kBurstReach = 44;      // of a puffball, from its middle
inline constexpr int kBurstDamage = 16;     // what it does to other enemies
inline constexpr int kOnionNear = 80;
inline constexpr int kOnionFar = 130;

inline constexpr int kShotSpeed = speed(115);
inline constexpr int kShotRadius = 4;
inline constexpr int kShotSteps = 150;
inline constexpr int kReflectedSpeed = speed(260);
inline constexpr int kReflectedDamage = 20;

// --- The Rootmother -----------------------------------------------------------------
// She stands on the tiles '&' of her room; her roots come out of the lower edge of her basket. One root
// at a time rises, follows Ben, stops following shortly before it lashes down along a line, and then lies
// on the floor: only now can it be cut. Lashed through a brazier ('*') it burns, and a burning root that is
// cut is gone for good. Cut cold, it grows back. After lying there it sweeps back over an arc.
// When two roots remain they must cross to expose a knot. Hitch exposes the body inside the basket.
inline constexpr int kRootCount = 4;
inline constexpr std::array<Vec, kRootCount> kRootAnchors{{{-32, -2}, {-13, 4}, {13, 4}, {32, -2}}}; // pixels from her feet
inline constexpr int kRootRest = 22;      // how far a resting root reaches
inline constexpr int kLashReach = 150;    // longest lash, unless a wall is closer
inline constexpr int kLashPast = 24;      // it lands this far beyond Ben: a brazier must be between them
inline constexpr int kLashWidth = 8;      // beyond Ben's radius: how close to the line hurts
inline constexpr int kLashSteps = 6;      // from the start of the lash until it lies on the floor
inline constexpr int kLashAim = 16;       // the last steps of the windup no longer follow Ben
inline constexpr int kLashWatch = 24;     // beyond the reach: further away, she waits
inline constexpr int kBrazierReach = 10;  // a lash this close to the middle of a brazier catches fire
inline constexpr int kSweepWindup = 34;   // trembling before the sweep back: still lies there to be cut
inline constexpr int kSweepSteps = 12;    // the sweep itself
inline constexpr int kSweepCos = 253;     // turned in each step of the sweep: 8.6 degrees, 103 in all
inline constexpr int kSweepSin = 38;
inline constexpr int kRegrowSteps = 360;  // a stump until the root is back
inline constexpr int kRegrowShow = 90;    // the last steps of it: one can see and hear it come back
inline constexpr int kMotherPause = 70;   // between two lashes, and a little at random
inline constexpr int kPairWindup = 76;
inline constexpr int kPairPause = 25;     // how soon the second root rises after the first lands
inline constexpr int kPinnedSteps = 300;
inline constexpr int kTangleSteps = 270;
inline constexpr int kKnotHealth = 40;
inline constexpr int kLeavesOffset = 28;
inline constexpr int kBuriedSteps = 75;
inline constexpr int kUprootSteps = 26;
inline constexpr int kUprootedSteps = 300;
inline constexpr int kUprootedHealth = 60;

// --- The Drowned Mill: water, and the Miller ------------------------------------------
// The mill race ('<', '>') runs across a room; Ben wades through it at half his pace, and it carries him (and what
// it knocked in) along. Faster than he wades: he can cross it, not walk up it. Beams over it ('"') take the rope:
// he swings under one and lands as far beyond it as he started before it.
inline constexpr int kRaceSpeed = speed(48);
inline constexpr int kWadeSpeed = kWalkSpeed / 2;
// The Miller stands on his tiles ('$') with the grindstone at his feet, on a chain. He heaves it, aiming at Ben
// until the last kHeaveAim steps, and sends it rolling in a straight line: over Ben, until a wall stops it. It
// leaves a furrow that floods and runs the way it rolled. At a wall it rests, then he hauls it back up the furrow,
// which hurts as much. But a frame of the mill ('|') in its way jams it: he strains at the chain, and only then can
// he be hurt. At half his health the sluice opens: the stone is heaved sooner and rolls faster, and its furrows stay.
inline constexpr int kStoneAhead = 20;      // below his feet, where it rests
inline constexpr int kHeaveWindup = 72;
inline constexpr int kFloodWindup = 54;     // once the sluice is open
inline constexpr int kHeaveAim = 20;        // the last steps of the heave no longer follow Ben
inline constexpr int kStoneSpeed = px(5);   // per step, rolling
inline constexpr int kFloodStoneSpeed = px(6);
inline constexpr int kStoneReach = 280;     // the longest roll
inline constexpr int kStoneKnock = speed(300); // aside, off its line
inline constexpr int kStoneRest = 50;       // against a wall, before it is hauled back
inline constexpr int kStrainSteps = 300;    // jammed on a frame: he is open
inline constexpr int kFloodStrainSteps = 240;
inline constexpr int kHaulSpeed = px(3);    // per step, back up the furrow
inline constexpr int kMillPause = 80;       // between a haul and the next heave, and a little at random
inline constexpr int kFurrowWidth = 10;     // from its line
inline constexpr int kFurrowSpeed = speed(54);
inline constexpr int kFurrowSteps = 300;    // until it has drained
inline constexpr int kFloodFurrowSteps = 900;
inline constexpr int kMaxFurrows = 3;
// The water snail (see kEnemies). It keeps this far from Ben, as far as its water goes, and its jet pushes him.
inline constexpr int kSnailNear = 60;
inline constexpr int kSnailFar = 110;
inline constexpr int kJetPush = speed(420); // a blow of anything else: 260

// --- Waves of the training room ----------------------------------------------------
inline constexpr int kWavePause = 100;
inline constexpr int kSpawnPause = 18;
inline constexpr int kWaveHeal = 30;
inline constexpr int kMaxAlive = 16;
struct Wave {
    int turnips, casks, onions;
    int puffballs = 0;
    int spuds = 0;
    int snails = 0; // only where there is water: they come up in the race
};
// The new kinds come up with few others around them, so that there is time to learn them.
inline constexpr std::array<Wave, 9> kWaves{{{3, 0, 0}, {5, 0, 0}, {3, 0, 2}, {2, 1, 0}, {4, 1, 2}, {5, 2, 1},
                                             {4, 0, 0, 2}, {3, 0, 1, 0, 2}, {4, 1, 1, 2, 1}}};
constexpr Wave wave_spec(int wave) { // the first is 1
    if (wave <= static_cast<int>(kWaves.size())) return kWaves[static_cast<std::size_t>(wave - 1)];
    return {3 + wave / 2, wave / 3, wave / 3, wave / 4, wave / 5};
}
// Practice after a defeat: waves of the one kind that finished Ben, a few more each time.
constexpr Wave practice_wave(EnemyKind kind, int wave) {
    const int count = kind == EnemyKind::Turnip ? 2 + wave : 1 + wave / 2;
    Wave w{0, 0, 0};
    switch (kind) {
    case EnemyKind::Turnip: w.turnips = count; break;
    case EnemyKind::Cask: w.casks = count; break;
    case EnemyKind::Onion: w.onions = count; break;
    case EnemyKind::Puffball: w.puffballs = count; break;
    case EnemyKind::Spud: w.spuds = count; break;
    case EnemyKind::Root:
    case EnemyKind::Rootmother:
    case EnemyKind::Snag:
    case EnemyKind::Miller:
    case EnemyKind::Stone:
    case EnemyKind::Snail: w.turnips = count; break; // they do not come in waves
    }
    return w;
}

// --- The cellar: floors of rooms one after the other, each room with its waves -------------
// Each floor teaches something (todo.md, M5b): 1 turnips, onions and casks; 2 spuds and puffballs; 3 all
// of them, stronger; 4 the same and a fight for supplies; 5 the Rootmother. Roots that lash are hers alone: no
// other floor has any. Returning from the last room of floors 1 to 3 opens the next one; clearing floor 4 opens the fifth
// at once, and its door leads straight down to her.
inline constexpr int kRoomWaves = 3; // at most (rooms of the cellar have two, a night raid three)
inline constexpr int kMaxRooms = 3;
inline constexpr int kFloorCount = 5;
// Percent more for each level of strength, and one more enemy that may attack at the same time.
// Not for roots and the Rootmother: their numbers are their own on every floor.
inline constexpr int kDepthHealth = 40;
inline constexpr int kDepthDamage = 40;

struct Room {
    const char *map;                  // godot/maps/<map>.txt
    int waves = 0;                    // 0: the room is clear when what waits in it is gone
    std::array<Wave, kRoomWaves> wave{};
    int roots = 0;                    // snags in the floor ('^' one each, '=' all of them braided); no floor has any
    bool boss = false;                // the Rootmother waits here, or the Miller
    std::array<int, 2> food{};        // carrots and peppers in its chest, besides the ore and compost
};
struct Floor {
    int level;                        // strength of the enemies: health, damage, attackers
    int rooms;
    std::array<Room, kMaxRooms> room;
};
inline constexpr std::array<Floor, kFloorCount> kFloors{{
    {0, 3, {{
        {"cellar_1", 2, {{{4, 0, 0}, {4, 0, 1}}}},
        {"cellar_2", 2, {{{3, 0, 2}, {3, 1, 1}}}},
        {"cellar_3", 2, {{{4, 1, 1}, {4, 2, 2}}}},
    }}},
    {1, 3, {{
        {"cellar_1", 2, {{{3, 0, 0, 1}, {2, 0, 1, 0, 1}}}},
        {"cellar_2", 2, {{{2, 0, 1, 2}, {1, 1, 1, 0, 1}}}},
        {"cellar_3", 2, {{{2, 1, 0, 1, 1}, {0, 2, 1, 1, 2}}}},
    }}},
    {2, 3, {{
        {"cellar_1", 2, {{{1, 0, 1, 1, 1}, {0, 1, 1, 0, 2}}}},
        {"cellar_2", 2, {{{1, 0, 1, 1, 1}, {1, 1, 0, 1, 1}}}},
        {"cellar_3", 2, {{{0, 2, 1, 2, 2}, {0, 3, 2, 1, 3}}}},
    }}},
    {2, 2, {{
        {"cellar_4", 2, {{{2, 1, 0, 1, 1}, {1, 1, 1, 1, 1}}}},
        {"larder", 2, {{{2, 1, 1, 1, 0}, {1, 1, 1, 1, 2}}}, 0, false, {2, 1}},
    }}},
    {0, 1, {{
        {"rootmother", 0, {}, 0, true},
    }}},
}};

// The Drowned Mill, a dungeon of its own beside the cellar (Setup::dungeon), open once the story says so. Floor 1:
// the race, its beams and the first water snails; 2: more water, and the snails between the others; 3: the Miller.
// It opens floor by floor as the cellar does. Its rooms stay in order.
enum class Dungeon : std::uint8_t { Cellar = 0, Mill };
inline constexpr int kDungeonCount = 2;
inline constexpr int kMillFloorCount = 3;
inline constexpr std::array<Floor, kMillFloorCount> kMillFloors{{
    {1, 2, {{
        {"mill_1", 2, {{{2, 0, 0, 0, 0, 1}, {2, 0, 1, 0, 0, 2}}}},
        {"mill_2", 2, {{{3, 0, 0, 0, 1, 1}, {1, 1, 1, 0, 0, 2}}}},
    }}},
    {2, 2, {{
        {"mill_3", 2, {{{2, 0, 1, 1, 0, 2}, {1, 1, 0, 1, 1, 2}}}},
        {"mill_4", 2, {{{2, 1, 0, 0, 1, 2}, {1, 1, 1, 1, 1, 3}}}},
    }}},
    {0, 1, {{
        {"miller", 0, {}, 0, true},
    }}},
}};
constexpr int floor_count(Dungeon dungeon) { return dungeon == Dungeon::Mill ? kMillFloorCount : kFloorCount; }
constexpr const Floor &floor_spec(int depth, Dungeon dungeon = Dungeon::Cellar) {
    return dungeon == Dungeon::Mill ? kMillFloors[static_cast<std::size_t>(depth)] : kFloors[static_cast<std::size_t>(depth)];
}
// Hand-made layouts for the rooms that hold only waves. Once a floor is passed, its later runs shuffle them (see
// room_map in farm.h): what waits in a room stays in the order of kFloors, so every floor still introduces before
// it combines; only the walls, posts and gates around it change. Each has a door ('d') in its top wall, which
// shape_room turns into the chest in a floor's last room, at least 3 gates and at least 2 posts.
inline constexpr std::array<const char *, 5> kLayouts{"cellar_1", "cellar_2", "cellar_3", "cellar_4", "cellar_5"};
// A room whose map may be swapped for another layout: waves and nothing else (no roots, no boss, no food).
constexpr bool shuffles(const Room &room) {
    return room.waves > 0 && room.roots == 0 && !room.boss && room.food[0] + room.food[1] == 0;
}
// Night raids on the field, by strength: that of the first three floors (Setup::raid, with the depth).
inline constexpr int kRaidCount = 3;
inline constexpr std::array<Room, kRaidCount> kRaids{{
    {"raid", 3, {{{3, 0, 0}, {3, 0, 1}, {4, 1, 1}}}},
    {"raid", 3, {{{3, 0, 1}, {2, 1, 0, 1}, {2, 1, 1, 1, 1}}}},
    {"raid", 3, {{{3, 0, 1, 1}, {1, 1, 1, 1, 1}, {2, 2, 1, 1, 1}}}},
}};
// room: from 1. Nothing outside the floor's rooms.
constexpr const Room *room_spec(int depth, int room, Dungeon dungeon = Dungeon::Cellar) {
    if (depth < 0 || depth >= floor_count(dungeon) || room < 1 || room > floor_spec(depth, dungeon).rooms) return nullptr;
    return &floor_spec(depth, dungeon).room[static_cast<std::size_t>(room - 1)];
}
inline constexpr int kBossFloor = kFloorCount - 1;
inline constexpr int kLastTeachingFloor = 2; // returning from its last room opens the next floor; after it, clearing does
// The same for either dungeon: the last floor is the boss's, and clearing the one before it opens that at once.
constexpr int boss_floor(Dungeon dungeon) { return floor_count(dungeon) - 1; }
constexpr int last_teaching_floor(Dungeon dungeon) { return boss_floor(dungeon) - 2; }
static_assert(boss_floor(Dungeon::Cellar) == kBossFloor && last_teaching_floor(Dungeon::Cellar) == kLastTeachingFloor);

// What Ben brings home.
enum class Loot : std::uint8_t { Ore = 0, Compost };
inline constexpr int kLootCount = 2;
struct Drop {
    Loot kind;
    int chance; // basis points
    int count;
};
inline constexpr std::array<Drop, kEnemyKindCount> kDrops{{
    {Loot::Compost, 2500, 1},
    {Loot::Ore, 10000, 2},
    {Loot::Ore, 6000, 1},
    {Loot::Compost, 6000, 1},
    {Loot::Ore, 10000, 1},
    {Loot::Compost, 0, 0},
    {Loot::Ore, 0, 0},
    {Loot::Ore, 10000, 4}, // a snag, when its last root burns
    {Loot::Ore, 0, 0},
    {Loot::Ore, 0, 0},
    {Loot::Ore, 10000, 1},
}};
// Experience for each kind that falls (a root: when it burns away), whatever the floor.
inline constexpr std::array<int, kEnemyKindCount> kXp{2, 6, 3, 4, 4, 3, 60, 12, 80, 0, 5};

inline constexpr std::array<int, kLootCount> kChest{4, 2}; // in the last room
inline constexpr int kDepthOre = 2; // more in the chest for each level
constexpr int chest(Loot kind, int depth, Dungeon dungeon = Dungeon::Cellar) {
    if (dungeon == Dungeon::Mill) depth += kBossFloor - 1; // the Mill goes on where the cellar's chests end
    return kChest[static_cast<std::size_t>(kind)] + (kind == Loot::Ore ? depth * kDepthOre : 0);
}

inline constexpr int kPickupRest = 24;     // steps it lies there before it can be taken
inline constexpr int kPickupReach = 48;    // closer than this it flies to Ben
inline constexpr int kPickupSpeed = px(4);
inline constexpr int kPickupTaken = 8;

// Food he can eat in the cellar, and Iwan's pepper oil: a charge of it oils the blade, and the next strike that
// meets a root lying on the floor sets it alight, as a brazier would (a pinned root and a cold knot too).
enum class Food : std::uint8_t { Carrot = 0, Pepper, Oil, HealthPotion };
inline constexpr int kFoodCount = 4;
inline constexpr int kOilCharges = 3; // in a full flask, cooked from one pepper
inline constexpr int kEatPause = 30;
inline constexpr int kCarrotHeal = 30;
inline constexpr int kPotionHeal = 60;
inline constexpr int kPepperDamage = 50; // percent more, for the rest of the run
// Percent more for each level of the scythe. Every level saves hits that can be counted: +1 an onion
// in two, +2 a turnip in one, +3 a cask in one combo. Smaller steps were not felt at all.
inline constexpr int kLevelDamage = 50;
// From +4 on, for the long run: less each, but on the strongest floors every one still saves some weapon a hit.
inline constexpr int kFirstLevels = 3;
inline constexpr int kLateLevelDamage = 30;
constexpr int level_damage(int level) { // percent more in all
    return level <= kFirstLevels ? level * kLevelDamage : kFirstLevels * kLevelDamage + (level - kFirstLevels) * kLateLevelDamage;
}

// The ember rune, for every weapon: the last light swing of a combo sets what it hits alight. Fire burns a little
// every half second and jumps to whoever comes close, with the time it has left, so it pays to finish the combo and to
// keep them together. Water puts it out. Roots and all that is anchored do not catch: that takes a brazier or oil.
inline constexpr int kBurnSteps = 180;
inline constexpr int kBurnEvery = 30;
inline constexpr int kBurnDamage = 3;
inline constexpr int kBurnReach = 8; // pixels between two bodies

} // namespace bf
