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

int stage(const bf::Plot &plot) {
    if (plot.ripe()) return kRipeStage;
    if (plot.grown == 0) return 0;
    return plot.grown * 2 >= bf::spec(plot.crop).days ? 2 : 1;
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

int FarmSim::work_at(int x, int y, int item) const {
    return valid(item) ? static_cast<int>(farm_.work_at(x, y, to_item(item))) : 0;
}

int FarmSim::work(int x, int y, int item, int only) {
    return valid(item) ? static_cast<int>(farm_.work(x, y, to_item(item), static_cast<bf::Work>(only))) : 0;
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

String FarmSim::get_first_map(int depth) const {
    bf::Farm after = farm_;
    return to_godot(bf::room_map(after.begin_run(depth)));
}

String FarmSim::begin_run(const Ref<WorldSim> &world, const String &map, int64_t seed, int depth) {
    if (world.is_null() || !farm_.can_descend()) return "the way down is closed";
    bf::Farm after = farm_;
    const bf::Setup setup = after.begin_run(depth);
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
    BIND(step);
    BIND(sleep);
    BIND(work_at, "x", "y", "item");
    BIND(work, "x", "y", "item", "only");
    BIND(buy, "item", "count");
    BIND(sell, "item", "count");
    BIND(get_sell_offer, "item");
    BIND(get_buy_price, "item", "count");
    BIND(get_sell_price, "item", "count");
    BIND(get_well_price);
    BIND(can_repair_well);
    BIND(repair_well, "stars");
    BIND(upgrade_weapon);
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
    BIND(get_first_map, "depth");
    BIND(begin_run, "world", "map", "seed", "depth");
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

    BIND_NUMBER(PLOT_STRIDE, kPlotStride);
    BIND_NUMBER(EVENING, bf::kEvening);
    BIND_NUMBER(MIDNIGHT, bf::kMidnight);

    BIND_NUMBER(WORK_NONE, bf::Work::None);
    BIND_NUMBER(WORK_PLANT, bf::Work::Plant);
    BIND_NUMBER(WORK_WATER, bf::Work::Water);
    BIND_NUMBER(WORK_FEED, bf::Work::Feed);
    BIND_NUMBER(WORK_HARVEST, bf::Work::Harvest);

    BIND_NUMBER(CARROT_SEED, bf::Item::CarrotSeed);
    BIND_NUMBER(CABBAGE_SEED, bf::Item::CabbageSeed);
    BIND_NUMBER(PEPPER_SEED, bf::Item::PepperSeed);
    BIND_NUMBER(COMPOST, bf::Item::Compost);
    BIND_NUMBER(CARROT, bf::Item::Carrot);
    BIND_NUMBER(CABBAGE, bf::Item::Cabbage);
    BIND_NUMBER(PEPPER, bf::Item::Pepper);
    BIND_NUMBER(ORE, bf::Item::Ore);
    BIND_NUMBER(OIL, bf::Item::Oil);
    BIND_NUMBER(ITEM_COUNT, bf::kItemCount);
#undef BIND_NUMBER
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
