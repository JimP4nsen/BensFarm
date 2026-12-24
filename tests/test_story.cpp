#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "check.h"
#include "farm.h"
#include "rng.h"
#include "story.h"
#include "world.h"

using namespace bf;

namespace {

std::string read_file(const std::string &path) {
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

Farm new_farm() {
    TileMap map;
    CHECK(map.load(read_file(BF_MAP_DIR "/farm.txt")).empty());
    Farm farm;
    farm.start(map);
    return farm;
}

Story parse(const std::string &text) {
    std::vector<std::string> errors;
    Story story = Story::parse(text, errors);
    for (const std::string &error : errors) std::printf("  %s\n", error.c_str());
    CHECK(errors.empty());
    return story;
}

const Story &act1() {
    static const Story story = parse(read_file(BF_STORY_DIR "/act1.story"));
    return story;
}

// Talks to the end. At each menu it takes the first wanted choice that is offered, otherwise the last one.
// Returns the events.
std::vector<std::string> talk(Farm &farm, const std::string &node, std::vector<std::string> wanted = {}) {
    Talk t;
    t.start(act1(), farm, node);
    for (int i = 0; t.active() && i < 200; ++i) {
        if (t.choices().empty()) {
            t.next(act1(), farm);
            continue;
        }
        int pick = static_cast<int>(t.choices().size()) - 1;
        for (std::size_t c = 0; c < t.choices().size(); ++c) {
            const auto found = std::find_if(wanted.begin(), wanted.end(), [&](const std::string &w) {
                return t.choices()[c].find(w) != std::string::npos;
            });
            if (found == wanted.end()) continue;
            wanted.erase(found);
            pick = static_cast<int>(c);
            break;
        }
        t.choose(act1(), farm, pick);
    }
    CHECK(!t.active());
    CHECK(wanted.empty()); // everything could be chosen
    return t.take_events();
}

int below(Rng &rng, int limit) { return static_cast<int>(rng.uniform(0, limit - 1)); }

std::string first_goal(const Farm &farm) {
    const auto goals = act1().goals(farm);
    return goals.empty() ? "" : goals.front();
}

bool starts(Farm farm, const std::string &node) {
    Talk t;
    return t.start(act1(), farm, node);
}

} // namespace

TEST(a_conversation_runs_through_lines_conditions_and_choices) {
    const Story story = parse("node a\n"
                              "  [seen] goto b\n"
                              "  Iwan: Hello: you.\n"
                              "  set seen\n"
                              "  : It rains.\n"
                              "  > [carrot>=1] Carrot -> c\n"
                              "  > [!seen] Never -> b\n"
                              "  > Bye -> end\n"
                              "node b\n"
                              "  Iwan: Again?\n"
                              "node c\n"
                              "  take carrot 5\n"
                              "  give money 10\n"
                              "  friend iwan 2\n"
                              "  event shop\n");
    Farm farm = new_farm();
    farm.add(Item::Carrot, 1);
    const int money = farm.money();
    Talk t;
    CHECK(t.start(story, farm, "a"));
    CHECK(t.speaker() == "Iwan" && t.text() == "Hello: you." && t.choices().empty());
    t.next(story, farm);
    CHECK(t.speaker().empty() && t.text() == "It rains.");
    CHECK_EQ(t.choices().size(), 2u);
    t.next(story, farm); // does not skip the menu
    t.choose(story, farm, 7);
    CHECK(t.active());
    t.choose(story, farm, 0);
    CHECK(!t.active());
    CHECK_EQ(farm.count(Item::Carrot), 0); // never below nothing
    CHECK_EQ(farm.money(), money + 10);
    CHECK_EQ(farm.friendship(Person::Iwan), 2);
    const auto events = t.take_events();
    CHECK(events.size() == 1 && events[0] == "shop");
    CHECK(t.start(story, farm, "a") && t.text() == "Again?");
    CHECK(!t.start(story, farm, "nobody"));
}

TEST(a_story_that_goes_in_circles_ends) {
    const Story story = parse("node a\n  goto b\nnode b\n  goto a\n");
    Farm farm = new_farm();
    Talk t;
    CHECK(!t.start(story, farm, "a"));
}

TEST(mistakes_in_a_story_are_found) {
    for (const char *bad : {
             "hello\n", "  Iwan: No node.\n", "node A\n", "node end\n", "node a\nnode a\n", "goal [x]\n", "news bob\n",
             "node a\n  goto nowhere\n", "node a\n  > Text -> nowhere\n", "node a\n  > Text\n", "node a\n  give spaceship 1\n",
             "node a\n  give carrot\n", "node a\n  take carrot -1\n", "node a\n  friend bob 1\n", "node a\n  [x Iwan: Hi.\n",
             "node a\n  [x]\n", "node a\n  [carrots>=1] end\n", "node a\n  [carrot>1] end\n", "node a\n  [carrot>=x] end\n",
             "node a\n  set Two Words\n", "node a\n  dance\n", "node a\n  Iwan:\n", "node a\n  end now\n",
         }) {
        std::vector<std::string> errors;
        Story::parse(bad, errors);
        if (errors.empty()) std::printf("not found: %s\n", bad);
        CHECK(!errors.empty());
    }
}

// --- The game's story -------------------------------------------------------------------------------

TEST(the_story_fits_on_the_screen_and_uses_what_the_game_knows) {
    std::set<std::string> events{"shop", "anvil", "skills", "gate", "cat_follows"};
    for (const PersonSpec &person : kPeople) events.insert(std::string("present_") + person.key);
    const std::set<std::string> speakers{"", "Ben", "Iwan", "Marta", "Grete", "Lo", "Tobias", "Dr. Aas", "Quill", "Wick", "The letter", "The note", "The list"};
    for (const auto &[id, body] : act1().nodes()) {
        int choices = 0;
        for (const Statement &st : body) {
            const bool good = (st.op != Op::Say || (st.b.size() <= 170 && speakers.contains(st.a))) &&
                              (st.op != Op::Choice || st.a.size() <= 50) && (st.op != Op::Event || events.contains(st.a));
            if (!good) std::printf("line %d: %s: %s (%zu)\n", st.line, st.a.c_str(), st.b.c_str(), st.b.size());
            CHECK(good);
            choices += st.op == Op::Choice;
        }
        CHECK(choices <= 7);
    }
    const std::set<std::string> sounds{"clonk", "sizzle", "spoon_far", "rustle", "grow", "snip", "water"}; // those of godot/scripts/sfx.gd that the story plays
    for (const std::string &sound : act1().sounds()) CHECK(sounds.contains(sound));
    for (const char *node : {"morning", "town", "lunch", "well", "well_repaired", "first_descent", "skill_point", "basket", "wheel", "fence", "board", "cat",
                             "house_stove", "house_table", "house_books"}) {
        CHECK(act1().node(node) != nullptr);
    }
    for (const PersonSpec &person : kPeople) {
        CHECK(act1().node(person.key) != nullptr);
        CHECK(act1().node(std::string("present_") + person.key) != nullptr);
        CHECK(act1().node(std::string("present_loved_") + person.key) != nullptr);
    }
}

TEST(act_one_can_be_played_from_the_arrival_to_the_well) {
    Farm farm = new_farm();
    CHECK(starts(farm, "morning"));
    talk(farm, "morning");
    CHECK(!starts(farm, "morning")); // the arrival only once
    CHECK(first_goal(farm).find("Harvest") != std::string::npos); // what Ben has: a ripe row
    {
        Farm harvested = farm;
        for (const Plot &plot : farm.plots()) harvested.work(plot.x, plot.y, Item::CarrotSeed, Work::Harvest);
        CHECK(first_goal(harvested).find("Grete") != std::string::npos);
    }
    CHECK(starts(farm, "town"));
    talk(farm, "town");
    CHECK(!starts(farm, "town"));

    // Day 1: the town. The field has four ripe carrots.
    CHECK(act1().has_news("grete", farm));
    CHECK(talk(farm, "grete", {"Show me"}) == std::vector<std::string>{"shop"});
    CHECK_EQ(farm.count(Item::CabbageSeed), 2);
    CHECK(talk(farm, "marta").empty());
    farm.add(Item::Carrot, 4);
    const int money = farm.money();
    talk(farm, "iwan", {"knots", "three carrots"});
    CHECK_EQ(farm.money(), money + 40);
    CHECK_EQ(farm.count(Item::Carrot), 1);
    CHECK(farm.flag("soup_done") && farm.flag("said_knots"));
    CHECK(!farm.can_repair_well());

    // Day 2: the thief, and the way to Iwan and Marta.
    farm.sleep();
    talk(farm, "morning");
    CHECK_EQ(farm.count(Item::Carrot), 0);
    CHECK(first_goal(farm).find("footprints") != std::string::npos);
    talk(farm, "well", {"name"});
    CHECK(farm.flag("met_lunch"));
    CHECK(act1().has_news("iwan", farm));
    talk(farm, "iwan", {"lives in my well"});
    talk(farm, "marta", {"hinges"});
    CHECK(!farm.flag("winch_parts")); // Lo does not know him yet

    // Day 3: the harvest.
    farm.sleep();
    CHECK(!starts(farm, "morning"));
    farm.add(Item::Carrot, 6);
    CHECK(act1().has_news("lo", farm));
    talk(farm, "lo");
    CHECK(farm.flag("bet_won"));
    CHECK_EQ(farm.count(Item::Cabbage), 1);
    CHECK_EQ(farm.count(Item::Carrot), 6); // only shown
    CHECK(first_goal(farm).find("Marta") != std::string::npos);
    talk(farm, "marta");
    CHECK(farm.flag("winch_parts"));
    CHECK(first_goal(farm).find("Repair") != std::string::npos);
    CHECK(starts(farm, "well")); // says what is missing
    farm.add_money(kWellPrice);
    CHECK(farm.repair_well(2));
    talk(farm, "well_repaired");
    CHECK(first_goal(farm).find("Climb") != std::string::npos);
    CHECK(starts(farm, "first_descent"));
    talk(farm, "first_descent");
    CHECK(!starts(farm, "first_descent"));

    // Afterwards: an errand for everybody, then nothing is left to do.
    farm.add(Item::Ore, 9);
    farm.add(Item::Pepper, 2);
    farm.add(Item::Cabbage, 2);
    farm.add(Item::Compost, 3);
    for (int day = 0; day < 6; ++day) {
        farm.sleep();
        for (const PersonSpec &person : kPeople) {
            const char *who = person.key;
            for (int again = 0; again < 3; ++again) {
                Talk t;
                t.start(act1(), farm, who);
                while (t.active()) {
                    if (t.choices().empty()) {
                        t.next(act1(), farm);
                        continue;
                    }
                    int pick = static_cast<int>(t.choices().size()) - 1;
                    for (int c = 0; c < static_cast<int>(t.choices().size()); ++c) {
                        const std::string &text = t.choices()[static_cast<std::size_t>(c)];
                        for (const char *errand : {"Five pieces", "Here they are", "peppers", "Three cabbages", "three here",
                                                   "Four pieces", "Three bags", "sign", "Two carrots"}) {
                            if (text.find(errand) != std::string::npos) pick = c;
                        }
                    }
                    t.choose(act1(), farm, pick);
                }
            }
        }
    }
    CHECK(farm.flag("ore_done") && farm.flag("stew_done") && farm.flag("cabbage_done"));
    for (const std::string &goal : act1().goals(farm)) std::printf("still open: %s\n", goal.c_str());
    CHECK(act1().goals(farm).empty());
    for (int i = 0; i < kPersonCount; ++i) {
        const Person person = static_cast<Person>(i);
        CHECK_EQ(farm.friend_level(person), static_cast<int>(kFriendLevels.size()));
        CHECK(farm.flag(std::string(spec(person).key) + "_two"));
        CHECK(!act1().has_news(spec(person).key, farm));
    }
}

TEST(goals_count_needs_warn_and_marks_tell_errands_from_chats) {
    const Story story = parse("goal [!done] Bring {carrot} of 3, day {day}\n"
                              "need carrot 3 [!done] the soup\n"
                              "need carrot 6 [!done, big] the bet\n"
                              "need money 80 [!done] the well\n"
                              "news iwan [!done, carrot>=3]\n"
                              "chat iwan [!done]\n"
                              "chat lo [!done]\n"
                              "node n\n"
                              "  sound clonk\n"
                              "  : Clonk.\n"
                              "  : Again.\n");
    Farm farm = new_farm();
    CHECK(story.goals(farm) == std::vector<std::string>{"Bring 0 of 3, day 1"});
    farm.add(Item::Carrot, 2);
    CHECK(story.goals(farm) == std::vector<std::string>{"Bring 2 of 3, day 1"});

    CHECK_EQ(story.need("carrot", farm).number, 3);
    CHECK(story.need("carrot", farm).why == "the soup");
    farm.set_flag("big", true);
    CHECK_EQ(story.need("carrot", farm).number, 6); // the most of all, not the sum: Lo only looks
    CHECK(story.need("carrot", farm).why == "the bet");
    CHECK_EQ(story.need("money", farm).number, 80);
    CHECK_EQ(story.need("ore", farm).number, 0);

    CHECK(story.news("iwan", farm) == News::Chat);
    farm.add(Item::Carrot, 1);
    CHECK(story.news("iwan", farm) == News::Errand); // an errand wins over a chat
    CHECK(story.news("lo", farm) == News::Chat);
    CHECK(story.news("marta", farm) == News::None);
    farm.set_flag("done", true);
    CHECK(story.goals(farm).empty() && story.need("carrot", farm).number == 0 && !story.has_news("iwan", farm));

    Talk t;
    CHECK(t.start(story, farm, "n"));
    CHECK(t.take_sounds() == std::vector<std::string>{"clonk"}); // with the first line
    t.next(story, farm);
    CHECK(t.take_sounds().empty());

    std::vector<std::string> errors;
    Story::parse("goal Bring {nothing}\nneed carrot x why\nneed rope 3 why\nneed carrot 3 [a]\n", errors);
    CHECK_EQ(errors.size(), 4u);
}

// Everything a conversation says, one line each, choosing the last choice at each menu.
std::vector<std::string> lines_of(Farm &farm, const std::string &node) {
    std::vector<std::string> out;
    Talk t;
    t.start(act1(), farm, node);
    for (int i = 0; t.active() && i < 200; ++i) {
        out.push_back(t.text());
        if (t.choices().empty()) {
            t.next(act1(), farm);
        } else {
            t.choose(act1(), farm, static_cast<int>(t.choices().size()) - 1);
        }
    }
    return out;
}

int lines_with(const std::vector<std::string> &lines, const std::string &word) {
    return static_cast<int>(std::count_if(lines.begin(), lines.end(),
                                          [&](const std::string &line) { return line.find(word) != std::string::npos; }));
}

// The thief of the second morning takes one carrot, or the bread if there is none, never both.
TEST(the_thief_takes_a_carrot_or_the_bread) {
    for (const int carrots : {0, 1, 2, 7}) {
        Farm farm = new_farm();
        talk(farm, "morning");
        farm.add(Item::Carrot, carrots - farm.count(Item::Carrot));
        farm.sleep();
        TileMap map;
        CHECK(map.load(read_file(BF_MAP_DIR "/farm.txt")).empty());
        const std::string saved = farm.save(); // the game saves just before the morning node

        for (int round = 0; round < 2; ++round) {
            const std::vector<std::string> lines = lines_of(farm, "morning");
            CHECK_EQ(lines_with(lines, "carrot is missing"), carrots >= 1 ? 1 : 0);
            CHECK_EQ(lines_with(lines, "bread"), carrots >= 1 ? 0 : 1);
            CHECK_EQ(lines_with(lines, "footprints"), 1);
            CHECK_EQ(farm.count(Item::Carrot), std::max(carrots - 1, 0));
            CHECK(farm.flag("footprints"));
            CHECK(!starts(farm, "morning")); // told once

            Farm loaded; // a reload of that morning tells it again from the start
            CHECK(loaded.load(saved, map).empty());
            farm = loaded;
        }
    }
}

// --- The first days as a player would play them: real plots, the shop and sleep, nothing given -----------

// Does `job` on up to `limit` plots; returns how many.
int on_plots(Farm &farm, Work job, Item in_hand, int limit = 1000) {
    int done = 0;
    for (const Plot &plot : std::vector<Plot>(farm.plots())) {
        if (done < limit && farm.work(plot.x, plot.y, in_hand, job) == job) ++done;
    }
    return done;
}

int harvest(Farm &farm) { return on_plots(farm, Work::Harvest, Item::CarrotSeed); }
int plant_carrots(Farm &farm) { return on_plots(farm, Work::Plant, Item::CarrotSeed); }
int water(Farm &farm) { return on_plots(farm, Work::Water, Item::CarrotSeed); }

TEST(the_first_day_points_at_the_field_and_the_cart) {
    Farm farm = new_farm();
    talk(farm, "morning");
    CHECK_EQ(farm.value("ripe").value_or(-1), 4);
    CHECK(first_goal(farm).find("Harvest") != std::string::npos);
    harvest(farm);
    CHECK_EQ(farm.value("ripe").value_or(-1), 0);
    CHECK(first_goal(farm).find("Grete") != std::string::npos);
    CHECK(act1().news("grete", farm) == News::Errand);
    CHECK(act1().news("tobias", farm) == News::Chat); // strangers in the crowd are optional

    // In town Lo wants six at once, and the counts show how far Ben is.
    talk(farm, "grete");
    talk(farm, "iwan", {"knots"});
    talk(farm, "marta");
    const auto goals = act1().goals(farm);
    CHECK(std::find(goals.begin(), goals.end(), "Bring Iwan 3 carrots for his soup (4/3)") != goals.end());
    CHECK(std::find(goals.begin(), goals.end(), "Show Lo 6 carrots at once, he only looks (4/6)") != goals.end());
    CHECK_EQ(act1().need("carrot", farm).number, 6);

    // The thief comes on the next morning, before anything else.
    farm.sleep();
    talk(farm, "morning");
    CHECK(first_goal(farm).find("footprints") != std::string::npos);
}

// Day 1 for both routes: the arrival, the town, and a field of four ripe carrots and three sprouts.
void first_morning(Farm &farm) {
    talk(farm, "morning");
    CHECK_EQ(harvest(farm), 4);
    CHECK_EQ(plant_carrots(farm), kStartSeeds);
    CHECK_EQ(water(farm), 3 + kStartSeeds); // the sprouts and the seeds, one can is enough
    talk(farm, "town");
    talk(farm, "grete");
    talk(farm, "marta");
}

// After the well: Ben goes down with food.
void open_the_well(Farm &farm) {
    CHECK(farm.can_repair_well());
    CHECK(farm.repair_well(1)); // the worst winch still pays
    talk(farm, "well_repaired");
    talk(farm, "first_descent");
    const Setup setup = farm.begin_run();
    CHECK_EQ(setup.food[0], kCarry);
}

// Lo first: keep the carrots of day 1, so that Lo sees six on day 2.
TEST(the_well_opens_on_day_two_when_lo_sees_the_carrots_first) {
    Farm farm = new_farm();
    first_morning(farm);
    talk(farm, "iwan", {"knots"}); // no soup yet
    CHECK(!farm.flag("soup_done"));

    farm.sleep();
    talk(farm, "morning");
    CHECK_EQ(farm.count(Item::Carrot), 3); // Lunch took one
    CHECK_EQ(harvest(farm), 3);
    talk(farm, "well", {"name"});
    talk(farm, "lo");
    CHECK(farm.flag("bet_won"));
    talk(farm, "iwan", {"lives in my well"});
    talk(farm, "iwan", {"Three carrots"});
    CHECK(farm.flag("asked_down") && farm.flag("soup_done"));
    CHECK(farm.sell(Item::Cabbage, 1)); // Lo's prize
    talk(farm, "marta");
    CHECK(farm.flag("winch_parts"));
    CHECK_EQ(farm.day(), 2);
    CHECK_EQ(farm.money(), 90);
    CHECK_EQ(farm.count(Item::Carrot), 3);
    open_the_well(farm);
}

// Soup first: Iwan gets the carrots on day 1, and the second sowing has to ripen for Lo.
TEST(the_well_opens_on_day_three_when_the_soup_comes_first) {
    Farm farm = new_farm();
    first_morning(farm);
    talk(farm, "iwan", {"knots", "three carrots"});
    CHECK(farm.flag("soup_done"));

    farm.sleep();
    talk(farm, "morning");
    CHECK_EQ(farm.count(Item::Carrot), 0); // Lunch took the last one
    CHECK_EQ(harvest(farm), 3);
    CHECK_EQ(water(farm), 1); // the can is nearly empty
    farm.fill_can();          // at the pond
    CHECK_EQ(water(farm), kStartSeeds - 1);
    talk(farm, "well", {"name"});
    talk(farm, "iwan", {"lives in my well"});
    CHECK(!farm.flag("bet_won"));

    farm.sleep();
    CHECK(!starts(farm, "morning"));
    CHECK_EQ(harvest(farm), kStartSeeds);
    talk(farm, "lo");
    CHECK(farm.flag("bet_won"));
    CHECK(farm.sell(Item::Cabbage, 1));
    talk(farm, "marta");
    CHECK(farm.flag("winch_parts"));
    CHECK_EQ(farm.day(), 3);
    CHECK_EQ(farm.money(), 90);
    CHECK_EQ(farm.count(Item::Carrot), 11);

    // A pack of seeds leaves too little for the well; the carrots Ben cannot carry down pay for it.
    CHECK(farm.buy(Item::CarrotSeed, 5));
    CHECK(!farm.can_repair_well());
    const int surplus = farm.sell_offer(Item::Carrot);
    CHECK_EQ(surplus, 11 - kCarry);
    CHECK(farm.sell(Item::Carrot, surplus));
    open_the_well(farm);
}

// Whatever the order and the answers: no conversation gets stuck, everything can be paid, and the well is
// opened in the end.
TEST(act_one_works_in_any_order) {
    std::set<std::string> seen;
    int slowest = 0;
    for (std::uint64_t seed = 1; seed <= 200; ++seed) {
        Rng rng(seed);
        Farm farm = new_farm();
        int day = 1;
        for (; day <= 60 && !farm.flag("ore_done"); ++day) {
            std::vector<std::string> nodes{"morning"};
            for (int i = 0; i < 16; ++i) {
                static const std::vector<std::string> kPlaces{"marta", "iwan",  "grete", "lo",    "tobias", "aas",
                                                              "quill", "wick",  "well",  "lunch", "town",   "board"};
                nodes.push_back(kPlaces[static_cast<std::size_t>(below(rng, static_cast<int>(kPlaces.size())))]);
            }
            for (const std::string &node : nodes) {
                if (node == "well" && farm.can_repair_well() && farm.repair_well(1)) {
                    talk(farm, "well_repaired");
                    talk(farm, "first_descent");
                    continue;
                }
                if ((node == "well" && farm.well()) || (node == "lunch" && !farm.flag("met_lunch"))) continue;
                const Farm before = farm;
                Talk t;
                t.start(act1(), farm, node);
                int lines = 0;
                for (; t.active() && lines < 100; ++lines) {
                    seen.insert(t.text());
                    if (t.choices().empty()) {
                        t.next(act1(), farm);
                    } else {
                        t.choose(act1(), farm, below(rng, static_cast<int>(t.choices().size())));
                    }
                }
                CHECK(lines < 100);
                CHECK(farm.money() >= before.money());
            }
            // What a lazy farmer harvests and sells.
            farm.add(Item::Carrot, below(rng, 4));
            farm.add(Item::Cabbage, below(rng, 2));
            farm.add(Item::Pepper, below(rng, 2));
            farm.add_money(below(rng, 20));
            if (farm.flag("first_descent")) farm.add(Item::Ore, 2);
            farm.sleep();
        }
        CHECK(farm.flag("ore_done"));
        slowest = std::max(slowest, day);
    }
    int lines = 0;
    for (const auto &[id, body] : act1().nodes()) {
        for (const Statement &st : body) lines += st.op == Op::Say;
    }
    std::printf("  act 1: %d lines, %zu seen in 200 random plays, at most %d days\n", lines, seen.size(), slowest);
}

TEST(nobody_ends_up_without_seeds_and_money) {
    Farm farm = new_farm();
    talk(farm, "grete");
    farm.add(Item::CarrotSeed, -farm.count(Item::CarrotSeed));
    farm.add(Item::CabbageSeed, -farm.count(Item::CabbageSeed));
    farm.add_money(-farm.money());
    talk(farm, "grete");
    CHECK_EQ(farm.count(Item::CarrotSeed), 5);
}

// --- Friends -------------------------------------------------------------------------------------------

TEST(presents_once_a_day) {
    Farm farm = new_farm();
    CHECK_EQ(farm.give_present(Person::Iwan, Item::Carrot), 0); // has none
    farm.add(Item::Carrot, 3);
    farm.add(Item::Compost, 1);
    CHECK_EQ(farm.give_present(Person::Iwan, Item::CarrotSeed), 0);
    CHECK_EQ(farm.give_present(Person::Iwan, Item::Compost), 0);
    CHECK_EQ(farm.give_present(Person::Iwan, Item::Carrot), kLovedPresent);
    CHECK_EQ(farm.give_present(Person::Iwan, Item::Carrot), 0); // once a day
    CHECK_EQ(farm.give_present(Person::Marta, Item::Carrot), kPresent);
    CHECK_EQ(farm.count(Item::Carrot), 1);
    farm.sleep();
    CHECK_EQ(farm.give_present(Person::Iwan, Item::Carrot), kLovedPresent);
    CHECK_EQ(farm.friendship(Person::Iwan), 2 * kLovedPresent);
    CHECK_EQ(farm.friend_level(Person::Iwan), 1);
}

TEST(friends_help) {
    Farm farm = new_farm();
    farm.add(Item::Carrot, 10);
    farm.add(Item::Ore, 100);
    farm.add_money(1000);
    const int seeds = farm.buy_price(Item::CabbageSeed, 5);
    const int carrots = farm.sell_price(Item::Carrot, 5);
    const int upgrade = farm.next_upgrade()->money;
    for (int i = 0; i < kPersonCount; ++i) farm.befriend(static_cast<Person>(i), kFriendLevels.back());
    CHECK(farm.buy_price(Item::CabbageSeed, 5) < seeds);
    CHECK(farm.sell_price(Item::Carrot, 5) > carrots);
    CHECK(farm.next_upgrade()->money < upgrade);
    const int before = farm.money();
    CHECK(farm.upgrade_weapon());
    CHECK_EQ(farm.money(), before - upgrade * 3 / 4);
    CHECK_EQ(farm.begin_run().food[0], kCarry + 1);
    CHECK_EQ(farm.can_size(), kBigCan);
    const int coins = farm.money();
    const int compost = farm.count(Item::Compost);
    farm.sleep();
    CHECK_EQ(farm.money(), coins + kGrant);
    CHECK_EQ(farm.count(Item::Compost), compost + 1);
    const int ore = farm.count(Item::Ore);
    Setup left;
    left.loot = {8, 0};
    farm.end_run(left, true);
    CHECK_EQ(farm.count(Item::Ore), ore + 6);
    for (const CropSpec &crop : kCrops) CHECK(farm.sell_price(crop.fruit, 1) > farm.buy_price(crop.seed, 1));
}

TEST(the_town_has_everybody_and_the_way_back) {
    World w;
    CHECK(w.load_map(read_file(BF_MAP_DIR "/town.txt")).empty());
    const TileMap &map = w.map();
    CHECK(map.width() * kTileSize >= 480 && map.height() * kTileSize >= 270);
    for (const char tile : std::string("123456789SANy")) {
        int count = 0;
        bool reachable = false;
        for (int y = 0; y < map.height(); ++y) {
            for (int x = 0; x < map.width(); ++x) {
                count += map.at(x, y) == tile;
                reachable |= map.at(x, y) == tile && !map.solid(x, y + 1);
            }
        }
        if (count != 1 || !reachable) std::printf("town.txt: %c\n", tile);
        CHECK(count == 1 && reachable);
    }
    for (const char *name : {"/farm.txt", "/town.txt"}) {
        CHECK(w.load_map(read_file(std::string(BF_MAP_DIR) + name)).empty());
        w.come_from('E');
        CHECK(w.standing_on() != 'E' && w.near_tile('E', kTileSize));
        // Walks back onto the road.
        const int back = w.player().facing == Facing::Right ? -kAxisMax : kAxisMax;
        for (int i = 0; i < 30 && w.standing_on() != 'E'; ++i) w.step({back, 0});
        CHECK_EQ(w.standing_on(), 'E');
    }
}

TEST(people_stroll_along_the_paths_and_wait_for_ben) {
    World w;
    CHECK(w.load_map(read_file(BF_MAP_DIR "/town.txt"), 3).empty());
    CHECK_EQ(w.walkers().size(), 5u);
    const std::vector<Walker> start = w.walkers();
    std::set<char> moved;
    for (int i = 0; i < 60 * 60 * 3; ++i) {
        w.step({});
        for (std::size_t k = 0; k < start.size(); ++k) {
            const Walker &walker = w.walkers()[k];
            if (walker.pos() != start[k].pos()) moved.insert(walker.tile);
            const char tile = w.map().at(walker.x / px(kTileSize), walker.y / px(kTileSize));
            CHECK(tile == ',' || tile == '@' || (tile >= '5' && tile <= '9'));
        }
    }
    CHECK_EQ(moved.size(), start.size());
    for (const Walker &walker : start) {
        w.stand_below(walker.tile);
        CHECK(w.near_tile(walker.tile, 24));
        const Vec before = std::find_if(w.walkers().begin(), w.walkers().end(), [&](const Walker &o) {
                               return o.tile == walker.tile;
                           })->pos();
        for (int i = 0; i < 300; ++i) w.step({});
        CHECK(w.near_tile(walker.tile, 24));
        CHECK(std::any_of(w.walkers().begin(), w.walkers().end(), [&](const Walker &o) { return o.pos() == before; }));
    }
}

TEST(the_house_has_a_bed_and_a_door) {
    World w;
    CHECK(w.load_map(read_file(BF_MAP_DIR "/house.txt")).empty());
    w.stand_below('V');
    CHECK(w.near_tile('V', 24));
    w.come_from('E');
    CHECK(w.player().facing == Facing::Up);
    for (int i = 0; i < 30 && w.standing_on() != 'E'; ++i) w.step({0, kAxisMax});
    CHECK_EQ(w.standing_on(), 'E');
}

TEST(the_skill_point_is_told_once_and_dr_aas_takes_a_skill_back) {
    Farm farm = new_farm();
    CHECK(!starts(farm, "skill_point")); // not before he has the point: the game asks every morning
    farm.set_flag("skill_point", true);
    const auto has_goal = [](const Farm &f) {
        const auto goals = act1().goals(f);
        return std::any_of(goals.begin(), goals.end(), [](const std::string &g) { return g.find("skill point") != std::string::npos; });
    };
    CHECK(has_goal(farm));
    CHECK(talk(farm, "skill_point", {"Choose now"}) == std::vector<std::string>{"skills"});
    CHECK(!starts(farm, "skill_point")); // once
    CHECK(farm.learn(Skill::Blade));
    CHECK(!has_goal(farm));
    Setup run = farm.begin_run();
    run.xp = kLevels[1]; // two more points: a move on L1, at rank 2
    farm.end_run(run, false);
    CHECK(farm.learn(Active::Counter) && farm.put(Active::Counter, 1) && farm.choose(Active::Counter, Variant::B));

    farm.set_flag("met_aas", true);
    farm.set_flag("today_aas", true);
    farm.set_flag("aas_one", true);
    farm.set_flag("aas_two", true);
    farm.add_money(-farm.money() + 14);
    talk(farm, "aas", {"forget a trick"}); // too poor: he keeps it
    CHECK(farm.skill() == Skill::Blade);
    farm.add_money(1);
    talk(farm, "aas", {"forget a trick", "Pour the tea"});
    CHECK(farm.skill() == Skill::None);
    CHECK(farm.slots() == (std::array<Active, kSlots>{}) && !farm.knows(Active::Counter));
    CHECK(!farm.flag("rank_counter") && !farm.flag("alt_counter") && !farm.flag("l1_counter"));
    CHECK_EQ(farm.money(), 0);
    CHECK_EQ(farm.skill_points(), 3);
    CHECK(farm.learn(Skill::Wild));
}

namespace {

bool said(const std::vector<std::string> &lines, const std::string &words) {
    return std::any_of(lines.begin(), lines.end(), [&](const std::string &l) { return l.find(words) != std::string::npos; });
}

bool has(const std::string &goal, const std::string &words) { return goal.find(words) != std::string::npos; }

// Steps from one tile to another, walking round what is solid; -1 if there is no way.
int walk(const TileMap &map, int from_x, int from_y, int to_x, int to_y) {
    std::vector<int> steps(static_cast<std::size_t>(map.width() * map.height()), -1);
    std::vector<std::pair<int, int>> queue{{from_x, from_y}};
    steps[static_cast<std::size_t>(from_y * map.width() + from_x)] = 0;
    for (std::size_t i = 0; i < queue.size(); ++i) {
        const auto [x, y] = queue[i];
        const int here = steps[static_cast<std::size_t>(y * map.width() + x)];
        if (x == to_x && y == to_y) return here;
        for (const auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            const int nx = x + dx;
            const int ny = y + dy;
            if (map.solid(nx, ny) || steps[static_cast<std::size_t>(ny * map.width() + nx)] >= 0) continue;
            steps[static_cast<std::size_t>(ny * map.width() + nx)] = here + 1;
            queue.emplace_back(nx, ny);
        }
    }
    return -1;
}

// Home from her floor, with her beaten.
void beat_her(Farm &farm) {
    Setup left = farm.begin_run(kBossFloor);
    left.depth = kBossFloor; // begin_run gives the deepest open floor
    left.cleared = 1;
    farm.end_run(left, false);
}

// The well is open, and the errands that lead to it are done.
Farm after_act_one() {
    Farm farm = new_farm();
    for (const char *done : {"arrived", "footprints", "met_lunch", "asked_down", "winch_parts", "met_iwan", "met_grete",
                             "met_marta", "met_wick", "soup_done", "bet_won", "well_done", "first_descent",
                             "told_skill_point"}) {
        farm.set_flag(done, true);
    }
    farm.add_money(kWellPrice);
    CHECK(farm.repair_well(1));
    return farm;
}

} // namespace

TEST(the_morning_after_the_rootmother_grows_a_hedge_and_lunch_gets_a_gate) {
    Farm farm = after_act_one();
    CHECK(!starts(farm, "basket")); // not before she is beaten
    beat_her(farm);
    CHECK(farm.flag("beat_rootmother"));
    talk(farm, "basket");
    CHECK(farm.flag("living_wood") && farm.flag("supper_list"));
    CHECK(!starts(farm, "basket")); // told once
    CHECK(has(first_goal(farm), "Plant the living wood"));

    // Sleeping before planting grows nothing, and beating her again brings no second piece of wood.
    farm.sleep();
    CHECK(!farm.flag("fence_grown") && farm.flag("living_wood"));
    beat_her(farm);
    CHECK(!starts(farm, "basket"));
    talk(farm, "fence", {"Plant the living wood"});
    CHECK(farm.flag("wood_planted") && !farm.flag("living_wood"));
    CHECK(has(first_goal(farm), "Sleep"));
    CHECK(said(lines_of(farm, "fence"), "waiting for the dark")); // nothing to do there now
    beat_her(farm);
    CHECK(!starts(farm, "basket") && !farm.flag("living_wood"));

    // The night grows the hedge. Lunch is shut out in the morning, once.
    farm.sleep();
    CHECK(farm.flag("fence_grown"));
    CHECK(said(lines_of(farm, "morning"), "personally betrayed"));
    CHECK(!said(lines_of(farm, "morning"), "personally betrayed"));
    CHECK(has(first_goal(farm), "gate"));
    CHECK(talk(farm, "fence", {"Cut a little gate"}) == std::vector<std::string>{"gate"});
    CHECK(farm.flag("gate"));
    CHECK(!has(first_goal(farm), "gate"));
    CHECK(said(lines_of(farm, "fence"), "half the time"));
    farm.sleep();
    CHECK(farm.flag("gate")); // and on later mornings

    // A reload keeps the hedge and the gate.
    TileMap map;
    CHECK(map.load(read_file(BF_MAP_DIR "/farm.txt")).empty());
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    const std::string text = read_file(BF_MAP_DIR "/farm.txt");
    CHECK(shape_farm(loaded, text) == shape_farm(farm, text));
}

TEST(the_hedge_shuts_the_field_and_the_gate_is_the_short_way_to_the_pond) {
    const std::string text = read_file(BF_MAP_DIR "/farm.txt");
    Farm farm = new_farm();
    const auto map_of = [&](const Farm &f) {
        TileMap map;
        CHECK(map.load(shape_farm(f, text)).empty());
        return map;
    };
    TileMap before = map_of(farm);
    std::vector<std::pair<int, int>> stretch;
    for (int y = 0; y < before.height(); ++y) {
        for (int x = 0; x < before.width(); ++x) {
            if (before.at(x, y) == '-') stretch.emplace_back(x, y);
        }
    }
    CHECK_EQ(stretch.size(), 3u);
    const auto [gate_x, gate_y] = stretch[1];
    CHECK(before.soil(gate_x - 1, gate_y)); // the field inside, the pond's side outside
    CHECK(!before.soil(gate_x + 1, gate_y) && !before.solid(gate_x + 1, gate_y));
    for (const auto &[x, y] : stretch) CHECK(before.solid(x, y) && !before.hookable(x, y));
    const int pond_x = gate_x + 6; // beside the water
    CHECK(before.at(pond_x + 1, gate_y) == '~' && !before.solid(pond_x, gate_y));
    const int round = walk(before, gate_x - 1, gate_y, pond_x, gate_y);
    CHECK(round > 0);

    farm.set_flag("wood_planted", true);
    CHECK(map_of(farm).at(gate_x, gate_y) == '-'); // planted, not grown yet
    farm.sleep();
    const TileMap hedge = map_of(farm);
    for (const auto &[x, y] : stretch) CHECK(hedge.at(x, y) == ')' && hedge.solid(x, y) && hedge.hookable(x, y));
    CHECK_EQ(walk(hedge, gate_x - 1, gate_y, pond_x, gate_y), round);

    farm.set_flag("gate", true);
    const TileMap gate = map_of(farm);
    CHECK(gate.at(gate_x, gate_y) == '/' && !gate.solid(gate_x, gate_y));
    CHECK(gate.at(gate_x, gate_y - 1) == ')' && gate.at(gate_x, gate_y + 1) == ')');
    const int through = walk(gate, gate_x - 1, gate_y, pond_x, gate_y);
    std::printf("  from the field to the pond: %d tiles round the field, %d through the gate\n", round, through);
    CHECK(through == pond_x - gate_x + 1);
    CHECK(through * 2 < round);
    World w;
    CHECK(w.load_map(shape_farm(farm, text)).empty()); // the game's own check of the map
}

TEST(iwan_knows_the_supper_list_and_wick_wrote_its_last_year) {
    Farm farm = after_act_one();
    for (const char *done : {"supper_list", "today_iwan", "today_wick", "iwan_one", "iwan_two", "wick_one", "wick_two"}) {
        farm.set_flag(done, true);
    }
    CHECK(act1().news("iwan", farm) == News::Errand);
    CHECK(has(first_goal(farm), "Show Iwan"));
    for (const bool stew : {false, true}) {
        Farm f = farm;
        f.set_flag("stew_done", stew);
        f.set_flag("stew_asked", stew);
        const auto lines = lines_of(f, "iwan");
        CHECK(said(lines, "over the stew") == stew); // he told Ben about the list then
        CHECK(said(lines, "my father's hand") == !stew);
        CHECK(said(lines, "Ask Wick"));
        CHECK(f.flag("list_iwan"));
        CHECK(has(first_goal(f), "Show Wick"));
        CHECK(act1().news("wick", f) == News::Errand);
        CHECK(!said(lines_of(f, "iwan"), "Suppers for the door")); // once
    }
    beat_her(farm); // not needed for the list, but it must not change it
    talk(farm, "iwan");
    const int points = farm.friendship(Person::Wick);
    CHECK(said(lines_of(farm, "wick"), "Lunch can carry what I give him"));
    CHECK(farm.flag("list_wick") && farm.friendship(Person::Wick) > points);
    CHECK(!has(first_goal(farm), "Wick"));
    CHECK(act1().news("wick", farm) == News::None);

    // Shown to Wick first, Iwan does not send Ben to him again.
    Farm other = after_act_one();
    for (const char *done : {"supper_list", "today_iwan", "today_wick", "iwan_one", "iwan_two", "wick_one", "wick_two"}) {
        other.set_flag(done, true);
    }
    lines_of(other, "wick");
    CHECK(other.flag("list_wick"));
    const auto lines = lines_of(other, "iwan");
    CHECK(!said(lines, "Ask Wick") && said(lines, "Of course it was"));
}

namespace {

// Comes home from the last room of each floor until `floor` (from 0) is open.
void open_floor(Farm &farm, int floor) {
    while (farm.depth() < floor) {
        Setup left = farm.begin_run(farm.depth());
        left.room = left.cleared = floor_spec(left.depth).rooms;
        farm.end_run(left, false);
    }
}

bool among_goals(const Farm &farm, const std::string &words) {
    const auto goals = act1().goals(farm);
    return std::any_of(goals.begin(), goals.end(), [&](const std::string &g) { return has(g, words); });
}

} // namespace

TEST(iwan_shows_ben_the_pepper_oil_once_her_floor_is_open_and_the_stove_fills_the_flask) {
    Farm farm = after_act_one();
    for (const char *done : {"today_iwan", "iwan_one", "iwan_two", "stew_asked", "hammer"}) farm.set_flag(done, true);
    open_floor(farm, kBossFloor - 1);
    CHECK(!said(lines_of(farm, "iwan"), "pepper oil"));
    CHECK(!among_goals(farm, "Iwan has something"));
    open_floor(farm, kBossFloor); // the floor with the roots that grow back
    CHECK(act1().news("iwan", farm) == News::Errand);
    CHECK(among_goals(farm, "Iwan has something for the roots"));
    CHECK(said(lines_of(farm, "iwan"), "pepper oil"));
    CHECK(farm.flag("oil_known"));
    CHECK(!said(lines_of(farm, "iwan"), "pepper oil")); // once
    CHECK(among_goals(farm, "Cook pepper oil"));

    // The stove: without a pepper nothing; one pepper fills the flask; a full flask takes none.
    CHECK(said(lines_of(farm, "house_stove"), "needs a pepper"));
    CHECK_EQ(farm.count(Item::Oil), 0);
    farm.add(Item::Pepper, 2);
    CHECK(act1().need("pepper", farm).number >= 1); // the cart keeps one back
    lines_of(farm, "house_stove"); // "Not now"
    CHECK_EQ(farm.count(Item::Pepper), 2);
    talk(farm, "house_stove", {"Cook pepper oil"});
    CHECK_EQ(farm.count(Item::Oil), kOilCharges);
    CHECK_EQ(farm.count(Item::Pepper), 1);
    CHECK(!among_goals(farm, "Cook pepper oil"));
    CHECK(said(lines_of(farm, "house_stove"), "is full"));
    CHECK_EQ(farm.count(Item::Pepper), 1);
    CHECK(!farm.can_give(Person::Iwan, Item::Oil)); // no present

    // Down with the flask, two charges used, home: one pepper fills it up again.
    Setup run = farm.begin_run(0);
    CHECK_EQ(run.food[static_cast<std::size_t>(Food::Oil)], kOilCharges);
    CHECK_EQ(farm.count(Item::Oil), 0);
    run.food[static_cast<std::size_t>(Food::Oil)] = 1;
    farm.end_run(run, true); // the flask is equipment: a defeat keeps it
    CHECK_EQ(farm.count(Item::Oil), 1);
    talk(farm, "house_stove", {"Cook pepper oil"});
    CHECK_EQ(farm.count(Item::Oil), kOilCharges);
    CHECK_EQ(farm.count(Item::Pepper), 0);

    // It survives the save.
    TileMap map;
    CHECK(map.load(read_file(BF_MAP_DIR "/farm.txt")).empty());
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK_EQ(loaded.count(Item::Oil), kOilCharges);
}

TEST(on_the_third_day_of_stroking_the_cat_follows_ben_home) {
    Farm farm = new_farm();
    for (int day = 1; day <= 3; ++day) {
        CHECK(!farm.flag("cat_home"));
        const auto events = talk(farm, "cat");
        CHECK(events == (day == 3 ? std::vector<std::string>{"cat_follows"} : std::vector<std::string>{}));
        talk(farm, "cat"); // a second stroke on the same day counts for nothing
        farm.sleep();
    }
    CHECK(farm.flag("cat_home"));
    CHECK(starts(farm, "cat"));
}

TEST(tobias_hears_the_mill_and_builds_its_wheel_into_a_pump) {
    Farm farm = after_act_one();
    for (const char *done : {"met_tobias", "bolts_asked", "bolts_done"}) farm.set_flag(done, true);
    CHECK(!among_goals(farm, "under the pond") && !farm.mill_open());
    farm.set_flag("gate", true);
    CHECK(among_goals(farm, "Ask Tobias"));
    CHECK(act1().news("tobias", farm) == News::Errand);
    CHECK(said(lines_of(farm, "tobias"), "mill wheel"));
    CHECK(farm.mill_open() && among_goals(farm, "Drowned Mill"));
    CHECK(!said(lines_of(farm, "tobias"), "mill wheel")); // told once
    CHECK(!starts(farm, "wheel")); // the Miller still has it

    // Down to him and home again: the wheel is told once, also when he falls a second time.
    farm.set_flag("beat_miller", true);
    CHECK(said(lines_of(farm, "wheel"), "brass wheel"));
    CHECK(!starts(farm, "wheel"));
    CHECK(among_goals(farm, "Show Tobias the brass wheel") && !among_goals(farm, "Go down the well to the Drowned Mill"));
    CHECK(act1().news("tobias", farm) == News::Errand);
    CHECK(said(lines_of(farm, "tobias"), "three letters"));
    CHECK(!farm.flag("brass_wheel") && among_goals(farm, "Sleep on it"));
    CHECK(!starts(farm, "wheel"));

    farm.sleep();
    CHECK(farm.flag("irrigation"));
    CHECK(said(lines_of(farm, "morning"), "T. Renn"));
    CHECK(!said(lines_of(farm, "morning"), "T. Renn"));
    CHECK(!among_goals(farm, "pump") && !among_goals(farm, "Tobias"));
}
