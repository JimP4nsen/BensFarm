// The farm. The save is text, one item per line, the first word says what it is:
//   bensfarm 4                 version
//   day 3
//   money 45
//   weapon 1
//   held hammer                the weapon he takes along: scythe, hammer, sword, spear
//   well 1
//   water 7                    left in the can
//   depth 1                    open floors of the cellar after the first (before M5b: levels, the same numbers)
//   xp 140                     experience
//   mastery scythe 1200        damage of a weapon's blows that landed (only those above 0)
//   item carrot_seed 8
//   plot 5 14 carrot 1 0       x, y, what grows there (or -), days grown, wet
//   flag met_marta             what the story remembers
//   friend marta 7             points
//   end
// The game is saved in the morning only, so there is no time in it.
// Version history:
//   1: M2
//   2: M3: flag, friend
//   3: water, depth
//   4: held (before: the scythe)
//   5: xp (before: none)
//   6: mastery (before: none)
// When the format changes, raise Farm::kSaveVersion, keep reading the older versions, and keep
// a save of each version in tests/saves.

#include "farm.h"

#include <algorithm>
#include <sstream>
#include <utility>

namespace bf {

namespace {

constexpr std::array<std::string_view, kWeaponCount> kWeaponKeys{"scythe", "hammer", "sword", "spear"};

constexpr int kMaxNumber = 1'000'000'000;

const char *crop_key(Crop crop) { return spec(spec(crop).fruit).key; }

constexpr std::string_view kToday = "today_"; // flags that start with it are forgotten over night

std::string present_flag(Person person) { return std::string(kToday) + "present_" + spec(person).key; }

std::vector<Plot> soil_of(const TileMap &map) {
    std::vector<Plot> plots;
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            if (!map.soil(x, y)) continue;
            Plot plot;
            plot.x = x;
            plot.y = y;
            plots.push_back(plot);
        }
    }
    return plots;
}

template <typename T, typename Specs>
std::optional<T> find_key(const Specs &specs, std::string_view key) {
    const auto it = std::find_if(specs.begin(), specs.end(), [key](const auto &s) { return key == s.key; });
    if (it == specs.end()) return {};
    return static_cast<T>(it - specs.begin());
}

} // namespace

std::optional<Item> find_item(std::string_view key) { return find_key<Item>(kItems, key); }
std::optional<Person> find_person(std::string_view key) { return find_key<Person>(kPeople, key); }

bool valid_flag(std::string_view name) {
    return !name.empty() && std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    });
}

void Farm::start(const TileMap &map) {
    *this = Farm{};
    money_ = kStartMoney;
    add(Item::CarrotSeed, kStartSeeds);
    plots_ = soil_of(map);
    for (Plot &plot : plots_) {
        const char tile = map.at(plot.x, plot.y);
        plot.wet = tile == 'm';
        plot.planted = tile == 'c' || tile == 'l' || tile == 'p';
        plot.crop = tile == 'l' ? Crop::Cabbage : Crop::Carrot;
        if (plot.planted) plot.grown = tile == 'p' ? 1 : spec(plot.crop).days;
    }
}

bool Farm::step() {
    if (minute_ < kMidnight && ++steps_ >= kStepsPerMinute) {
        steps_ = 0;
        ++minute_;
    }
    return minute_ >= kMidnight;
}

void Farm::sleep() {
    for (Plot &plot : plots_) {
        if (plot.planted && plot.wet && !plot.ripe()) ++plot.grown;
        plot.wet = false;
    }
    if (friend_level(Person::Quill) >= 2) money_ += kGrant;
    if (friend_level(Person::Wick) >= 2) add(Item::Compost, 1); // Wick finds it, better not to ask where
    if (flag("wood_planted")) set_flag("fence_grown", true);
    ++day_;
    minute_ = kMorning;
    steps_ = 0;
    descended_ = false;
    std::erase_if(flags_, [](const std::string &flag) { return flag.starts_with(kToday); });
}

// --- The field -----------------------------------------------------------------

const Plot *Farm::find_plot(int x, int y) const {
    const auto it = std::find_if(plots_.begin(), plots_.end(), [=](const Plot &p) { return p.x == x && p.y == y; });
    return it == plots_.end() ? nullptr : &*it;
}

Plot *Farm::find_plot(int x, int y) {
    return const_cast<Plot *>(std::as_const(*this).find_plot(x, y));
}

Work Farm::work_at(int x, int y, Item in_hand) const {
    const Plot *plot = find_plot(x, y);
    if (!plot) return Work::None;
    if (plot->ripe()) return Work::Harvest;
    if (!plot->planted) {
        const bool is_seed =
            std::any_of(kCrops.begin(), kCrops.end(), [=](const CropSpec &c) { return c.seed == in_hand; });
        return is_seed && count(in_hand) > 0 ? Work::Plant : Work::None;
    }
    if (in_hand == Item::Compost && count(Item::Compost) > 0) return Work::Feed;
    return plot->wet || water_ == 0 ? Work::None : Work::Water;
}

bool Farm::thirsty(int x, int y) const {
    const Plot *plot = find_plot(x, y);
    return plot && plot->planted && !plot->ripe() && !plot->wet;
}

Work Farm::work(int x, int y, Item in_hand, Work only) {
    const Work what = work_at(x, y, in_hand);
    if (what == Work::None || (only != Work::None && what != only)) return Work::None;
    Plot &plot = *find_plot(x, y);
    switch (what) {
    case Work::Plant:
        plot.planted = true;
        plot.grown = 0;
        for (std::size_t i = 0; i < kCrops.size(); ++i) {
            if (kCrops[i].seed == in_hand) plot.crop = static_cast<Crop>(i);
        }
        add(in_hand, -1);
        break;
    case Work::Water:
        plot.wet = true;
        --water_;
        break;
    case Work::Feed: // a day's growth at once
        ++plot.grown;
        add(Item::Compost, -1);
        break;
    case Work::Harvest:
        add(spec(plot.crop).fruit, 1);
        plot.planted = false;
        plot.grown = 0;
        break;
    case Work::None:
        break;
    }
    return what;
}

// --- Trade and repairs ---------------------------------------------------------

int Farm::buy_price(Item item, int number) const {
    const int price = spec(item).buy * number;
    return friend_level(Person::Grete) >= 2 ? (price * 4 + 4) / 5 : price;
}

int Farm::sell_price(Item item, int number) const {
    const int price = spec(item).sell * number;
    return friend_level(Person::Lo) >= 2 ? price * 11 / 10 : price;
}

bool Farm::buy(Item item, int number) {
    const int price = buy_price(item, number);
    if (price <= 0 || money_ < price) return false;
    money_ -= price;
    add(item, number);
    return true;
}

int Farm::sell_offer(Item item) const {
    const int have = count(item);
    if (spec(item).sell == 0) return 0;
    if (item == Item::Ore || item == Item::Compost) return std::min(have, 1);
    const bool food = item == Item::Carrot || item == Item::Pepper;
    return food && have > carry() ? have - carry() : have;
}

bool Farm::sell(Item item, int number) {
    if (number <= 0 || spec(item).sell == 0 || count(item) < number) return false;
    add(item, -number);
    money_ += sell_price(item, number);
    return true;
}

bool Farm::repair_well(int stars) {
    if (!can_repair_well()) return false;
    money_ -= kWellPrice - (std::clamp(stars, 1, 3) - 1) * kWellBack;
    well_ = true;
    return true;
}

std::optional<Upgrade> Farm::next_upgrade() const {
    if (weapon_ >= kMaxWeapon) return {};
    Upgrade price = kUpgrades[static_cast<std::size_t>(weapon_)];
    if (friend_level(Person::Marta) >= 2) price.money = price.money * 3 / 4;
    return price;
}

bool Farm::upgrade_weapon() {
    const std::optional<Upgrade> price = next_upgrade();
    if (!price || count(Item::Ore) < price->ore || money_ < price->money) return false;
    add(Item::Ore, -price->ore);
    money_ -= price->money;
    ++weapon_;
    return true;
}

std::optional<Upgrade> Farm::forge_price(Weapon weapon) const {
    Upgrade price = kForge[static_cast<std::size_t>(weapon)];
    if (price.ore == 0 || !flag("hammer") || has(weapon)) return {};
    if (friend_level(Person::Marta) >= 2) price.money = price.money * 3 / 4;
    return price;
}

bool Farm::forge(Weapon weapon) {
    const std::optional<Upgrade> price = forge_price(weapon);
    if (!price || count(Item::Ore) < price->ore || money_ < price->money) return false;
    add(Item::Ore, -price->ore);
    money_ -= price->money;
    set_flag(kWeaponFlags[static_cast<std::size_t>(weapon)], true);
    return true;
}

bool Farm::hold(Weapon weapon) {
    if (!has(weapon)) return false;
    held_ = weapon;
    return true;
}

// --- Skills ----------------------------------------------------------------------

namespace {

// Of the learned skills of one button: the one in use, else the first learned, else none.
template <std::size_t N>
int on_button(const Farm &farm, const std::array<const char *, N> &learned, const std::array<const char *, N> &uses) {
    int first = 0;
    for (std::size_t i = 1; i < N; ++i) {
        if (!farm.flag(learned[i])) continue;
        if (farm.flag(uses[i])) return static_cast<int>(i);
        if (first == 0) first = static_cast<int>(i);
    }
    return first;
}

std::string rank_flag(const char *name) { return std::string("rank_") + name; }
std::string alt_flag(const char *name) { return std::string("alt_") + name; }

template <std::size_t N>
int count_learned(const Farm &farm, const std::array<const char *, N> &learned) {
    return static_cast<int>(std::count_if(learned.begin() + 1, learned.end(), [&farm](const char *f) { return farm.flag(f); }));
}

template <std::size_t N>
void put_on_button(Farm &farm, const std::array<const char *, N> &uses, std::size_t chosen) {
    for (std::size_t i = 1; i < N; ++i) farm.set_flag(uses[i], i == chosen);
}

} // namespace

Skill Farm::skill() const { return static_cast<Skill>(on_button(*this, kSkillFlags, kSkillUses)); }

std::array<Active, kSlots> Farm::slots() const {
    std::array<Active, kSlots> on{};
    std::array<bool, kActiveCount> placed{};
    for (std::size_t slot = 0; slot < kSlots; ++slot) {
        for (std::size_t i = 1; i < kActiveCount; ++i) {
            if (!flag(kActiveFlags[i]) || !flag(kSlotFlags[slot][i]) || placed[i]) continue;
            on[slot] = static_cast<Active>(i);
            placed[i] = true;
            break;
        }
    }
    for (std::size_t i = 1; i < kActiveCount && on[0] == Active::None; ++i) {
        if (flag(kActiveFlags[i]) && !placed[i]) on[0] = static_cast<Active>(i);
    }
    return on;
}

bool Farm::put(Active active, int slot) {
    if (!knows(active) || slot < 0 || slot >= kSlots) return false;
    const auto before = slots();
    for (std::size_t s = 0; s < kSlots; ++s) {
        for (std::size_t i = 1; i < kActiveCount; ++i) set_flag(kSlotFlags[s][i], false);
    }
    // The others stay where they were, written down now. What was on this slot swaps places with the move, if
    // the move was on another slot; otherwise it is put away.
    std::array<Active, kSlots> after = before;
    const auto from = std::find(before.begin(), before.end(), active);
    if (from != before.end()) *(after.begin() + (from - before.begin())) = before[static_cast<std::size_t>(slot)];
    after[static_cast<std::size_t>(slot)] = active;
    for (std::size_t s = 0; s < kSlots; ++s) {
        if (after[s] != Active::None) set_flag(kSlotFlags[s][static_cast<std::size_t>(after[s])], true);
    }
    // A move left on no slot comes back on R2 by itself if R2 is left empty (see slots()).
    return true;
}

namespace {


Variant variant_of(const Farm &farm, bool known, const char *name) {
    if (!known || !farm.flag(rank_flag(name))) return Variant::None;
    return farm.flag(alt_flag(name)) ? Variant::B : Variant::A;
}

bool choose_variant(Farm &farm, bool known, const char *name, Variant variant) {
    if (!known || variant == Variant::None) return false;
    if (!farm.flag(rank_flag(name))) {
        if (farm.skill_points() <= 0) return false;
        farm.set_flag(rank_flag(name), true);
    }
    farm.set_flag(alt_flag(name), variant == Variant::B);
    return true;
}

} // namespace

Variant Farm::variant(Skill skill) const {
    return variant_of(*this, knows(skill), kSkillNames[static_cast<std::size_t>(skill)]);
}
Variant Farm::variant(Active active) const {
    return variant_of(*this, knows(active), kActiveNames[static_cast<std::size_t>(active)]);
}
bool Farm::choose(Skill skill, Variant variant) {
    return choose_variant(*this, knows(skill), kSkillNames[static_cast<std::size_t>(skill)], variant);
}
bool Farm::choose(Active active, Variant variant) {
    return choose_variant(*this, knows(active), kActiveNames[static_cast<std::size_t>(active)], variant);
}

void Farm::forget_skills() {
    for (std::size_t i = 1; i < kSkillCount; ++i) {
        for (const std::string &name : {std::string(kSkillFlags[i]), std::string(kSkillUses[i]), rank_flag(kSkillNames[i]),
                                        alt_flag(kSkillNames[i])}) {
            set_flag(name, false);
        }
    }
    for (std::size_t i = 1; i < kActiveCount; ++i) {
        set_flag(kActiveFlags[i], false);
        set_flag(rank_flag(kActiveNames[i]), false);
        set_flag(alt_flag(kActiveNames[i]), false);
        for (std::size_t slot = 0; slot < kSlots; ++slot) set_flag(kSlotFlags[slot][i], false);
    }
}

int Farm::skill_points() const {
    int ranks = 0;
    for (std::size_t i = 1; i < kSkillCount; ++i) ranks += variant(static_cast<Skill>(i)) != Variant::None;
    for (std::size_t i = 1; i < kActiveCount; ++i) ranks += variant(static_cast<Active>(i)) != Variant::None;
    return (flag("skill_point") ? 1 : 0) + level() - count_learned(*this, kSkillFlags) - count_learned(*this, kActiveFlags) - ranks;
}

bool Farm::learn(Skill skill) {
    if (skill == Skill::None || knows(skill) || skill_points() <= 0) return false;
    set_flag(kSkillFlags[static_cast<std::size_t>(skill)], true);
    set_flag(rank_flag(kSkillNames[static_cast<std::size_t>(skill)]), false);
    set_flag(alt_flag(kSkillNames[static_cast<std::size_t>(skill)]), false);
    return use(skill);
}

bool Farm::learn(Active active) {
    if (active == Active::None || knows(active) || skill_points() <= 0) return false;
    const auto before = slots();
    set_flag(kActiveFlags[static_cast<std::size_t>(active)], true);
    const char *name = kActiveNames[static_cast<std::size_t>(active)];
    set_flag(rank_flag(name), false); // a rank from before it was forgotten does not come back
    set_flag(alt_flag(name), false);
    // Onto the first free slot; with all three taken it waits in the bag.
    for (std::size_t s = 0; s < kSlots; ++s) {
        if (before[s] == Active::None) return put(active, static_cast<int>(s));
    }
    return put(before[0], 0); // writes the slots down, so the new one does not take R2 by itself
}

bool Farm::use(Skill skill) {
    if (!knows(skill)) return false;
    put_on_button(*this, kSkillUses, static_cast<std::size_t>(skill));
    return true;
}

bool Farm::use(Active active) { return put(active, 0); }

int Farm::level() const {
    return static_cast<int>(std::count_if(kLevels.begin(), kLevels.end(), [this](int needed) { return xp_ >= needed; }));
}

std::pair<int, int> Farm::level_progress() const {
    const int now = level();
    if (now >= static_cast<int>(kLevels.size())) return {0, 0};
    const int from = now == 0 ? 0 : kLevels[static_cast<std::size_t>(now - 1)];
    return {xp_ - from, kLevels[static_cast<std::size_t>(now)] - from};
}

// --- Story and people ----------------------------------------------------------

void Farm::set_flag(const std::string &name, bool on) {
    if (on) {
        flags_.insert(name);
    } else {
        flags_.erase(name);
    }
}

std::optional<int> Farm::value(std::string_view name) const {
    if (name == "money") return money_;
    if (name == "day") return day_;
    if (name == "weapon") return weapon_;
    if (name == "well") return well_;
    if (name == "depth") return depth_;
    if (name == "skill") return skill() != Skill::None || active() != Active::None;
    if (name == "level") return level();
    if (name == "xp") return xp_;
    if (name == "skill_points") return std::max(0, skill_points());
    if (name == "ripe") return static_cast<int>(std::count_if(plots_.begin(), plots_.end(), [](const Plot &p) { return p.ripe(); }));
    if (const auto item = find_item(name)) return count(*item);
    constexpr std::string_view kLevel = "level_";
    if (name.starts_with(kLevel)) {
        if (const auto person = find_person(name.substr(kLevel.size()))) return friend_level(*person);
    }
    return {};
}

int Farm::friend_level(Person person) const {
    return static_cast<int>(std::count_if(kFriendLevels.begin(), kFriendLevels.end(),
                                          [points = friendship(person)](int needed) { return points >= needed; }));
}

bool Farm::can_give(Person person, Item item) const {
    return count(item) > 0 && item >= Item::Carrot && item != Item::Oil && !flag(present_flag(person));
}

int Farm::give_present(Person person, Item item) {
    if (!can_give(person, item)) return 0;
    const int points = spec(person).loves == item ? kLovedPresent : kPresent;
    add(item, -1);
    befriend(person, points);
    set_flag(present_flag(person), true);
    return points;
}

// --- The cellar ----------------------------------------------------------------

Setup Farm::begin_run(int depth) {
    Setup setup;
    setup.depth = std::clamp(depth, 0, depth_);
    setup.room = 1;
    setup.layout = setup.depth < depth_ ? static_cast<std::uint32_t>(day_) : 0u;
    setup.weapon = weapon_;
    setup.held = held_;
    setup.skill = skill();
    setup.slots = slots();
    setup.skill_variant = variant(skill());
    for (std::size_t i = 1; i < kActiveCount; ++i) setup.variants[i] = variant(static_cast<Active>(i));
    setup.special = knows_special(held_);
    setup.food = {std::min(carry(), count(Item::Carrot)), std::min(carry(), count(Item::Pepper)),
                  std::min(kOilCharges, count(Item::Oil))};
    add(Item::Carrot, -setup.food[0]);
    add(Item::Pepper, -setup.food[1]);
    add(Item::Oil, -setup.food[2]);
    descended_ = true;
    return setup;
}

int Farm::kept_after_defeat(int number) const {
    return friend_level(Person::Aas) >= 2 ? (number * 3 + 3) / 4 : (number + 1) / 2;
}

void Farm::end_run(const Setup &left, bool died) {
    add(Item::Carrot, left.food[0]);
    add(Item::Pepper, left.food[1]);
    add(Item::Oil, left.food[2]);
    xp_ += std::max(0, left.xp); // learned is learned, also in a defeat
    mastery_[static_cast<std::size_t>(left.held)] += std::max(0, left.mastery);
    const auto kept = [=, this](int number) { return died ? kept_after_defeat(number) : number; };
    add(Item::Ore, kept(left.loot[static_cast<std::size_t>(Loot::Ore)]));
    add(Item::Compost, kept(left.loot[static_cast<std::size_t>(Loot::Compost)]));
    // Floors 1 to 3 open the next one when he comes home from their last room. Clearing floor 4 opens her floor at
    // once, also when he falls afterwards; going on down to her, he has been there.
    const bool home_from_last = !died && left.room == floor_spec(left.depth).rooms;
    if (home_from_last && left.depth == depth_ && left.depth <= kLastTeachingFloor) ++depth_;
    if (left.depth > kLastTeachingFloor && (left.cleared >= floor_spec(left.depth).rooms || left.depth == kBossFloor)) {
        depth_ = std::max(depth_, kBossFloor);
    }
    if (left.cleared > 0 || left.depth == kBossFloor) set_flag("skill_point", true);
    if (left.depth == kBossFloor && left.cleared > 0) set_flag("beat_rootmother", true);
    minute_ = std::max(minute_, kEvening);
    steps_ = 0;
}

Setup next_room(const Setup &now) {
    Setup next = now;
    if (now.room < floor_spec(now.depth).rooms) {
        ++next.room;
    } else if (now.depth + 1 == kBossFloor) { // the door of floor 4 leads down to her
        next.depth = kBossFloor;
        next.room = 1;
        next.cleared = 0; // counts the rooms of her floor now: one, once she is beaten
    } else {
        next.room = 0;
    }
    return next;
}

std::string room_map(const Setup &setup) {
    const Room *here = room_spec(setup.depth, setup.room);
    if (!here) return {};
    if (setup.layout == 0 || !shuffles(*here)) return here->map;
    // Fisher-Yates over the layouts, the same on every platform; the shuffled rooms take them from the front.
    std::array<const char *, kLayouts.size()> layouts = kLayouts;
    Rng rng(static_cast<std::uint64_t>(setup.layout) * kFloorCount + static_cast<std::uint64_t>(setup.depth));
    for (std::size_t i = layouts.size() - 1; i > 0; --i) {
        std::swap(layouts[i], layouts[static_cast<std::size_t>(rng.uniform(0, static_cast<std::int64_t>(i)))]);
    }
    std::size_t taken = 0;
    for (int room = 1; room < setup.room; ++room) taken += shuffles(*room_spec(setup.depth, room)) ? 1 : 0;
    return layouts[taken % layouts.size()];
}

std::string shape_room(std::string_view map, const Setup &setup) {
    std::string shaped(map);
    if (setup.room > 0 && next_room(setup).room == 0) std::replace(shaped.begin(), shaped.end(), 'd', 'k');
    return shaped;
}

std::string shape_farm(const Farm &farm, std::string_view map) {
    std::string shaped(map);
    if (!farm.flag("fence_grown")) return shaped;
    std::vector<std::size_t> stretch;
    for (std::size_t i = 0; i < shaped.size(); ++i) {
        if (shaped[i] != '-') continue;
        shaped[i] = ')';
        stretch.push_back(i);
    }
    if (farm.flag("gate") && !stretch.empty()) shaped[stretch[stretch.size() / 2]] = '/';
    return shaped;
}

// --- Saving --------------------------------------------------------------------

std::string Farm::save() const {
    std::ostringstream out;
    out << "bensfarm " << kSaveVersion << "\nday " << day_ << "\nmoney " << money_ << "\nweapon " << weapon_
        << "\nheld " << kWeaponKeys[static_cast<std::size_t>(held_)] << "\nwell " << well_ << "\nwater " << water_
        << "\ndepth " << depth_ << "\nxp " << xp_ << '\n';
    for (std::size_t i = 0; i < kWeaponCount; ++i) {
        if (mastery_[i] > 0) out << "mastery " << kWeaponKeys[i] << ' ' << mastery_[i] << '\n';
    }
    for (std::size_t i = 0; i < kItems.size(); ++i) out << "item " << kItems[i].key << ' ' << items_[i] << '\n';
    for (const Plot &p : plots_) {
        if (!p.planted && !p.wet) continue;
        out << "plot " << p.x << ' ' << p.y << ' ' << (p.planted ? crop_key(p.crop) : "-") << ' ' << p.grown << ' '
            << p.wet << '\n';
    }
    for (const std::string &flag : flags_) out << "flag " << flag << '\n';
    for (std::size_t i = 0; i < kPeople.size(); ++i) {
        if (friends_[i]) out << "friend " << kPeople[i].key << ' ' << friends_[i] << '\n';
    }
    out << "end\n"; // so a file that was cut off is noticed
    return out.str();
}

std::string Farm::load(std::string_view text, const TileMap &map) {
    Farm farm;
    farm.plots_ = soil_of(map);
    std::istringstream lines{std::string(text)};
    int number = 0;
    int version = 0;
    bool complete = false;
    for (std::string line; !complete && std::getline(lines, line);) {
        ++number;
        const std::string problem = "line " + std::to_string(number) + ": ";
        std::istringstream words(line);
        std::string first;
        words >> first;
        const auto read = [&words](int &value, int low, int high) {
            if (words >> value && (value < low || value > high)) words.setstate(std::ios::failbit);
        };
        if (number == 1) {
            if (first != "bensfarm" || !(words >> version) || version < 1) return "not a save of this game";
            if (version > kSaveVersion) return "saved by a newer version of the game";
        } else if (first == "day") {
            read(farm.day_, 1, kMaxNumber);
        } else if (first == "money") {
            read(farm.money_, 0, kMaxNumber);
        } else if (first == "weapon") {
            read(farm.weapon_, 0, kMaxWeapon);
        } else if (first == "held") {
            std::string key;
            words >> key;
            const auto it = std::find(kWeaponKeys.begin(), kWeaponKeys.end(), key);
            if (it == kWeaponKeys.end()) return problem + "unknown weapon " + key;
            farm.held_ = static_cast<Weapon>(it - kWeaponKeys.begin());
        } else if (first == "well") {
            words >> farm.well_;
        } else if (first == "water") {
            read(farm.water_, 0, kBigCan);
        } else if (first == "depth") {
            read(farm.depth_, 0, kFloorCount - 1);
        } else if (first == "xp") {
            read(farm.xp_, 0, kMaxNumber);
        } else if (first == "mastery") {
            std::string key;
            words >> key;
            const auto it = std::find(kWeaponKeys.begin(), kWeaponKeys.end(), key);
            if (it == kWeaponKeys.end()) return problem + "unknown weapon " + key;
            read(farm.mastery_[static_cast<std::size_t>(it - kWeaponKeys.begin())], 0, kMaxNumber);
        } else if (first == "item") {
            std::string key;
            words >> key;
            const auto item = find_item(key);
            if (!item) return problem + "unknown item " + key;
            read(farm.items_[static_cast<std::size_t>(*item)], 0, kMaxNumber);
        } else if (first == "plot") {
            Plot plot;
            std::string key;
            words >> plot.x >> plot.y >> key;
            read(plot.grown, 0, 1000);
            words >> plot.wet;
            plot.planted = key != "-";
            bool known = !plot.planted;
            for (int i = 0; i < kCropCount; ++i) {
                if (key != crop_key(static_cast<Crop>(i))) continue;
                plot.crop = static_cast<Crop>(i);
                known = true;
            }
            if (!known) return problem + "unknown crop " + key;
            if (Plot *place = farm.find_plot(plot.x, plot.y)) *place = plot;
        } else if (first == "flag") {
            std::string name;
            words >> name;
            if (!valid_flag(name)) return problem + "bad flag";
            farm.set_flag(name, true);
        } else if (first == "friend") {
            std::string key;
            words >> key;
            const auto person = find_person(key);
            if (!person) return problem + "unknown person " + key;
            read(farm.friends_[static_cast<std::size_t>(*person)], 0, kMaxNumber);
        } else if (first == "end") {
            complete = true;
        } else {
            return problem + "not understood";
        }
        if (!words) return problem + "bad value";
    }
    if (!complete) return "the save is incomplete";
    // Whoever has opened a deeper level has cleared rooms before there were skill points.
    if (farm.depth_ > 0) farm.set_flag("skill_point", true);
    if (version < 2) { // from before the story: Ben has arrived long ago, and what led to the well is over
        farm.set_flag("arrived", true);
        if (farm.well_) {
            for (const char *done : {"footprints", "met_lunch", "asked_down", "winch_parts", "well_done"}) {
                farm.set_flag(done, true);
            }
        }
    }
    *this = std::move(farm);
    return {};
}

} // namespace bf
