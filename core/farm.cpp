// The farm. The save is text, one item per line, the first word says what it is:
//   bensfarm 15                version
//   day 3
//   money 45
//   weapon 1
//   held hammer                the weapon he takes along: scythe, hammer, sword, spear
//   well 1
//   water 7                    left in the can
//   stamina 100                what Ben has left for work today (full in the morning)
//   depth 1                    open floors of the cellar after the first (before M5b: levels, the same numbers)
//   xp 140                     experience
//   mastery scythe 1200        damage of a weapon's blows that landed (only those above 0)
//   item carrot_seed 8
//   meadow 10 29 -1           x, y, hits left (0 for grass, -1 for tilled soil)
//   build 11 29 fence         a piece Ben built on the meadow
//   coop_eggs 2                eggs waiting for Ben to collect
//   orchard 12 29 3            apple tree position and days toward ripe fruit
//   preserve jam 8             active shed recipe and first day it can be collected
//   plot 5 14 carrot 1 0       x, y, what grows there (or -), days grown, wet
//   flag met_marta             what the story remembers
//   friend marta 7             points
//   end
//   minute 870                 the time of day: also saved when the game is closed in the middle of a day
//   descended 1                Ben has been down the well today
// Version history:
//   1: M2
//   2: M3: flag, friend
//   3: water, depth
//   4: held (before: the scythe)
//   5: xp (before: none)
//   6: mastery (before: none)
//   7: meadow, wood and stone
//   8: constructions
//   9: coop, eggs
//   10: apple orchard, rain (determined from the day)
//   11: preserving shed and batches
//   12: health potions
//   13: stamina (before: full)
//   14: renovations (flags), an egg basket of 12, the second field; a ripe crop counts a day past
//   15: the crops of the seasons, with their seeds and jars
//   16: the time of day and whether Ben has been down (before: every save was a morning)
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

constexpr int meadow_hits(char tile) {
    if (tile == '?') return 3;
    if (tile == '0') return 2;
    return 0;
}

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
    start_meadow(map);
    find_second_field(map);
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
        // A ripe crop counts one day past: it was missed (missed_crop). It never gets worse than that.
        if (plot.ripe()) plot.grown = spec(plot.crop).days + 1;
        else if (plot.planted && plot.wet) ++plot.grown;
        plot.wet = false;
    }
    if (friend_level(Person::Quill) >= 2) money_ += kGrant;
    if (friend_level(Person::Wick) >= 2) add(Item::Compost, 1); // Wick finds it, better not to ask where
    if (flag("wood_planted")) set_flag("fence_grown", true);
    if (flag("pump_promised")) set_flag("irrigation", true); // Tobias builds it overnight
    if (has_coop()) coop_eggs_ = std::min(egg_basket(), coop_eggs_ + kEggsPerMorning);
    for (auto &[tile, land] : meadow_) {
        if (land.building == Build::AppleTree && land.apple_days < kAppleRipe) ++land.apple_days;
    }
    ++day_;
    water_by_itself();
    minute_ = kMorning;
    steps_ = 0;
    stamina_ = kStamina;
    descended_ = false;
    std::erase_if(flags_, [](const std::string &flag) { return flag.starts_with(kToday); });
}

void Farm::ripen() {
    for (Plot &plot : plots_) {
        if (plot.planted && !plot.ripe()) plot.grown = spec(plot.crop).days;
    }
}

int Farm::collapse() {
    const int lost = std::min(kCollapseMost, money_ / kCollapseShare);
    money_ -= lost;
    sleep();
    set_flag(std::string(kToday) + "collapsed", true);
    return lost;
}

bool Farm::can_eat(Item item) const {
    return kFoodStamina[static_cast<std::size_t>(item)] > 0 && count(item) > 0 && stamina_ < kStamina;
}

bool Farm::eat(Item item) {
    if (!can_eat(item)) return false;
    add(item, -1);
    stamina_ = std::min(kStamina, stamina_ + kFoodStamina[static_cast<std::size_t>(item)]);
    return true;
}

std::optional<std::pair<int, int>> Farm::missed_crop() const {
    for (const Plot &plot : plots_) {
        if (plot.planted && plot.grown > spec(plot.crop).days) return std::pair{plot.x, plot.y};
    }
    return {};
}

// --- Renovation ------------------------------------------------------------------

bool Farm::can_renovate(Project project) const {
    return !renovated(project) && count(Item::Wood) >= spec(project).wood && count(Item::Stone) >= spec(project).stone;
}

bool Farm::can_hire(Project project) const {
    return !renovated(project) && flag("met_tobias") && money_ >= spec(project).money;
}

namespace {

// The field's new plots; only where the map has grass for them.
bool field_tile(const TileMap &map, int x, int y) { return kSecondField.holds(x, y) && map.at(x, y) == '.'; }

} // namespace

void Farm::find_second_field(const TileMap &map) {
    second_field_.clear();
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            if (field_tile(map, x, y)) second_field_.emplace_back(x, y);
        }
    }
}

bool Farm::renovate(Project project, int stars) {
    if (!can_renovate(project)) return false;
    const int saved = std::clamp(stars, 1, 3) - 1;
    const auto &price = spec(project);
    add(Item::Wood, -(price.wood - saved * (price.wood / kStarShare)));
    add(Item::Stone, -(price.stone - saved * (price.stone / kStarShare)));
    set_flag(std::string("fixed_") + price.key, true);
    if (project == Project::Fence) open_second_field();
    return true;
}

bool Farm::hire(Project project) {
    if (!can_hire(project)) return false;
    money_ -= spec(project).money;
    set_flag(std::string("fixed_") + spec(project).key, true);
    if (project == Project::Fence) open_second_field();
    return true;
}

void Farm::open_second_field() {
    for (const auto &[x, y] : second_field_) {
        if (!find_plot(x, y)) add_plot(x, y);
    }
    water_by_itself();
}

bool Farm::can_cook(int meal) const {
    if (meal < 0 || meal >= static_cast<int>(kMeals.size()) || !renovated(Project::Roof) || stamina_ >= kStamina) return false;
    const MealSpec &m = kMeals[static_cast<std::size_t>(meal)];
    return count(m.first) >= m.first_count && (m.second_count == 0 || count(m.second) >= m.second_count);
}

bool Farm::cook(int meal) {
    if (!can_cook(meal)) return false;
    const MealSpec &m = kMeals[static_cast<std::size_t>(meal)];
    add(m.first, -m.first_count);
    add(m.second, -m.second_count);
    stamina_ = std::min(kStamina, stamina_ + m.stamina);
    return true;
}

void Farm::water_by_itself() {
    for (Plot &plot : plots_) {
        if (plot.planted && !plot.ripe() && (raining() || irrigated(plot.x, plot.y))) plot.wet = true;
    }
}

// --- The field -----------------------------------------------------------------

void Farm::start_meadow(const TileMap &map) {
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const char tile = map.at(x, y);
            if (tile == '?' || tile == '0' || tile == '\\') {
                meadow_.emplace(std::pair{x, y}, Meadow{tile, meadow_hits(tile)});
            }
        }
    }
}

char Farm::meadow_tile(int x, int y) const {
    const auto it = meadow_.find({x, y});
    if (it == meadow_.end()) return '\0';
    const Meadow &land = it->second;
    if (land.hits > 0) return land.original;
    return land.hits == 0 ? kBuildings[static_cast<std::size_t>(land.building)].tile : 's';
}

bool Farm::can_build(int x, int y, Build piece) const {
    const auto it = meadow_.find({x, y});
    if (it == meadow_.end() || it->second.hits != 0) return false;
    if (piece == Build::Remove) {
        return it->second.building != Build::None &&
               (it->second.building != Build::PreservingShed || preserve_batch_ == Preserve::None);
    }
    if (piece == Build::None || it->second.building != Build::None ||
        (piece == Build::Coop && has_coop()) || (piece == Build::PreservingShed && has_preserving_shed())) return false;
    const auto &recipe = kBuildings[static_cast<std::size_t>(piece)];
    return count(recipe.material) >= recipe.cost;
}

bool Farm::build(int x, int y, Build piece) {
    if (!can_build(x, y, piece)) return false;
    Meadow &land = meadow_.at({x, y});
    if (piece == Build::Remove) {
        const auto &recipe = kBuildings[static_cast<std::size_t>(land.building)];
        add(recipe.material, recipe.cost);
        land.building = Build::None;
        land.apple_days = 0;
    } else {
        const auto &recipe = kBuildings[static_cast<std::size_t>(piece)];
        add(recipe.material, -recipe.cost);
        land.building = piece;
    }
    return true;
}

bool Farm::has_building(Build piece) const {
    return std::any_of(meadow_.begin(), meadow_.end(),
        [piece](const auto &cell) { return cell.second.building == piece; });
}

int Farm::collect_eggs() {
    if (!has_coop()) return 0;
    const int eggs = std::exchange(coop_eggs_, 0);
    add(Item::Egg, eggs);
    return eggs;
}

int Farm::apple_stage(int x, int y) const {
    const auto it = meadow_.find({x, y});
    if (it == meadow_.end() || it->second.building != Build::AppleTree) return -1;
    const int days = it->second.apple_days;
    if (days < kAppleYoung) return 0;
    return days < kAppleRipe ? 1 : 2;
}

bool Farm::can_preserve(Preserve recipe) const {
    if (recipe == Preserve::None || preserve_batch_ != Preserve::None || !has_preserving_shed()) return false;
    const auto &spec = kPreserves[static_cast<std::size_t>(recipe)];
    return count(spec.ingredient) >= spec.amount;
}

bool Farm::start_preserves(Preserve recipe) {
    if (!can_preserve(recipe)) return false;
    const auto &spec = kPreserves[static_cast<std::size_t>(recipe)];
    add(spec.ingredient, -spec.amount);
    preserve_batch_ = recipe;
    preserve_ready_day_ = day_ + 1;
    return true;
}

std::optional<Item> Farm::collect_preserves() {
    if (!preserves_ready() || !has_preserving_shed()) return {};
    const Item result = kPreserves[static_cast<std::size_t>(preserve_batch_)].result;
    add(result, 1);
    preserve_batch_ = Preserve::None;
    preserve_ready_day_ = 0;
    return result;
}
void Farm::add_plot(int x, int y) {
    const auto place = std::lower_bound(plots_.begin(), plots_.end(), std::pair{y, x},
        [](const Plot &p, const std::pair<int, int> &tile) { return std::pair{p.y, p.x} < tile; });
    plots_.insert(place, Plot{x, y});
}

const Plot *Farm::find_plot(int x, int y) const {
    const auto it = std::find_if(plots_.begin(), plots_.end(), [=](const Plot &p) { return p.x == x && p.y == y; });
    return it == plots_.end() ? nullptr : &*it;
}

Plot *Farm::find_plot(int x, int y) {
    return const_cast<Plot *>(std::as_const(*this).find_plot(x, y));
}

Work Farm::work_at(int x, int y, Item in_hand) const {
    if (exhausted()) return Work::None;
    const Plot *plot = find_plot(x, y);
    if (!plot) {
        switch (meadow_tile(x, y)) {
        case '?': return Work::Chop;
        case '0': return Work::BreakRock;
        case '\\': return Work::Till;
        case 'T': return apple_stage(x, y) == 2 ? Work::PickApples : Work::None;
        default: return Work::None;
        }
    }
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
    stamina_ = std::max(0, stamina_ - kWorkCost[static_cast<std::size_t>(what)]);
    if (what == Work::Chop || what == Work::BreakRock) {
        if (--meadow_.at({x, y}).hits == 0) {
            if (what == Work::Chop) add(Item::Wood, 3);
            else add(Item::Stone, 2);
        }
        return what;
    }
    if (what == Work::Till) {
        meadow_.at({x, y}).hits = -1;
        add_plot(x, y);
        return what;
    }
    if (what == Work::PickApples) {
        meadow_.at({x, y}).apple_days = kAppleYoung;
        add(Item::Apple, kAppleYield);
        return what;
    }
    Plot &plot = *find_plot(x, y);
    switch (what) {
    case Work::Plant:
        plot.planted = true;
        plot.grown = 0;
        if (raining() || irrigated(x, y)) plot.wet = true;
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
    default:
        break;
    }
    return what;
}

// --- Trade and repairs ---------------------------------------------------------

bool Farm::for_sale(Item item) const {
    if (spec(item).buy == 0) return false;
    for (int i = kAllYear; i < kCropCount; ++i) {
        if (kCrops[static_cast<std::size_t>(i)].seed == item) {
            return (i - kAllYear) / kSeasonCrops == static_cast<int>(season());
        }
    }
    return true;
}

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
    if (!for_sale(item) || price <= 0 || money_ < price) return false;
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

std::optional<Upgrade> Farm::rune_price() const {
    if (weapon_ < kRuneLevel || has_ember()) return {};
    Upgrade price = kRunePrice;
    if (friend_level(Person::Marta) >= 2) price.money = price.money * 3 / 4;
    return price;
}

bool Farm::carve_rune() {
    const std::optional<Upgrade> price = rune_price();
    if (!price || count(Item::Ore) < price->ore || money_ < price->money) return false;
    add(Item::Ore, -price->ore);
    money_ -= price->money;
    set_flag("rune_ember", true);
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

Farm::Needs Farm::needs(Active active) const {
    const int id = static_cast<int>(active);
    if (active == Active::None) return {};
    if (id <= kBranches) return {static_cast<Skill>(id), Active::None};  // the branch's rope skill
    return {Skill::None, static_cast<Active>(id - kBranches)};          // the branch's first move
}

bool Farm::unlocked(Active active) const {
    const Needs first = needs(active);
    return first.skill != Skill::None ? knows(first.skill) : first.active == Active::None || knows(first.active);
}

bool Farm::learn(Active active) {
    if (active == Active::None || knows(active) || !unlocked(active) || skill_points() <= 0) return false;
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

bool Farm::uses_second(Weapon weapon) const {
    return knows_second(weapon) && flag("second_" + std::string(kWeaponKeys[static_cast<std::size_t>(weapon)]));
}

bool Farm::choose_special(Weapon weapon, bool second) {
    if (!(second ? knows_second(weapon) : knows_special(weapon))) return false;
    set_flag("second_" + std::string(kWeaponKeys[static_cast<std::size_t>(weapon)]), second);
    return true;
}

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
    if (name == "stamina") return stamina_;
    if (name == "missed") {
        return static_cast<int>(std::count_if(plots_.begin(), plots_.end(),
            [](const Plot &p) { return p.planted && p.grown > spec(p.crop).days; }));
    }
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
    return count(item) > 0 && item >= Item::Carrot && item <= Item::Ore && !flag(present_flag(person));
}

int Farm::give_present(Person person, Item item) {
    if (!can_give(person, item)) return 0;
    const int points = spec(person).loves == item ? kLovedPresent : kPresent;
    add(item, -1);
    befriend(person, points);
    set_flag(present_flag(person), true);
    return points;
}

bool Farm::can_brew_health_potion(int brew) const {
    if (brew < 0 || brew >= static_cast<int>(kBrews.size())) return false;
    const BrewSpec &b = kBrews[static_cast<std::size_t>(brew)];
    return count(b.first) >= b.first_count && count(b.second) >= b.second_count;
}

bool Farm::brew_health_potion(int brew) {
    if (!can_brew_health_potion(brew)) return false;
    const BrewSpec &b = kBrews[static_cast<std::size_t>(brew)];
    add(b.first, -b.first_count);
    add(b.second, -b.second_count);
    add(Item::HealthPotion, brew_yield());
    return true;
}

// --- The cellar ----------------------------------------------------------------

Setup Farm::pack() {
    Setup setup;
    setup.room = 1;
    setup.weapon = weapon_;
    setup.held = held_;
    setup.skill = skill();
    setup.slots = slots();
    setup.skill_variant = variant(skill());
    for (std::size_t i = 1; i < kActiveCount; ++i) setup.variants[i] = variant(static_cast<Active>(i));
    setup.special = knows_special(held_);
    setup.second = uses_second(held_);
    setup.ember = has_ember();
    setup.food = {std::min(carry(), count(Item::Carrot)), std::min(carry(), count(Item::Pepper)),
                  std::min(kOilCharges, count(Item::Oil)), std::min(1, count(Item::HealthPotion))};
    add(Item::Carrot, -setup.food[0]);
    add(Item::Pepper, -setup.food[1]);
    add(Item::Oil, -setup.food[2]);
    add(Item::HealthPotion, -setup.food[3]);
    return setup;
}

void Farm::unpack(const Setup &left) {
    add(Item::Carrot, left.food[0]);
    add(Item::Pepper, left.food[1]);
    add(Item::Oil, left.food[2]);
    add(Item::HealthPotion, left.food[3]);
    xp_ += std::max(0, left.xp); // learned is learned, also in a defeat
    mastery_[static_cast<std::size_t>(left.held)] += std::max(0, left.mastery);
}

Setup Farm::begin_run(int depth, Dungeon dungeon) {
    Setup setup = pack();
    descended_ = true;
    if (dungeon == Dungeon::Mill) {
        setup.dungeon = dungeon;
        setup.depth = std::clamp(depth, 0, mill_depth());
        return setup;
    }
    setup.depth = std::clamp(depth, 0, depth_);
    setup.layout = setup.depth < depth_ ? static_cast<std::uint32_t>(day_) : 0u;
    return setup;
}

Setup Farm::begin_raid() {
    Setup setup = pack();
    setup.depth = raid_level(); // the strength of what comes
    setup.raid = true;
    set_flag(std::string(kToday) + "raid", true);
    return setup;
}

int Farm::end_raid(const Setup &left, bool won) {
    unpack(left);
    minute_ = std::max(minute_, kRaidEnd);
    steps_ = 0;
    if (!won) return 0;
    add(Item::Ore, left.loot[static_cast<std::size_t>(Loot::Ore)]);
    add(Item::Compost, left.loot[static_cast<std::size_t>(Loot::Compost)]);
    const int coins = kRaidCoins[static_cast<std::size_t>(std::clamp(left.depth, 0, kRaidCount - 1))];
    money_ += coins;
    return coins;
}

int Farm::kept_after_defeat(int number) const {
    return friend_level(Person::Aas) >= 2 ? (number * 3 + 3) / 4 : (number + 1) / 2;
}

void Farm::end_run(const Setup &left, bool died) {
    unpack(left);
    const auto kept = [=, this](int number) { return died ? kept_after_defeat(number) : number; };
    add(Item::Ore, kept(left.loot[static_cast<std::size_t>(Loot::Ore)]));
    add(Item::Compost, kept(left.loot[static_cast<std::size_t>(Loot::Compost)]));
    // Floors 1 to 3 open the next one when he comes home from their last room. Clearing floor 4 opens her floor at
    // once, also when he falls afterwards; going on down to her, he has been there.
    // The Mill does the same with its first floor and its second.
    const bool mill = left.dungeon == Dungeon::Mill;
    const int boss = boss_floor(left.dungeon);
    const int teaching = last_teaching_floor(left.dungeon);
    const int rooms = floor_spec(left.depth, left.dungeon).rooms;
    int open = mill ? mill_depth() : depth_;
    if (!died && left.room == rooms && left.depth == open && left.depth <= teaching) ++open;
    if (left.depth > teaching && (left.cleared >= rooms || left.depth == boss)) open = std::max(open, boss);
    if (mill) {
        if (open >= 1) set_flag("mill_2", true);
        if (open >= 2) set_flag("mill_3", true);
    } else {
        depth_ = open;
    }
    if (left.cleared > 0 || left.depth == boss) set_flag("skill_point", true);
    if (left.depth == boss && left.cleared > 0) set_flag(mill ? "beat_miller" : "beat_rootmother", true);
    minute_ = std::max(minute_, kEvening);
    steps_ = 0;
}

Setup next_room(const Setup &now) {
    Setup next = now;
    if (now.raid) {
        next.room = 0; // the arena has no door
    } else if (now.room < floor_spec(now.depth, now.dungeon).rooms) {
        ++next.room;
    } else if (now.depth + 1 == boss_floor(now.dungeon)) { // the door of floor 4 leads down to her, the Mill's second to him
        next.depth = boss_floor(now.dungeon);
        next.room = 1;
        next.cleared = 0; // counts the rooms of her floor now: one, once she is beaten
    } else {
        next.room = 0;
    }
    return next;
}

std::string room_map(const Setup &setup) {
    const Room *here = room_spec(setup.depth, setup.room, setup.dungeon);
    if (!here) return {};
    if (setup.layout == 0 || setup.dungeon != Dungeon::Cellar || !shuffles(*here)) return here->map;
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

std::string shape_raid(const Farm &farm, std::string_view map) {
    std::string shaped(map);
    if (!farm.renovated(Project::Fence)) std::replace(shaped.begin(), shaped.end(), 'f', '.');
    return shaped;
}

std::string shape_farm(const Farm &farm, std::string_view map) {
    std::string shaped(map);
    int x = 0;
    int y = 0;
    for (char &tile : shaped) {
        if (tile == '\r') continue;
        if (tile == '\n') {
            if (x != 0) ++y;
            x = 0;
            continue;
        }
        if (const char land = farm.meadow_tile(x, y); land != '\0') tile = land;
        ++x;
    }
    if (farm.renovated(Project::Fence)) {
        // The second field's soil, with a mended rail at each end.
        int col = 0;
        int row = 0;
        for (char &tile : shaped) {
            if (tile == '\r') continue;
            if (tile == '\n') {
                if (col != 0) ++row;
                col = 0;
                continue;
            }
            const bool beside = row >= kSecondField.y && row < kSecondField.y + kSecondField.height &&
                                (col == kSecondField.x - 1 || col == kSecondField.x + kSecondField.width);
            if (tile == '.' && kSecondField.holds(col, row)) tile = 's';
            else if (tile == '.' && beside) tile = 'f';
            ++col;
        }
    }
    if (farm.flag("irrigation")) {
        const std::size_t row = shaped.find('\n') + 1; // all rows are as long as the first
        const std::size_t at = kPumpY * row + kPumpX;
        if (row > 0 && at < shaped.size() && shaped[at] == '.') shaped[at] = '|';
    }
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
    out << "bensfarm " << kSaveVersion << "\nday " << day_ << "\nminute " << minute_ << "\ndescended " << descended_ << "\nmoney " << money_ << "\nweapon " << weapon_
        << "\nheld " << kWeaponKeys[static_cast<std::size_t>(held_)] << "\nwell " << well_ << "\nwater " << water_
        << "\nstamina " << stamina_ << "\ndepth " << depth_ << "\nxp " << xp_ << '\n';
    for (std::size_t i = 0; i < kWeaponCount; ++i) {
        if (mastery_[i] > 0) out << "mastery " << kWeaponKeys[i] << ' ' << mastery_[i] << '\n';
    }
    for (std::size_t i = 0; i < kItems.size(); ++i) out << "item " << kItems[i].key << ' ' << items_[i] << '\n';
    if (coop_eggs_ > 0) out << "coop_eggs " << coop_eggs_ << '\n';
    for (const auto &[tile, land] : meadow_) {
        if (land.hits != meadow_hits(land.original)) {
            out << "meadow " << tile.first << ' ' << tile.second << ' ' << land.hits << '\n';
        }
        if (land.building != Build::None) {
            out << "build " << tile.first << ' ' << tile.second << ' '
                << kBuildings[static_cast<std::size_t>(land.building)].key << '\n';
        }
        if (land.apple_days > 0) out << "orchard " << tile.first << ' ' << tile.second << ' ' << land.apple_days << '\n';
    }
    if (preserve_batch_ != Preserve::None) {
        out << "preserve " << kPreserves[static_cast<std::size_t>(preserve_batch_)].key << ' ' << preserve_ready_day_ << '\n';
    }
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
    farm.start_meadow(map);
    farm.find_second_field(map);
    farm.open_second_field(); // taken away again below, unless the fence is mended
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
        } else if (first == "minute") { // before version 16 the game was saved in the morning only
            read(farm.minute_, kMorning, kMidnight);
        } else if (first == "descended") {
            words >> farm.descended_;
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
        } else if (first == "stamina") {
            read(farm.stamina_, 0, kStamina);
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
        } else if (first == "coop_eggs") {
            read(farm.coop_eggs_, 0, kBigBasket);
        } else if (first == "meadow") {
            int x, y, hits;
            if (!(words >> x >> y >> hits)) return problem + "bad meadow tile";
            const auto it = farm.meadow_.find({x, y});
            if (it == farm.meadow_.end()) continue; // the map no longer has meadow here
            Meadow &land = it->second;
            if (hits < -1 || hits > meadow_hits(land.original) || land.hits != meadow_hits(land.original)) {
                return problem + "bad meadow condition";
            }
            land.hits = hits;
            if (hits == -1) farm.add_plot(x, y);
        } else if (first == "build") {
            int x, y;
            std::string key;
            if (!(words >> x >> y >> key)) return problem + "bad building";
            const auto piece = find_key<Build>(kBuildings, key);
            if (!piece || *piece == Build::None) return problem + "unknown building " + key;
            const auto it = farm.meadow_.find({x, y});
            if (it == farm.meadow_.end()) continue; // the map no longer has meadow here
            Meadow &land = it->second;
            if (land.hits != 0 || land.building != Build::None) return problem + "building needs clear meadow";
            if (*piece == Build::Coop && farm.has_coop()) return problem + "only one coop can be placed";
            if (*piece == Build::PreservingShed && farm.has_preserving_shed()) return problem + "only one shed can be placed";
            land.building = *piece;
        } else if (first == "preserve") {
            std::string key;
            words >> key;
            const auto recipe = find_key<Preserve>(kPreserves, key);
            if (!recipe || *recipe == Preserve::None || farm.preserve_batch_ != Preserve::None) {
                return problem + "bad preserves";
            }
            farm.preserve_batch_ = *recipe;
            read(farm.preserve_ready_day_, 1, kMaxNumber + 1);
        } else if (first == "orchard") {
            int x, y, days;
            if (!(words >> x >> y >> days) || days < 0 || days > kAppleRipe) return problem + "bad apple growth";
            const auto it = farm.meadow_.find({x, y});
            if (it == farm.meadow_.end()) continue; // the map no longer has meadow here
            if (it->second.building != Build::AppleTree) return problem + "apple growth needs a tree";
            it->second.apple_days = days;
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
    if (farm.preserve_batch_ != Preserve::None && !farm.has_preserving_shed()) return "preserves need a shed";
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
    if (!farm.renovated(Project::Fence)) {
        std::erase_if(farm.plots_, [](const Plot &p) { return kSecondField.holds(p.x, p.y); });
    }
    farm.water_by_itself();
    *this = std::move(farm);
    return {};
}

} // namespace bf
