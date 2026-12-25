#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <algorithm>

#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3i.hpp>
#include <godot_cpp/variant/vector4i.hpp>

#include "convert.h"
#include "farm.h"
#include "story.h"
#include "winch.h"
#include "world_sim.h"

namespace godot {

// Godot-facing wrapper around core/farm.h: the day, the field, money, things, repairs, and
// around core/story.h: conversations, goals, friendship.
class FarmSim : public RefCounted {
    GDCLASS(FarmSim, RefCounted)

public:
    // Both take the farm map as text. They return an empty string, or what is wrong.
    String start(const String &map);
    String load_save(const String &text, const String &map);
    String get_save() const;
    // The farm map as the story has changed it: the hedge and its gate (bf::shape_farm).
    String shape_map(const String &map) const { return to_godot(bf::shape_farm(farm_, to_std(map))); }

    bool step() { return farm_.step(); } // true: midnight
    void sleep() { farm_.sleep(); }
    // Stamina: work tires Ben; at 0 he collapses (collapse returns the coins he lost) and wakes the next morning.
    int get_stamina() const { return farm_.stamina(); }
    bool is_exhausted() const { return farm_.exhausted(); }
    int collapse() { return farm_.collapse(); }
    // Food eaten at home gives stamina back: how much an item gives (0: not eaten), whether he can, and eating it.
    int get_food_stamina(int item) const;
    bool can_eat(int item) const;
    bool eat(int item);

    Vector2i get_missed_crop() const { // the cat's plot, or (-1, -1)
        const auto plot = farm_.missed_crop();
        return plot ? Vector2i(plot->first, plot->second) : Vector2i(-1, -1);
    }
    int work_at(int x, int y, int item) const; // WORK_*
    int work(int x, int y, int item, int only);
    bool update_meadow(const Ref<WorldSim> &sim, int x, int y) const {
        return sim.is_valid() && sim->change_meadow(x, y, farm_.meadow_tile(x, y));
    }
    bool can_build(int x, int y, int piece) const;
    int get_build_cost(int piece) const;
    int get_build_material(int piece) const;
    String build(const Ref<WorldSim> &sim, int x, int y, int piece);
    bool has_coop() const { return farm_.has_coop(); }
    int get_coop_eggs() const { return farm_.coop_eggs(); }
    int collect_eggs() { return farm_.collect_eggs(); }
    int get_apple_stage(int x, int y) const { return farm_.apple_stage(x, y); }
    bool is_raining() const { return farm_.raining(); }
    int get_preserve_batch() const { return static_cast<int>(farm_.preserve_batch()); }
    bool preserves_ready() const { return farm_.preserves_ready(); }
    Vector3i get_preserve_recipe(int recipe) const; // ingredient, amount, product
    bool can_preserve(int recipe) const;
    bool start_preserves(int recipe);
    int collect_preserves();
    bool can_brew_health_potion(int brew) const { return farm_.can_brew_health_potion(brew); }
    // Renovation, by PROJECT_*: what it costs (wood, stone, Tobias's coins), doing it with the stars of the
    // mini-game, or paying Tobias.
    bool is_renovated(int project) const { return valid_project(project) && farm_.renovated(to_project(project)); }
    Vector3i get_project_cost(int project) const;
    bool can_renovate(int project) const { return valid_project(project) && farm_.can_renovate(to_project(project)); }
    bool renovate(int project, int stars) { return valid_project(project) && farm_.renovate(to_project(project), stars); }
    bool can_hire(int project) const { return valid_project(project) && farm_.can_hire(to_project(project)); }
    bool hire(int project) { return valid_project(project) && farm_.hire(to_project(project)); }
    // Meals at the stove, by MEAL_*: (item, count, item, count), and the stamina they give.
    Vector4i get_meal(int meal) const;
    int get_meal_stamina(int meal) const;
    bool can_cook(int meal) const { return farm_.can_cook(meal); }
    bool cook(int meal) { return farm_.cook(meal); }
    int get_egg_basket() const { return farm_.egg_basket(); }
    int get_brew_yield() const { return farm_.brew_yield(); }
    bool brew_health_potion(int brew) { return farm_.brew_health_potion(brew); }
    Vector4i get_brew(int brew) const; // (item, count, item, count)
    // 0 spring, 1 summer, 2 autumn; the crops of a season as pairs of seed and fruit.
    int get_season() const { return static_cast<int>(farm_.season()); }
    PackedInt32Array get_season_crops(int season) const;
    bool is_for_sale(int item) const { return item >= 0 && item < bf::kItemCount && farm_.for_sale(static_cast<bf::Item>(item)); }
    // Night raids: ringing the bell loads the arena; end_raid returns the coins won.
    bool knows_raids() const { return farm_.knows_raids(); }
    bool can_raid() const { return farm_.can_raid(); }
    String begin_raid(const Ref<WorldSim> &world, const String &map, int64_t seed);
    int end_raid(const Ref<WorldSim> &world, bool won);

    bool buy(int item, int count);
    bool sell(int item, int count);
    int get_sell_offer(int item) const;
    int get_buy_price(int item, int count) const;
    int get_sell_price(int item, int count) const;

    int get_well_price() const { return bf::kWellPrice; }
    bool can_repair_well() const { return farm_.can_repair_well(); }
    bool repair_well(int stars) { return farm_.repair_well(stars); }
    bool upgrade_weapon() { return farm_.upgrade_weapon(); }
    bool carve_rune() { return farm_.carve_rune(); }
    // WorldSim.WEAPON_*: which he has (the hammer once Marta lent it), which he takes along.
    bool has_weapon(int weapon) const { return valid_weapon(weapon) && farm_.has(static_cast<bf::Weapon>(weapon)); }
    bool hold_weapon(int weapon) { return valid_weapon(weapon) && farm_.hold(static_cast<bf::Weapon>(weapon)); }
    int get_held_weapon() const { return static_cast<int>(farm_.held()); }
    // Marta forges the sword and the spear: ore, money; zero when she does not (yet, or any more).
    Vector2i get_forge_price(int weapon) const;
    bool forge_weapon(int weapon) { return valid_weapon(weapon) && farm_.forge(static_cast<bf::Weapon>(weapon)); }
    // WorldSim.SKILL_*: what the rope does when it lands; points not spent yet.
    int get_skill() const { return static_cast<int>(farm_.skill()); }
    int get_skill_points() const { return farm_.skill_points(); }
    bool learn_skill(int skill) { return skill > 0 && skill < bf::kSkillCount && farm_.learn(static_cast<bf::Skill>(skill)); }
    // WorldSim.ACTIVE_*: what R2 does. Several can be learned; use_* puts a learned one on its button.
    int get_active() const { return static_cast<int>(farm_.active()); }
    bool learn_active(int active) { return valid_active(active) && farm_.learn(static_cast<bf::Active>(active)); }
    // The skill tree: a move can be learned once what is below it on its branch is (bf::Farm::needs).
    bool is_unlocked(int active) const { return valid_active(active) && farm_.unlocked(static_cast<bf::Active>(active)); }
    bool knows_skill(int skill) const { return skill > 0 && skill < bf::kSkillCount && farm_.knows(static_cast<bf::Skill>(skill)); }
    bool knows_active(int active) const { return valid_active(active) && farm_.knows(static_cast<bf::Active>(active)); }
    bool use_skill(int skill) { return skill > 0 && skill < bf::kSkillCount && farm_.use(static_cast<bf::Skill>(skill)); }
    bool use_active(int active) { return valid_active(active) && farm_.use(static_cast<bf::Active>(active)); }
    // L1 and L2: R2 is slot 0, L1 1, L2 2. The moves on them, and putting a learned one on a slot.
    PackedInt32Array get_slots() const;
    bool put_active(int active, int slot) { return valid_active(active) && farm_.put(static_cast<bf::Active>(active), slot); }
    // Rank 2: WorldSim.VARIANT_*; choosing one costs a point the first time, then swaps for free.
    int get_skill_variant(int skill) const {
        return skill > 0 && skill < bf::kSkillCount ? static_cast<int>(farm_.variant(static_cast<bf::Skill>(skill))) : 0;
    }
    int get_active_variant(int active) const {
        return valid_active(active) ? static_cast<int>(farm_.variant(static_cast<bf::Active>(active))) : 0;
    }
    bool choose_skill_variant(int skill, int variant) {
        return skill > 0 && skill < bf::kSkillCount && variant > 0 && variant < bf::kVariantCount &&
               farm_.choose(static_cast<bf::Skill>(skill), static_cast<bf::Variant>(variant));
    }
    bool choose_active_variant(int active, int variant) {
        return valid_active(active) && variant > 0 && variant < bf::kVariantCount &&
               farm_.choose(static_cast<bf::Active>(active), static_cast<bf::Variant>(variant));
    }
    // Special attacks, by WorldSim.WEAPON_*: damage of that weapon's blows that landed, in all; how much teaches its special.
    int get_mastery(int weapon) const { return valid_weapon(weapon) ? farm_.mastery(static_cast<bf::Weapon>(weapon)) : 0; }
    bool knows_special(int weapon) const { return valid_weapon(weapon) && farm_.knows_special(static_cast<bf::Weapon>(weapon)); }
    int get_special_mastery() const { return bf::kSpecialMastery; }
    // The second special of a weapon, and which of the two a full bar makes.
    bool knows_second(int weapon) const { return valid_weapon(weapon) && farm_.knows_second(static_cast<bf::Weapon>(weapon)); }
    bool uses_second(int weapon) const { return valid_weapon(weapon) && farm_.uses_second(static_cast<bf::Weapon>(weapon)); }
    bool choose_special(int weapon, bool second) {
        return valid_weapon(weapon) && farm_.choose_special(static_cast<bf::Weapon>(weapon), second);
    }
    int get_second_mastery() const { return bf::kSecondMastery; }
    // Experience: in all, the level (from 0), and of this level so far and needed (zero at the last).
    int get_xp() const { return farm_.xp(); }
    int get_level() const { return farm_.level(); }
    Vector2i get_level_progress() const {
        const auto [now, needed] = farm_.level_progress();
        return {now, needed};
    }
    Vector2i get_upgrade_price() const; // ore, money; zero at the last level
    int get_upgrade_gain() const { return bf::level_damage(farm_.weapon() + 1) - bf::level_damage(farm_.weapon()); } // percent
    Vector2i get_rune_price() const; // the ember rune: ore, money; zero before +3 and once he has it
    bool has_ember() const { return farm_.has_ember(); }

    PackedStringArray load_story(const String &text); // returns what is wrong with it
    // Starts a conversation; false if there is nothing to say now.
    bool talk(const String &node) { return talk_.start(story_, farm_, to_std(node)); }
    bool is_talking() const { return talk_.active(); }
    String get_speaker() const { return to_godot(talk_.speaker()); }
    String get_line() const { return to_godot(talk_.text()); }
    PackedStringArray get_choices() const { return to_array(talk_.choices()); }
    void talk_on() { talk_.next(story_, farm_); }
    void choose(int index) { talk_.choose(story_, farm_, index); }
    PackedStringArray take_talk_events() { return to_array(talk_.take_events()); }
    PackedStringArray take_talk_sounds() { return to_array(talk_.take_sounds()); }

    bool has_flag(const String &name) const { return farm_.flag(to_std(name)); }
    // What Ben has once done himself, so that the game stops showing him the button: flag knows_<what>.
    void learn_button(const String &what) { farm_.set_flag("knows_" + to_std(what), true); }
    PackedStringArray get_goals() const { return to_array(story_.goals(farm_)); }
    // People by their key in the story, e.g. "marta".
    bool has_news(const String &person) const { return story_.has_news(to_std(person), farm_); }
    int get_news(const String &person) const { return static_cast<int>(story_.news(to_std(person), farm_)); } // NEWS_*
    // What open errands will take of an item (-1: money): [number, why], number 0 if nothing.
    Array get_need(int item) const;
    int get_friend_level(const String &person) const;
    int get_loved_present(const String &person) const; // an item
    bool can_give(const String &person, int item) const;
    int give_present(const String &person, int item); // returns the points

    // The map the first room of a run down to this floor would have today (its rooms may be shuffled).
    String get_first_map(int depth, bool mill) const;
    // Loads the first room (or the next one after it) into the world with what Ben has on him. The map is shaped
    // for the room first: its door becomes the chest in a floor's last room.
    String begin_run(const Ref<WorldSim> &world, const String &map, int64_t seed, int depth, bool mill);
    String next_room(const Ref<WorldSim> &world, const String &map, int64_t seed) const;
    void end_run(const Ref<WorldSim> &world, bool died);

    int get_depth() const { return farm_.depth(); }
    bool is_mill_open() const { return farm_.mill_open(); } // the Drowned Mill, down the same well
    int get_mill_depth() const { return farm_.mill_depth(); } // its deepest open floor, from 0
    int get_kept_after_defeat(int number) const { return farm_.kept_after_defeat(number); }
    int get_water() const { return farm_.water(); }
    int get_can_size() const { return farm_.can_size(); }
    void fill_can() { farm_.fill_can(); }
    bool is_thirsty(int x, int y) const { return farm_.thirsty(x, y); }

    int get_day() const { return farm_.day(); }
    int get_minute() const { return farm_.minute(); }
    int get_money() const { return farm_.money(); }
    int get_count(int item) const;
    int get_weapon() const { return farm_.weapon(); } // level
    bool has_well() const { return farm_.well(); }
    bool can_descend() const { return farm_.can_descend(); }

    // Per plot: x, y, crop (-1: none), stage (0 seeds to 3 ripe), 1 if wet.
    PackedInt32Array get_plots() const;

    void ripen() { farm_.ripen(); } // debug: everything sown is ripe
    void cheat(); // debug: money, ore and one of everything

protected:
    static void _bind_methods();

private:
    static bool valid_project(int project) { return project >= 0 && project < bf::kProjectCount; }
    static bf::Project to_project(int project) { return static_cast<bf::Project>(project); }
    static bool valid_weapon(int weapon) { return weapon >= 0 && weapon < bf::kWeaponCount; }
    static bool valid_active(int active) { return active > 0 && active < bf::kActiveCount; }
    static PackedStringArray to_array(const std::vector<std::string> &texts);

    bf::Farm farm_;
    bf::Story story_;
    bf::Talk talk_;
};

// The mini-game of the well, see core/winch.h.
class WinchSim : public RefCounted {
    GDCLASS(WinchSim, RefCounted)

public:
    void start(int64_t seed) { winch_ = bf::Winch(static_cast<std::uint64_t>(seed)); }
    void step(float steer, bool cranking); // steer: -1 to 1

    float get_height() const { return static_cast<float>(winch_.height()) / bf::kWinchTop; }  // 0 to 1
    float get_swing() const { return static_cast<float>(winch_.swing()) / bf::kWinchLimit; } // -1 to 1
    float get_straight() const { return static_cast<float>(bf::kWinchStraight) / bf::kWinchLimit; }
    float get_wide() const { return static_cast<float>(bf::kWinchWide) / bf::kWinchLimit; }
    int get_slips() const { return winch_.slips(); }
    int get_stars() const { return winch_.stars(); }
    bool is_slipping() const { return winch_.slipping(); }
    bool is_done() const { return winch_.done(); }

protected:
    static void _bind_methods();

private:
    bf::Winch winch_;
};

// The renovation mini-games, see core/renovation.h.
class RenovationSim : public RefCounted {
    GDCLASS(RenovationSim, RefCounted)

public:
    void start(int project, int64_t seed) {
        game_ = bf::Renovation(static_cast<bf::Project>(std::clamp(project, 0, bf::kProjectCount - 1)),
                               static_cast<std::uint64_t>(seed));
    }
    void step(float steer, bool button) { game_.step(steer > 0.5f ? 1 : steer < -0.5f ? -1 : 0, button); }

    int get_project() const { return static_cast<int>(game_.project()); }
    int get_progress() const { return game_.progress(); }
    int get_goal() const { return game_.goal(); }
    int get_mistakes() const { return game_.mistakes(); }
    int get_stars() const { return game_.stars(); }
    int get_cursor() const { return game_.cursor(); }
    int get_target() const { return game_.target(); }
    int get_window() const { return game_.window(); }
    int get_side() const { return game_.side(); }
    bool is_resting() const { return game_.resting(); }
    bool is_done() const { return game_.done(); }

protected:
    static void _bind_methods();

private:
    bf::Renovation game_;
};

} // namespace godot
