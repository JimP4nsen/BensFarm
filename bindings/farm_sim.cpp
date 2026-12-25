#include "farm_sim.h"

#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <cmath>

#include "convert.h"

namespace godot {

namespace {

constexpr int kPlotStride = 5;
constexpr int kRipeStage = 3;

bool valid(int item) { return item >= 0 && item < bf::kItemCount; }
bf::Item to_item(int item) { return static_cast<bf::Item>(item); }
bool valid_recipe(int recipe) { return recipe > 0 && recipe < static_cast<int>(bf::kPreserves.size()); }

int stage(const bf::Plot &plot) {
    if (plot.ripe()) return kRipeStage;
    if (plot.grown == 0) return 0;
    return plot.grown * 2 >= bf::spec(plot.crop).days ? 2 : 1;
}

constexpr std::array<bf::Vec, 4> kAdjacent{{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};

bool has_access(const bf::TileMap &map, bf::Vec tile, bf::Vec blocked) {
    return std::any_of(kAdjacent.begin(), kAdjacent.end(), [&](bf::Vec side) {
        const auto neighbor = tile + side;
        return neighbor != blocked && !map.solid(neighbor.x, neighbor.y);
    });
}

} // namespace

String FarmSim::start(const String &text) {
    bf::TileMap map;
    const std::string problem = map.load(to_std(text));
    if (problem.empty()) farm_.start(map);
    return to_godot(problem);
}

String FarmSim::load_save(const String &text, const String &map_text) {
    bf::TileMap map;
    const std::string problem = map.load(to_std(map_text));
    return to_godot(problem.empty() ? farm_.load(to_std(text), map) : problem);
}

String FarmSim::get_save() const { return to_godot(farm_.save()); }

int FarmSim::get_food_stamina(int item) const {
    return valid(item) ? bf::kFoodStamina[static_cast<std::size_t>(item)] : 0;
}

bool FarmSim::can_eat(int item) const { return valid(item) && farm_.can_eat(to_item(item)); }

bool FarmSim::eat(int item) { return valid(item) && farm_.eat(to_item(item)); }

int FarmSim::work_at(int x, int y, int item) const {
    return valid(item) ? static_cast<int>(farm_.work_at(x, y, to_item(item))) : 0;
}

int FarmSim::work(int x, int y, int item, int only) {
    return valid(item) ? static_cast<int>(farm_.work(x, y, to_item(item), static_cast<bf::Work>(only))) : 0;
}

bool FarmSim::can_build(int x, int y, int piece) const {
    return piece > 0 && piece <= static_cast<int>(bf::Build::Remove) &&
           farm_.can_build(x, y, static_cast<bf::Build>(piece));
}

int FarmSim::get_build_cost(int piece) const {
    return piece > 0 && piece < static_cast<int>(bf::kBuildings.size()) ? bf::kBuildings[piece].cost : 0;
}

int FarmSim::get_build_material(int piece) const {
    return piece > 0 && piece < static_cast<int>(bf::kBuildings.size())
        ? static_cast<int>(bf::kBuildings[piece].material) : -1;
}

String FarmSim::build(const Ref<WorldSim> &sim, int x, int y, int piece) {
    if (piece == static_cast<int>(bf::Build::Coop) && farm_.has_coop()) return "There is already a chicken coop";
    if (piece == static_cast<int>(bf::Build::PreservingShed) && farm_.has_preserving_shed()) {
        return "There is already a preserving shed";
    }
    if (piece == static_cast<int>(bf::Build::Remove) && farm_.meadow_tile(x, y) == 'K' &&
        farm_.preserve_batch() != bf::Preserve::None) return "Collect the preserves before moving the shed";
    if (!sim.is_valid() || !can_build(x, y, piece)) return "Choose clear meadow and check your materials";
    const auto kind = static_cast<bf::Build>(piece);
    const bool tended = kind == bf::Build::Coop || kind == bf::Build::AppleTree || kind == bf::Build::PreservingShed;
    if (kind == bf::Build::Fence || tended) {
        const auto &map = sim->world().map();
        if (sim->world().player_overlaps_tile(x, y)) return "Step back before building";
        if (!map.fence_preserves_access(x, y)) return "Leave a way through";
        const bf::Vec building{x, y};
        if (tended && !has_access(map, building, building)) return "Leave room to reach it";
        for (const auto side : kAdjacent) {
            const auto neighbor = building + side;
            const char beside = map.at(neighbor.x, neighbor.y);
            if ((beside == '(' || beside == 'K' || farm_.apple_stage(neighbor.x, neighbor.y) >= 0) &&
                !has_access(map, neighbor, building)) {
                return "Leave room to reach it";
            }
        }
    }
    const char tile = kind == bf::Build::Remove ? '\\' : bf::kBuildings[piece].tile;
    if (sim->world().map().at(x, y) != farm_.meadow_tile(x, y) || !sim->change_meadow(x, y, tile)) {
        return "Choose a tile in the meadow";
    }
    farm_.build(x, y, kind);
    return {};
}

Vector3i FarmSim::get_preserve_recipe(int recipe) const {
    if (!valid_recipe(recipe)) return {-1, 0, -1};
    const auto &spec = bf::kPreserves[recipe];
    return {static_cast<int>(spec.ingredient), spec.amount, static_cast<int>(spec.result)};
}

bool FarmSim::can_preserve(int recipe) const {
    return valid_recipe(recipe) && farm_.can_preserve(static_cast<bf::Preserve>(recipe));
}

bool FarmSim::start_preserves(int recipe) {
    return valid_recipe(recipe) && farm_.start_preserves(static_cast<bf::Preserve>(recipe));
}

int FarmSim::collect_preserves() {
    const auto item = farm_.collect_preserves();
    return item ? static_cast<int>(*item) : -1;
}

bool FarmSim::buy(int item, int count) { return valid(item) && count > 0 && farm_.buy(to_item(item), count); }
bool FarmSim::sell(int item, int count) { return valid(item) && farm_.sell(to_item(item), count); }
int FarmSim::get_sell_offer(int item) const { return valid(item) ? farm_.sell_offer(to_item(item)) : 0; }
int FarmSim::get_buy_price(int item, int count) const { return valid(item) ? farm_.buy_price(to_item(item), count) : 0; }
int FarmSim::get_sell_price(int item, int count) const { return valid(item) ? farm_.sell_price(to_item(item), count) : 0; }
int FarmSim::get_count(int item) const { return valid(item) ? farm_.count(to_item(item)) : 0; }

Vector2i FarmSim::get_upgrade_price() const {
    const auto price = farm_.next_upgrade();
    return price ? Vector2i(price->ore, price->money) : Vector2i();
}

Vector2i FarmSim::get_rune_price() const {
    const auto price = farm_.rune_price();
    return price ? Vector2i(price->ore, price->money) : Vector2i();
}

Vector2i FarmSim::get_forge_price(int weapon) const {
    const auto price = valid_weapon(weapon) ? farm_.forge_price(static_cast<bf::Weapon>(weapon)) : std::nullopt;
    return price ? Vector2i(price->ore, price->money) : Vector2i();
}

PackedStringArray FarmSim::to_array(const std::vector<std::string> &texts) {
    PackedStringArray out;
    for (const std::string &text : texts) out.push_back(to_godot(text));
    return out;
}

PackedStringArray FarmSim::load_story(const String &text) {
    std::vector<std::string> errors;
    story_ = bf::Story::parse(to_std(text), errors);
    return to_array(errors);
}

Array FarmSim::get_need(int item) const {
    const bf::Need need = story_.need(item < 0 ? "money" : valid(item) ? bf::spec(to_item(item)).key : "", farm_);
    Array out;
    out.push_back(need.number);
    out.push_back(to_godot(need.why));
    return out;
}

int FarmSim::get_friend_level(const String &person) const {
    const auto who = bf::find_person(to_std(person));
    return who ? farm_.friend_level(*who) : 0;
}

int FarmSim::get_loved_present(const String &person) const {
    const auto who = bf::find_person(to_std(person));
    return who ? static_cast<int>(bf::spec(*who).loves) : -1;
}

bool FarmSim::can_give(const String &person, int item) const {
    const auto who = bf::find_person(to_std(person));
    return who && valid(item) && farm_.can_give(*who, to_item(item));
}

int FarmSim::give_present(const String &person, int item) {
    const auto who = bf::find_person(to_std(person));
    return who && valid(item) ? farm_.give_present(*who, to_item(item)) : 0;
}

String FarmSim::get_first_map(int depth, bool mill) const {
    bf::Farm after = farm_;
    return to_godot(bf::room_map(after.begin_run(depth, mill ? bf::Dungeon::Mill : bf::Dungeon::Cellar)));
}

String FarmSim::begin_run(const Ref<WorldSim> &world, const String &map, int64_t seed, int depth, bool mill) {
    if (world.is_null() || !farm_.can_descend() || (mill && !farm_.mill_open())) return "the way down is closed";
    bf::Farm after = farm_;
    const bf::Setup setup = after.begin_run(depth, mill ? bf::Dungeon::Mill : bf::Dungeon::Cellar);
    const String problem = world->load(to_godot(bf::shape_room(to_std(map), setup)), seed, setup);
    if (problem.is_empty()) farm_ = after;
    return problem;
}

String FarmSim::next_room(const Ref<WorldSim> &world, const String &map, int64_t seed) const {
    if (world.is_null() || !world->world().room_clear()) return "the door is closed";
    const bf::Setup setup = bf::next_room(world->world().setup());
    if (setup.room == 0) return "there is no door";
    return world->load(to_godot(bf::shape_room(to_std(map), setup)), seed, setup);
}

PackedInt32Array FarmSim::get_slots() const {
    PackedInt32Array out;
    for (const bf::Active a : farm_.slots()) out.push_back(static_cast<int>(a));
    return out;
}

String FarmSim::begin_raid(const Ref<WorldSim> &world, const String &map, int64_t seed) {
    if (world.is_null() || !farm_.can_raid()) return "the bell stays silent";
    bf::Farm after = farm_;
    const bf::Setup setup = after.begin_raid();
    const String problem = world->load(to_godot(bf::shape_raid(farm_, to_std(map))), seed, setup);
    if (problem.is_empty()) farm_ = after;
    return problem;
}

int FarmSim::end_raid(const Ref<WorldSim> &world, bool won) {
    return world.is_valid() ? farm_.end_raid(world->world().setup(), won) : 0;
}

Vector4i FarmSim::get_brew(int brew) const {
    if (brew < 0 || brew >= static_cast<int>(bf::kBrews.size())) return {};
    const bf::BrewSpec &b = bf::kBrews[static_cast<std::size_t>(brew)];
    return {static_cast<int>(b.first), b.first_count, static_cast<int>(b.second), b.second_count};
}

PackedInt32Array FarmSim::get_season_crops(int season) const {
    PackedInt32Array out;
    if (season < 0 || season >= bf::kSeasonCount) return out;
    for (int i = 0; i < bf::kSeasonCrops; ++i) {
        const auto &crop = bf::kCrops[static_cast<std::size_t>(bf::kAllYear + season * bf::kSeasonCrops + i)];
        out.push_back(static_cast<int>(crop.seed));
        out.push_back(static_cast<int>(crop.fruit));
    }
    return out;
}

void FarmSim::end_run(const Ref<WorldSim> &world, bool died) {
    if (world.is_valid()) farm_.end_run(world->world().setup(), died);
}

PackedInt32Array FarmSim::get_plots() const {
    PackedInt32Array out;
    out.resize(static_cast<int64_t>(farm_.plots().size()) * kPlotStride);
    int32_t *at = out.ptrw();
    for (const bf::Plot &plot : farm_.plots()) {
        *at++ = plot.x;
        *at++ = plot.y;
        *at++ = plot.planted ? static_cast<int32_t>(plot.crop) : -1;
        *at++ = stage(plot);
        *at++ = plot.wet ? 1 : 0;
    }
    return out;
}

void FarmSim::cheat() {
    farm_.add_money(500);
    for (int item = 0; item < bf::kItemCount; ++item) farm_.add(to_item(item), 10);
}

void FarmSim::_bind_methods() {
#define BIND(method, ...) ClassDB::bind_method(D_METHOD(#method, ##__VA_ARGS__), &FarmSim::method)
#define BIND_NUMBER(name, value) ClassDB::bind_integer_constant(get_class_static(), StringName(), #name, static_cast<int64_t>(value))
    BIND(start, "map");
    BIND(load_save, "text", "map");
    BIND(get_save);
    BIND(shape_map, "map");
    BIND(update_meadow, "sim", "x", "y");
    BIND(step);
    BIND(sleep);
    BIND(get_stamina);
    BIND(is_exhausted);
    BIND(collapse);
    BIND(get_food_stamina, "item");
    BIND(can_eat, "item");
    BIND(eat, "item");
    BIND(is_unlocked, "active");
    BIND(work_at, "x", "y", "item");
    BIND(work, "x", "y", "item", "only");
    BIND(get_missed_crop);
    BIND(can_build, "x", "y", "piece");
    BIND(get_build_cost, "piece");
    BIND(get_build_material, "piece");
    BIND(build, "sim", "x", "y", "piece");
    BIND(has_coop);
    BIND(get_coop_eggs);
    BIND(collect_eggs);
    BIND(get_apple_stage, "x", "y");
    BIND(is_raining);
    BIND(get_preserve_batch);
    BIND(preserves_ready);
    BIND(get_preserve_recipe, "recipe");
    BIND(can_preserve, "recipe");
    BIND(start_preserves, "recipe");
    BIND(collect_preserves);
    BIND(can_brew_health_potion, "brew");
    BIND(brew_health_potion, "brew");
    BIND(get_brew, "brew");
    BIND(get_season);
    BIND(get_season_crops, "season");
    BIND(is_for_sale, "item");
    BIND(knows_raids);
    BIND(can_raid);
    BIND(begin_raid, "world", "map", "seed");
    BIND(end_raid, "world", "won");
    BIND(is_renovated, "project");
    BIND(get_project_cost, "project");
    BIND(can_renovate, "project");
    BIND(renovate, "project", "stars");
    BIND(can_hire, "project");
    BIND(hire, "project");
    BIND(get_meal, "meal");
    BIND(get_meal_stamina, "meal");
    BIND(can_cook, "meal");
    BIND(cook, "meal");
    BIND(get_egg_basket);
    BIND(get_brew_yield);
    BIND(buy, "item", "count");
    BIND(sell, "item", "count");
    BIND(get_sell_offer, "item");
    BIND(get_buy_price, "item", "count");
    BIND(get_sell_price, "item", "count");
    BIND(get_well_price);
    BIND(can_repair_well);
    BIND(repair_well, "stars");
    BIND(upgrade_weapon);
    BIND(carve_rune);
    BIND(get_rune_price);
    BIND(get_upgrade_gain);
    BIND(has_ember);
    BIND(learn_button, "what");
    BIND(has_weapon, "weapon");
    BIND(hold_weapon, "weapon");
    BIND(get_forge_price, "weapon");
    BIND(forge_weapon, "weapon");
    BIND(get_held_weapon);
    BIND(get_skill);
    BIND(get_kept_after_defeat, "number");
    BIND(get_skill_points);
    BIND(get_active);
    BIND(learn_active, "active");
    BIND(knows_skill, "skill");
    BIND(knows_active, "active");
    BIND(use_skill, "skill");
    BIND(use_active, "active");
    BIND(get_slots);
    BIND(put_active, "active", "slot");
    BIND(get_skill_variant, "skill");
    BIND(get_active_variant, "active");
    BIND(choose_skill_variant, "skill", "variant");
    BIND(choose_active_variant, "active", "variant");
    BIND(get_xp);
    BIND(get_mastery, "weapon");
    BIND(knows_special, "weapon");
    BIND(get_special_mastery);
    BIND(knows_second, "weapon");
    BIND(uses_second, "weapon");
    BIND(choose_special, "weapon", "second");
    BIND(get_second_mastery);
    BIND(get_level);
    BIND(get_level_progress);
    BIND(learn_skill, "skill");
    BIND(get_upgrade_price);
    BIND(load_story, "text");
    BIND(talk, "node");
    BIND(is_talking);
    BIND(get_speaker);
    BIND(get_line);
    BIND(get_choices);
    BIND(talk_on);
    BIND(choose, "index");
    BIND(take_talk_events);
    BIND(take_talk_sounds);
    BIND(has_flag, "name");
    BIND(get_goals);
    BIND(has_news, "person");
    BIND(get_news, "person");
    BIND(get_need, "item");
    BIND_NUMBER(NEWS_NONE, bf::News::None);
    BIND_NUMBER(NEWS_CHAT, bf::News::Chat);
    BIND_NUMBER(NEWS_ERRAND, bf::News::Errand);
    BIND(get_friend_level, "person");
    BIND(get_loved_present, "person");
    BIND(can_give, "person", "item");
    BIND(give_present, "person", "item");
    ClassDB::bind_method(D_METHOD("get_first_map", "depth", "mill"), &FarmSim::get_first_map, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("begin_run", "world", "map", "seed", "depth", "mill"), &FarmSim::begin_run, DEFVAL(false));
    BIND(is_mill_open);
    BIND(get_mill_depth);
    BIND(get_depth);
    BIND(get_water);
    BIND(get_can_size);
    BIND(fill_can);
    BIND(is_thirsty, "x", "y");
    BIND(next_room, "world", "map", "seed");
    BIND(end_run, "world", "died");
    BIND(get_day);
    BIND(get_minute);
    BIND(get_money);
    BIND(get_count, "item");
    BIND(get_weapon);
    BIND(has_well);
    BIND(can_descend);
    BIND(get_plots);
    BIND(cheat);
    BIND(ripen);

    BIND_NUMBER(PLOT_STRIDE, kPlotStride);
    BIND_NUMBER(PROJECT_ROOF, bf::Project::Roof);
    BIND_NUMBER(PROJECT_FENCE, bf::Project::Fence);
    BIND_NUMBER(PROJECT_BARN, bf::Project::Barn);
    BIND_NUMBER(PROJECT_FORGE, bf::Project::Forge);
    BIND_NUMBER(PROJECT_COUNT, bf::kProjectCount);
    BIND_NUMBER(MEAL_COUNT, bf::kMeals.size());
    BIND_NUMBER(BREW_COUNT, bf::kBrews.size());
    BIND_NUMBER(PRESERVE_COUNT, bf::kPreserves.size());
    BIND_NUMBER(SEASON_COUNT, bf::kSeasonCount);
    BIND_NUMBER(SEASON_DAYS, bf::kSeasonDays);
    BIND_NUMBER(DUSK, bf::kDusk);
    BIND_NUMBER(EVENING, bf::kEvening);
    BIND_NUMBER(MIDNIGHT, bf::kMidnight);
    BIND_NUMBER(STAMINA, bf::kStamina);
    BIND_NUMBER(TIRED, bf::kTired);

    BIND_NUMBER(WORK_NONE, bf::Work::None);
    BIND_NUMBER(WORK_PLANT, bf::Work::Plant);
    BIND_NUMBER(WORK_WATER, bf::Work::Water);
    BIND_NUMBER(WORK_FEED, bf::Work::Feed);
    BIND_NUMBER(WORK_HARVEST, bf::Work::Harvest);
    BIND_NUMBER(WORK_CHOP, bf::Work::Chop);
    BIND_NUMBER(WORK_BREAK_ROCK, bf::Work::BreakRock);
    BIND_NUMBER(WORK_TILL, bf::Work::Till);
    BIND_NUMBER(WORK_PICK_APPLES, bf::Work::PickApples);
    BIND_NUMBER(BUILD_PATH, bf::Build::Path);
    BIND_NUMBER(BUILD_FENCE, bf::Build::Fence);
    BIND_NUMBER(BUILD_GATE, bf::Build::Gate);
    BIND_NUMBER(BUILD_COOP, bf::Build::Coop);
    BIND_NUMBER(BUILD_APPLE_TREE, bf::Build::AppleTree);
    BIND_NUMBER(BUILD_PRESERVING_SHED, bf::Build::PreservingShed);
    BIND_NUMBER(BUILD_REMOVE, bf::Build::Remove);
    BIND_NUMBER(PRESERVE_JAM, bf::Preserve::Jam);
    BIND_NUMBER(PRESERVE_PICKLES, bf::Preserve::Pickles);

    BIND_NUMBER(CARROT_SEED, bf::Item::CarrotSeed);
    BIND_NUMBER(CABBAGE_SEED, bf::Item::CabbageSeed);
    BIND_NUMBER(PEPPER_SEED, bf::Item::PepperSeed);
    BIND_NUMBER(COMPOST, bf::Item::Compost);
    BIND_NUMBER(CARROT, bf::Item::Carrot);
    BIND_NUMBER(CABBAGE, bf::Item::Cabbage);
    BIND_NUMBER(PEPPER, bf::Item::Pepper);
    BIND_NUMBER(ORE, bf::Item::Ore);
    BIND_NUMBER(OIL, bf::Item::Oil);
    BIND_NUMBER(WOOD, bf::Item::Wood);
    BIND_NUMBER(STONE, bf::Item::Stone);
    BIND_NUMBER(EGG, bf::Item::Egg);
    BIND_NUMBER(SAPLING, bf::Item::Sapling);
    BIND_NUMBER(APPLE, bf::Item::Apple);
    BIND_NUMBER(APPLE_JAM, bf::Item::AppleJam);
    BIND_NUMBER(PICKLED_CABBAGE, bf::Item::PickledCabbage);
    BIND_NUMBER(HEALTH_POTION, bf::Item::HealthPotion);
    BIND_NUMBER(RADISH_SEED, bf::Item::RadishSeed); // the seasons' seeds, then their crops, then the jars
    BIND_NUMBER(RADISH, bf::Item::Radish);
    BIND_NUMBER(STRAWBERRY, bf::Item::Strawberry);
    BIND_NUMBER(BEETROOT, bf::Item::Beetroot);
    BIND_NUMBER(STRAWBERRY_JAM, bf::Item::StrawberryJam);
    BIND_NUMBER(PICKLED_CUCUMBER, bf::Item::PickledCucumber);
    BIND_NUMBER(ITEM_COUNT, bf::kItemCount);
#undef BIND_NUMBER
#undef BIND
}

// --- Renovation ----------------------------------------------------------------

Vector3i FarmSim::get_project_cost(int project) const {
    if (!valid_project(project)) return {};
    const auto &price = bf::spec(to_project(project));
    return {price.wood, price.stone, price.money};
}

Vector4i FarmSim::get_meal(int meal) const {
    if (meal < 0 || meal >= static_cast<int>(bf::kMeals.size())) return {};
    const bf::MealSpec &m = bf::kMeals[static_cast<std::size_t>(meal)];
    return {static_cast<int>(m.first), m.first_count, static_cast<int>(m.second), m.second_count};
}

int FarmSim::get_meal_stamina(int meal) const {
    if (meal < 0 || meal >= static_cast<int>(bf::kMeals.size())) return 0;
    return bf::kMeals[static_cast<std::size_t>(meal)].stamina;
}

void RenovationSim::_bind_methods() {
#define BIND(method, ...) ClassDB::bind_method(D_METHOD(#method, ##__VA_ARGS__), &RenovationSim::method)
    BIND(start, "project", "seed");
    BIND(step, "steer", "button");
    BIND(get_project);
    BIND(get_progress);
    BIND(get_goal);
    BIND(get_mistakes);
    BIND(get_stars);
    BIND(get_cursor);
    BIND(get_target);
    BIND(get_window);
    BIND(get_side);
    BIND(is_resting);
    BIND(is_done);
#undef BIND
}

// --- The winch -----------------------------------------------------------------

void WinchSim::step(float steer, bool cranking) {
    winch_.step(static_cast<int>(std::lround(std::clamp(steer, -1.0f, 1.0f) * bf::kWinchSteer)), cranking);
}

void WinchSim::_bind_methods() {
#define BIND(method, ...) ClassDB::bind_method(D_METHOD(#method, ##__VA_ARGS__), &WinchSim::method)
    BIND(start, "seed");
    BIND(step, "steer", "cranking");
    BIND(get_height);
    BIND(get_swing);
    BIND(get_straight);
    BIND(get_wide);
    BIND(get_slips);
    BIND(get_stars);
    BIND(is_slipping);
    BIND(is_done);
#undef BIND
}

} // namespace godot
