#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "renovation.h"
#include "tile_map.h"
#include "world.h"

namespace bf {

// Everything that lasts from one day to the next: the day, money, things, the field, what is
// repaired. The fight and the walking are in World; a run through the cellar takes a Setup along
// and gives it back at the end.

// Carrots, cabbages and peppers are sold all year; the others come three to a season.
enum class Crop : std::uint8_t {
    Carrot = 0, Cabbage, Pepper, Radish, Peas, Strawberry, Tomato, Cucumber, Corn, Beetroot, Leek, Pumpkin
};
inline constexpr int kCropCount = 12;

// The year has no winter. A season only says which seeds are for sale: what is planted grows on and never dies.
enum class Season : std::uint8_t { Spring = 0, Summer, Autumn };
inline constexpr int kSeasonCount = 3;
inline constexpr int kSeasonDays = 14;
inline constexpr int kAllYear = 3;    // so many crops, the first ones
inline constexpr int kSeasonCrops = 3; // for each season, in order after them
constexpr Season season_of(int day) { return static_cast<Season>((day - 1) / kSeasonDays % kSeasonCount); }

// Oil: charges of pepper oil in Ben's flask (Iwan shows him how to cook it at the stove, see the story).
enum class Item : std::uint8_t {
    CarrotSeed = 0, CabbageSeed, PepperSeed, Compost, Carrot, Cabbage, Pepper, Ore, Oil, Wood, Stone, Egg, Sapling, Apple,
    AppleJam, PickledCabbage, HealthPotion,
    RadishSeed, PeaSeed, StrawberrySeed, TomatoSeed, CucumberSeed, CornSeed, BeetrootSeed, LeekSeed, PumpkinSeed,
    Radish, Peas, Strawberry, Tomato, Cucumber, Corn, Beetroot, Leek, Pumpkin, StrawberryJam, PickledCucumber
};
inline constexpr int kItemCount = 37;

struct CropSpec {
    int days; // watered days until it is ripe
    Item seed, fruit;
};
inline constexpr std::array<CropSpec, kCropCount> kCrops{{
    {2, Item::CarrotSeed, Item::Carrot},   // heals in the cellar
    {3, Item::CabbageSeed, Item::Cabbage}, // only good for money
    {4, Item::PepperSeed, Item::Pepper},   // makes strong in the cellar
    {2, Item::RadishSeed, Item::Radish},         // spring: quick money
    {3, Item::PeaSeed, Item::Peas},              // a soup at the stove
    {4, Item::StrawberrySeed, Item::Strawberry}, // jam in the shed
    {3, Item::TomatoSeed, Item::Tomato},         // summer: with an egg at the stove
    {3, Item::CucumberSeed, Item::Cucumber},     // pickles in the shed
    {5, Item::CornSeed, Item::Corn},             // slow, good money
    {3, Item::BeetrootSeed, Item::Beetroot},     // autumn: a health potion without apples
    {4, Item::LeekSeed, Item::Leek},             // a soup at the stove
    {5, Item::PumpkinSeed, Item::Pumpkin},       // the best price, or a roast
}};
constexpr const CropSpec &spec(Crop crop) { return kCrops[static_cast<std::size_t>(crop)]; }

struct ItemSpec {
    const char *key; // in the save
    int buy;         // 0: not for sale
    int sell;        // 0: nobody wants it
};
inline constexpr std::array<ItemSpec, kItemCount> kItems{{
    {"carrot_seed", 3, 0},
    {"cabbage_seed", 8, 0},
    {"pepper_seed", 12, 0},
    {"compost", 0, 4},
    {"carrot", 0, 8},
    {"cabbage", 0, 20},
    {"pepper", 0, 28},
    {"ore", 0, 6},
    {"oil", 0, 0},
    {"wood", 0, 0},
    {"stone", 0, 0},
    {"egg", 0, 6},
    {"sapling", 30, 0},
    {"apple", 0, 9},
    {"apple_jam", 0, 29},
    {"pickled_cabbage", 0, 54},
    {"health_potion", 0, 0},
    {"radish_seed", 5, 0},
    {"pea_seed", 6, 0},
    {"strawberry_seed", 14, 0},
    {"tomato_seed", 9, 0},
    {"cucumber_seed", 8, 0},
    {"corn_seed", 18, 0},
    {"beetroot_seed", 7, 0},
    {"leek_seed", 12, 0},
    {"pumpkin_seed", 20, 0},
    {"radish", 0, 13},
    {"peas", 0, 19},
    {"strawberry", 0, 32},
    {"tomato", 0, 23},
    {"cucumber", 0, 21},
    {"corn", 0, 43},
    {"beetroot", 0, 20},
    {"leek", 0, 30},
    {"pumpkin", 0, 48},
    {"strawberry_jam", 0, 88},
    {"pickled_cucumber", 0, 57},
}};
constexpr const ItemSpec &spec(Item item) { return kItems[static_cast<std::size_t>(item)]; }
std::optional<Item> find_item(std::string_view key);

// The people of Hollowmere. Friendship is counted in points; its level says what they do for Ben:
// 1 they tell something about themselves, 2 they help him (see where Farm asks for friend_level).
enum class Person : std::uint8_t { Marta = 0, Iwan, Grete, Lo, Tobias, Aas, Quill, Wick };
inline constexpr int kPersonCount = 8;

struct PersonSpec {
    const char *key;
    Item loves;
};
inline constexpr std::array<PersonSpec, kPersonCount> kPeople{{
    {"marta", Item::Ore},
    {"iwan", Item::Carrot},
    {"grete", Item::Pepper},
    {"lo", Item::Cabbage},
    {"tobias", Item::Pepper},
    {"aas", Item::Ore},
    {"quill", Item::Cabbage},
    {"wick", Item::Carrot},
}};
constexpr const PersonSpec &spec(Person person) { return kPeople[static_cast<std::size_t>(person)]; }
std::optional<Person> find_person(std::string_view key);

inline constexpr std::array<int, 2> kFriendLevels{5, 12}; // points
inline constexpr int kPresent = 1; // points
inline constexpr int kLovedPresent = 3;

// Flags are what the story remembers (core/story.h): small letters, digits and _.
bool valid_flag(std::string_view name);

// The scythe at the anvil, from level 0 on.
struct Upgrade {
    int ore, money;
};
// The first three come within the first two weeks. The others are what ore and coins are for after that: about 15 runs
// and a season or two of a good field.
inline constexpr std::array<Upgrade, 10> kUpgrades{{{12, 60}, {28, 150}, {44, 300}, {50, 400}, {56, 500}, {62, 600},
                                                    {68, 750}, {74, 900}, {80, 1100}, {90, 1400}}};
inline constexpr int kMaxWeapon = static_cast<int>(kUpgrades.size());
inline constexpr Upgrade kRunePrice{40, 500};
inline constexpr int kRuneLevel = 3; // the weapons' level before Marta cuts a rune
// What Ben owns, by Weapon: the scythe is his own (no flag), the hammer is Marta's, lent to him, and the sword
// and the spear she forges at the anvil once she has lent the hammer, for ore and coins.
inline constexpr std::array<const char *, kWeaponCount> kWeaponFlags{"", "hammer", "sword", "spear"};
inline constexpr std::array<Upgrade, kWeaponCount> kForge{{{0, 0}, {0, 0}, {10, 40}, {10, 40}}};

inline constexpr int kStepsPerMinute = 40; // of the game: a day from 6:00 to 24:00 takes 12 minutes
inline constexpr int kMorning = 6 * 60;    // minutes
inline constexpr int kEvening = 22 * 60;   // when a run through the cellar ends
inline constexpr int kMidnight = 24 * 60;

inline constexpr int kStartMoney = 30;
inline constexpr int kStartSeeds = 8; // carrots
inline constexpr int kWellPrice = 80;
inline constexpr int kWellBack = 25;  // saved material for each star after the first
inline constexpr int kCan = 12;       // plots the watering can is good for
inline constexpr int kBigCan = 20;    // after Tobias has worked on it
inline constexpr int kGrant = 10;     // coins every morning for a friend of the mayor
inline constexpr int kCarry = 3;      // of each food, taken along into the cellar
// The flags of the skills, by Skill and Active; None has none. A skill that is learned has its skill_ flag; of the
// learned ones of a button, the one with its use_ flag is on it (none: the first learned).
inline constexpr std::array<const char *, kSkillCount> kSkillFlags{"", "skill_blade", "skill_ward", "skill_wild"};
inline constexpr std::array<const char *, kSkillCount> kSkillUses{"", "use_blade", "use_ward", "use_wild"};
inline constexpr std::array<const char *, kActiveCount> kActiveFlags{"",           "skill_counter", "skill_bash",
                                                                     "skill_spores", "skill_bleed",   "skill_thorns",
                                                                     "skill_seedling"};
// Which slot a learned move is on: use_ for R2 (as before there were three), l1_ and l2_.
inline constexpr std::array<std::array<const char *, kActiveCount>, kSlots> kSlotFlags{{
    {"", "use_counter", "use_bash", "use_spores", "use_bleed", "use_thorns", "use_seedling"},
    {"", "l1_counter", "l1_bash", "l1_spores", "l1_bleed", "l1_thorns", "l1_seedling"},
    {"", "l2_counter", "l2_bash", "l2_spores", "l2_bleed", "l2_thorns", "l2_seedling"},
}};
inline constexpr const auto &kActiveUses = kSlotFlags[0];
// Rank 2: rank_<name>; variant B: alt_<name> as well (without it, A).
inline constexpr std::array<const char *, kSkillCount> kSkillNames{"", "blade", "ward", "wild"};
inline constexpr std::array<const char *, kActiveCount> kActiveNames{"", "counter", "bash", "spores", "bleed", "thorns", "seedling"};
// Experience for each level, counted from 0: every level gives a skill point. A run on the first floor brings
// some 30 to 60, the Rootmother 60 on her own.
inline constexpr std::array<int, 8> kLevels{80, 200, 360, 560, 800, 1100, 1450, 1850};

struct Plot {
    int x = 0; // tile
    int y = 0;
    bool planted = false;
    Crop crop = Crop::Carrot;
    int grown = 0; // days
    bool wet = false;

    bool ripe() const { return planted && grown >= spec(crop).days; }
    bool operator==(const Plot &) const = default;
};

enum class Work : std::uint8_t { None, Plant, Water, Feed, Harvest, Chop, BreakRock, Till, PickApples };

// Stamina: every job on the field and in the meadow tires Ben, sleeping makes him fresh again. When it is used up
// he collapses where he stands (Farm::collapse): he wakes at home the next morning, and whoever carried him there
// kept some of his coins. Fighting costs none: the cellar has its own limit, one run a day.
inline constexpr int kStamina = 100;
inline constexpr int kTired = 25; // from here down he is tired, and the HUD says so
// What a job costs, by Work. Chopping and breaking cost it for every blow: a tree takes three, a rock two.
inline constexpr std::array<int, 9> kWorkCost{0, 1, 1, 1, 1, 4, 5, 3, 1};
inline constexpr int kCollapseShare = 5; // he loses a fifth of his coins (Dr. Aas's fee for carrying him home) ...
inline constexpr int kCollapseMost = 50; // ... but never more than this
// Food eaten at home (at the table) gives stamina back, by Item; 0: not eaten there. The peppers are for the cellar.
inline constexpr std::array<int, kItemCount> kFoodStamina{
    0, 0, 0, 0,  // seeds and compost
    15, 20, 0,   // carrot, cabbage, pepper
    0, 0, 0, 0,  // ore, oil, wood, stone
    10, 0, 15,   // egg, sapling, apple
    25, 25, 0,   // apple jam, pickled cabbage, health potion
    0, 0, 0, 0, 0, 0, 0, 0, 0, // the seasons' seeds
    0, 0, 15, 0, 0, 0, 0, 0, 0, // of the seasons' crops only strawberries are eaten raw
    30, 25,      // strawberry jam, pickled cucumbers
};
inline constexpr int kBranches = 3; // Blade, Ward, Wild: Active n belongs to branch (n - 1) % 3

enum class Build : std::uint8_t { None, Path, Fence, Gate, Coop, AppleTree, PreservingShed, Remove };

struct Building {
    const char *key;
    char tile;
    Item material;
    int cost;
};
inline constexpr std::array<Building, 7> kBuildings{{
    {"none", '\\', Item::Wood, 0},
    {"path", ',', Item::Stone, 1},
    {"fence", 'f', Item::Wood, 1},
    {"gate", '\'', Item::Wood, 2},
    {"coop", '(', Item::Wood, 9},
    {"apple_tree", 'T', Item::Sapling, 1},
    {"preserving_shed", 'K', Item::Wood, 12},
}};
inline constexpr int kEggsPerMorning = 2;
inline constexpr int kEggBasket = 6;
inline constexpr int kBigBasket = 12; // once the roof is tight, there is a dry place for eggs
inline constexpr int kAppleYoung = 2;
inline constexpr int kAppleRipe = 4;
inline constexpr int kAppleYield = 2;

enum class Preserve : std::uint8_t { None, Jam, Pickles, StrawberryJam, Cucumbers };
struct PreserveRecipe {
    const char *key;
    Item ingredient;
    int amount;
    Item result;
};
inline constexpr std::array<PreserveRecipe, 5> kPreserves{{
    {"none", Item::Apple, 0, Item::Apple},
    {"jam", Item::Apple, 2, Item::AppleJam},
    {"pickles", Item::Cabbage, 2, Item::PickledCabbage},
    {"strawberry_jam", Item::Strawberry, 2, Item::StrawberryJam},
    {"cucumbers", Item::Cucumber, 2, Item::PickledCucumber},
}};

// What Tobias and Ben can renovate, by Project. Ben does it himself for wood and stone, with a mini-game
// (core/renovation.h), or Tobias does it for coins. Done: the flag fixed_<key>.
//   roof:  meals are cooked at the stove, and the egg basket holds more
//   fence: the second field south of the first one (kSecondField)
//   barn:  a brew makes two potions
//   forge: the anvil at home
struct ProjectSpec {
    const char *key;
    int wood, stone, money;
};
inline constexpr std::array<ProjectSpec, kProjectCount> kProjects{{
    {"roof", 10, 4, 120},
    {"fence", 14, 0, 150},
    {"barn", 12, 6, 180},
    {"forge", 4, 14, 220},
}};
constexpr const ProjectSpec &spec(Project project) { return kProjects[static_cast<std::size_t>(project)]; }
inline constexpr int kStarShare = 5; // each star above the first saves a fifth of the material

// The tiles of the second field, on the grass of the farm map below the first one.
struct Field {
    int x, y, width, height;
    constexpr bool holds(int col, int row) const { return col >= x && col < x + width && row >= y && row < y + height; }
};
inline constexpr Field kSecondField{10, 20, 8, 2};

// Meals, cooked and eaten at once at home, give more stamina than what goes into them.
struct MealSpec {
    Item first;
    int first_count;
    Item second;
    int second_count; // 0: there is only the first
    int stamina;
};
inline constexpr std::array<MealSpec, 7> kMeals{{
    {Item::Egg, 2, Item::Egg, 0, 45},        // omelette
    {Item::Carrot, 1, Item::Cabbage, 1, 60}, // stew
    {Item::Apple, 2, Item::Apple, 0, 45},    // baked apples
    {Item::Peas, 2, Item::Peas, 0, 55},      // pea soup
    {Item::Tomato, 2, Item::Egg, 1, 70},     // tomatoes and egg
    {Item::Leek, 1, Item::Carrot, 1, 65},    // leek soup
    {Item::Pumpkin, 1, Item::Pumpkin, 0, 75}, // roast pumpkin
}};

// What a health potion is brewed from at the barn.
struct BrewSpec {
    Item first;
    int first_count;
    Item second;
    int second_count; // 0: there is only the first
};
inline constexpr std::array<BrewSpec, 2> kBrews{{
    {Item::Carrot, 1, Item::Apple, 1},
    {Item::Beetroot, 2, Item::Beetroot, 0},
}};

// Night raids: from dusk on Ben can ring the bell by the field, once a day. What comes up is fought in an arena
// of its own (raid.txt, kRaids in combat.h). A win brings coins and what the enemies drop; a defeat brings neither.
// The crops are never at stake.
inline constexpr int kDusk = 18 * 60;
inline constexpr int kRaidEnd = 23 * 60;
inline constexpr std::array<int, kRaidCount> kRaidCoins{40, 60, 90};

class Farm {
public:
    static constexpr int kSaveVersion = 16;

    // A new game. The field is the soil on the map with what grows there.
    void start(const TileMap &map);

    // One step of the clock; true when it is midnight and Ben has to sleep.
    bool step();
    void sleep(); // until the next morning, with full stamina. Living wood that was planted has grown into a hedge then

    int stamina() const { return stamina_; }
    bool exhausted() const { return stamina_ == 0; } // no more work today: he collapses
    // He collapses and wakes at home the next morning, as after sleep(); returns the coins he lost. Sets the flag
    // today_collapsed, for the story, which tells who carried him home.
    void ripen(); // debug: everything sown is ripe
    int collapse();
    bool can_eat(Item item) const; // food he has, and he is not fully rested
    bool eat(Item item);           // at home: kFoodStamina, up to full

    // The first crop that was left ripe overnight: the cat paws at it (see the story's flag cat_home).
    std::optional<std::pair<int, int>> missed_crop() const;

    int water() const { return water_; } // left in the can
    int can_size() const { return friend_level(Person::Tobias) >= 2 ? kBigCan : kCan; }
    void fill_can() { water_ = can_size(); }
    // The pump from the Miller's wheel (flag irrigation, a night after the story's pump_promised) waters both fields
    // every morning, and what is sown there. The meadow's plots are too far up: they still want the can.
    bool irrigated(int x, int y) const { return flag("irrigation") && find_plot(x, y) && !meadow_.contains({x, y}); }
    bool thirsty(int x, int y) const; // something grows here that still wants water today

    // What the tool would do here with this item in hand. Without water there is no watering, and an exhausted
    // Ben does nothing at all.
    Work work_at(int x, int y, Item in_hand) const;
    // Does it, and it costs stamina (kWorkCost); the last job may take more than is left. With `only`, nothing
    // else than this: holding the button must not go on to the next job.
    Work work(int x, int y, Item in_hand, Work only = Work::None);
    char meadow_tile(int x, int y) const;
    bool can_build(int x, int y, Build piece) const;
    bool build(int x, int y, Build piece);
    bool has_coop() const { return has_building(Build::Coop); }
    bool has_preserving_shed() const { return has_building(Build::PreservingShed); }
    int coop_eggs() const { return coop_eggs_; }
    int collect_eggs();
    int apple_stage(int x, int y) const; // -1 outside the orchard, 0 young, 1 leafy, 2 bearing fruit
    bool raining() const { return day_ >= 5 && (day_ % 8 == 5 || day_ % 8 == 0); }
    Preserve preserve_batch() const { return preserve_batch_; }
    bool preserves_ready() const { return preserve_batch_ != Preserve::None && day_ >= preserve_ready_day_; }
    bool can_preserve(Preserve recipe) const;
    bool start_preserves(Preserve recipe);
    std::optional<Item> collect_preserves();
    bool renovated(Project project) const { return flag(std::string("fixed_") + spec(project).key); }
    bool can_renovate(Project project) const; // not done, and the material is there
    bool renovate(Project project, int stars); // 1 to 3
    bool can_hire(Project project) const; // not done, he has met Tobias and can pay
    bool hire(Project project);
    bool can_cook(int meal) const;
    bool cook(int meal);
    int egg_basket() const { return renovated(Project::Roof) ? kBigBasket : kEggBasket; }
    int brew_yield() const { return renovated(Project::Barn) ? 2 : 1; }

    bool can_brew_health_potion(int brew = 0) const; // by kBrews
    bool brew_health_potion(int brew = 0);

    Season season() const { return season_of(day_); }
    bool for_sale(Item item) const; // it has a price, and a season's seeds are in season
    int buy_price(Item item, int count) const;  // 0: not for sale. Grete's friends pay less
    int sell_price(Item item, int count) const; // Lo's friends get more
    bool buy(Item item, int count);
    bool sell(Item item, int count);
    int sell_offer(Item item) const; // how many are sold at once: food for the next run stays

    bool can_repair_well() const { return !well_ && flag("winch_parts") && money_ >= kWellPrice; } // parts: from Marta
    bool repair_well(int stars); // 1 to 3
    std::optional<Upgrade> next_upgrade() const; // cheaper for Marta's friends; nothing at the last level
    bool upgrade_weapon();                       // the level counts for every weapon
    bool has(Weapon weapon) const { return weapon == Weapon::Scythe || flag(kWeaponFlags[static_cast<std::size_t>(weapon)]); }
    // What Marta asks to forge it; nothing for what she does not forge, before she lent the hammer, or what he has.
    // Cheaper for her friends, as the upgrades are.
    std::optional<Upgrade> forge_price(Weapon weapon) const;
    bool forge(Weapon weapon);
    // The ember rune (flag rune_ember): Marta cuts it once the weapons are at +3, and it is on every weapon at once.
    bool has_ember() const { return flag("rune_ember"); }
    std::optional<Upgrade> rune_price() const; // nothing before that, or once he has it
    bool carve_rune();
    bool hold(Weapon weapon); // takes it along from now on; false if he does not have it
    Weapon held() const { return held_; }

    // Skills are flags, so the story can take them back (Dr. Aas does, for a price): skill_blade, skill_ward,
    // skill_wild for the rope (R1), skill_counter, skill_bash, skill_spores for R2. Points: the first comes with
    // the first cleared room (flag skill_point), one more with each level of experience.
    Skill skill() const;   // on R1: what the rope does when it lands
    Active active() const { return slots()[0]; } // on R2
    // The moves on R2, L1, L2. A learned move that is on no slot, while R2 has none, is on R2.
    std::array<Active, kSlots> slots() const;
    // Puts a learned move on a slot (0: R2, 1: L1, 2: L2). What was there takes the place the move left, or, if
    // it was on none, is put away.
    bool put(Active active, int slot);
    // Rank 2: None while it is rank 1 (or not learned).
    Variant variant(Skill skill) const;
    Variant variant(Active active) const;
    // A point raises a learned skill to rank 2 with this variant; at rank 2 it only swaps the variant, for free.
    bool choose(Skill skill, Variant variant);
    bool choose(Active active, Variant variant);
    bool knows(Skill skill) const { return skill != Skill::None && flag(kSkillFlags[static_cast<std::size_t>(skill)]); }
    bool knows(Active active) const { return active != Active::None && flag(kActiveFlags[static_cast<std::size_t>(active)]); }
    int skill_points() const; // not spent yet
    bool learn(Skill skill);  // false without a free point or if he knows it; puts it on its button
    // The skill tree: a branch's first move (Counter, Bash, Spores) needs its rope skill (Blade, Ward, Wild),
    // its second move (Bleed, Thorns, Seedling) the first move. Moves learned before there were locks stay.
    struct Needs {
        Skill skill = Skill::None;
        Active active = Active::None;
    };
    Needs needs(Active active) const;
    bool unlocked(Active active) const; // what it needs is learned
    bool learn(Active active);          // also false while it is locked
    bool use(Skill skill);    // puts a learned one on its button
    bool use(Active active); // puts it on R2
    void forget_skills();    // all of them, their ranks and buttons: the points are free again

    // Special attacks: damage of each weapon's blows that landed, in all; at kSpecialMastery he knows its special.
    int mastery(Weapon weapon) const { return mastery_[static_cast<std::size_t>(weapon)]; }
    bool knows_special(Weapon weapon) const { return mastery(weapon) >= kSpecialMastery; }
    // The second one, at kSecondMastery. The bag chooses which of the two a full bar makes (flag second_<weapon>).
    bool knows_second(Weapon weapon) const { return mastery(weapon) >= kSecondMastery; }
    bool uses_second(Weapon weapon) const;
    bool choose_special(Weapon weapon, bool second); // false if he does not know it

    int xp() const { return xp_; }
    int level() const; // from 0
    // Experience of this level so far and needed for the next; at the last level both are 0.
    std::pair<int, int> level_progress() const;

    bool flag(const std::string &name) const { return flags_.contains(name); }
    void set_flag(const std::string &name, bool on);
    // What the story can ask for: money, day, weapon, well (0 or 1), ripe (plots), skill (0 or 1: anything learned),
    // missed (plots left ripe overnight),
    // skill_points, level, xp,
    // depth (the deepest open floor, from 0), an item, level_<person>.
    // Else nothing.
    std::optional<int> value(std::string_view name) const;

    int friendship(Person person) const { return friends_[static_cast<std::size_t>(person)]; }
    int friend_level(Person person) const;
    void befriend(Person person, int points) { friends_[static_cast<std::size_t>(person)] += points; }
    // Once a day for each person; seeds and compost are no presents. Returns the points, 0 if it was not possible.
    int give_present(Person person, Item item);
    bool can_give(Person person, Item item) const;

    bool can_descend() const { return well_ && !descended_; }
    int carry() const { return kCarry + (friend_level(Person::Iwan) >= 2); } // of each food; Iwan packs it well
    // Takes food along; depth: the floor, at most depth(). A floor already passed (below depth()) shuffles its
    // rooms by the day (Setup::layout), so a reload in the morning finds the same rooms; the newest is in order.
    Setup begin_run(int depth = 0, Dungeon dungeon = Dungeon::Cellar);
    // The Drowned Mill: the story opens it (flag mill_open), at the well beside the cellar. Its deepest open floor,
    // from 0, is in the flags mill_2 and mill_3; beating the Miller sets beat_miller.
    bool mill_open() const { return flag("mill_open"); }
    int mill_depth() const { return flag("mill_3") ? 2 : flag("mill_2") ? 1 : 0; }
    // Puts everything back. With a death half of the loot is lost, for friends of Dr. Aas a quarter. Coming
    // back from the last room of floors 1 to 3 opens the next one; clearing floor 4 opens the Rootmother's, also
    // with a death afterwards. A cleared room gives the first skill point, also after a death. Beating her sets
    // the flag beat_rootmother. Experience and the held weapon's mastery count also after a death.
    void end_run(const Setup &left, bool died);
    // The bell answers from dusk on, once a day, when he has cleared a room of the cellar and so knows how to fight.
    bool knows_raids() const { return flag("skill_point"); }
    bool can_raid() const { return knows_raids() && minute_ >= kDusk && !flag("today_raid"); }
    int raid_level() const { return std::min(depth_, kRaidCount - 1); }
    Setup begin_raid(); // takes food along as begin_run does
    int end_raid(const Setup &left, bool won); // the coins he got
    int depth() const { return depth_; } // the deepest floor of the cellar that is open
    int kept_after_defeat(int number) const; // of the loot he had on him

    int day() const { return day_; }
    int minute() const { return minute_; }
    int money() const { return money_; }
    int count(Item item) const { return items_[static_cast<std::size_t>(item)]; }
    int weapon() const { return weapon_; }
    bool well() const { return well_; }
    bool descended() const { return descended_; }
    const std::vector<Plot> &plots() const { return plots_; }

    std::string save() const;
    // Returns an empty string, or the problem (then nothing changes). Plots that are no longer
    // on soil or reclaimed meadow are dropped. New ones start empty.
    std::string load(std::string_view text, const TileMap &map);

    void add(Item item, int count) { items_[static_cast<std::size_t>(item)] += count; }
    void add_money(int amount) { money_ += amount; }

    bool operator==(const Farm &) const = default;

private:
    struct Meadow {
        char original;
        int hits; // positive while obstructed, 0 for grass, -1 for tilled soil
        Build building = Build::None;
        int apple_days = 0;
        bool operator==(const Meadow &) const = default;
    };
    Setup pack(); // what he takes along into a fight
    void unpack(const Setup &left); // the food that is left, experience and mastery
    void start_meadow(const TileMap &map);
    bool has_building(Build piece) const;
    void water_by_itself(); // rain and the pump
    void add_plot(int x, int y);
    void find_second_field(const TileMap &map);
    void open_second_field();
    std::vector<std::pair<int, int>> second_field_; // from the map
    std::map<std::pair<int, int>, Meadow> meadow_;
    int coop_eggs_ = 0;
    Preserve preserve_batch_ = Preserve::None;
    int preserve_ready_day_ = 0;

    const Plot *find_plot(int x, int y) const;
    Plot *find_plot(int x, int y);

    int day_ = 1;
    int minute_ = kMorning;
    int steps_ = 0; // of this minute
    int money_ = 0;
    std::array<int, kItemCount> items_{};
    int weapon_ = 0;
    Weapon held_ = Weapon::Scythe;
    int xp_ = 0;
    std::array<int, kWeaponCount> mastery_{};
    bool well_ = false;
    int water_ = kCan;
    int stamina_ = kStamina;
    int depth_ = 0;
    bool descended_ = false; // today
    std::vector<Plot> plots_;
    std::set<std::string> flags_;
    std::array<int, kPersonCount> friends_{};
};

// The farm's map as the story has changed it. The field's fence has a broken stretch ('-'). Living wood from the
// Rootmother's basket, planted along it (flag wood_planted, set by the story), grows into a hedge over night
// (fence_grown, see Farm::sleep): ')'. Once the story has cut the little gate (flag gate), the middle tile of the
// stretch is the gate: '/'.
std::string shape_farm(const Farm &farm, std::string_view map);
// Where the pump stands then, on the bank between the pond and the field: '|', as a frame of the mill (all letters
// are taken).
inline constexpr int kPumpX = 20;
inline constexpr int kPumpY = 17;

// Behind the door of a cleared room: the next room of the floor; after the last room of floor 4, her floor.
// room 0 if there is no door.
Setup next_room(const Setup &now);

// The name of the map of the room setup is in (godot/maps/<name>.txt); empty outside the cellar's rooms. With
// setup.layout 0 it is the room's own map in kFloors. Otherwise the rooms of the floor that hold only waves
// (shuffles) take layouts from kLayouts, shuffled by layout and floor, no layout twice on one floor.
std::string room_map(const Setup &setup);
// The raid's arena: the mended fence gives Ben rails there, to hitch to and for casks to run into.
std::string shape_raid(const Farm &farm, std::string_view map);
// A room's map as it is loaded: the door in the top wall ('d') becomes the chest ('k') where no door leads on.
std::string shape_room(std::string_view map, const Setup &setup);

} // namespace bf
