#pragma once

#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "farm.h"

namespace bf {

// What people say and what there is to do, read from a .story text file. Came from PirateIsland.
//
//   # a comment
//   goal [met_iwan, !soup_done] Iwan needs 3 carrots for his soup
//   news iwan [met_iwan, !soup_done, carrot>=3]
//   node iwan
//     [!met_iwan] goto iwan_first
//     Iwan: Evening. Or morning. The clock and I are not speaking.
//     > [carrot>=3] Here are your carrots. -> iwan_soup
//     > Goodbye. -> end
//   node iwan_soup
//     take carrot 3
//     give money 30
//     friend iwan 4
//     set soup_done
//
// Statements of a node (indented): "Speaker: text" (": text" tells what happens), set/clear <flag> ("clear
// skills" forgets every skill, with its rank and its button: Farm::forget_skills),
// give/take <thing> <number>, friend <person> <points>, goto <node>, end, event <name> (for the game,
// e.g. to open the shop, after the conversation), sound <name> (played with the next line) and choices
// "> text -> node" ("-> end" ends). Choices that follow each other form one menu, shown together with
// the line before them.
//
// A condition is checked when its line is reached. After "take carrot 1" a later [carrot<1] can hold
// as well, so branch with goto when only one of two lines may be said.
//
// Any statement can start with conditions in brackets, all of which must hold: flag, !flag, or a
// value compared with a number (value>=3, value<3). Values: see Farm::value. Flags that start with
// "today_" are forgotten over night.
//
// "goal" lines are shown as what to do next; the first one that holds is the most important one. In
// their text {value} is replaced by the number, e.g. "Bring Iwan 3 carrots ({carrot}/3)". In a goal and in what
// is said, <action> becomes the button's name (godot/scripts/controls.gd), e.g. "the bag (<inventory>)".
// "news" puts a mark over a person's head: they have something for the errands. "chat" puts a fainter
// one: they have something to tell, but nothing hangs on it.
// "need <thing> <number> [conditions] text" says what an errand will take, so that the shop can warn
// before Ben sells it ("money" for coins), e.g. "need carrot 3 [met_iwan, !soup_done] for Iwan's soup".
struct Condition {
    std::string name;
    enum class Kind { Flag, NoFlag, AtLeast, Below } kind = Kind::Flag;
    int number = 0;

    bool holds(const Farm &farm) const;
};

using Conditions = std::vector<Condition>;
bool all_hold(const Conditions &conditions, const Farm &farm);

enum class Op { Say, Set, Clear, Give, Take, Friend, Goto, End, Event, Sound, Choice };

struct Statement {
    Op op = Op::Say;
    Conditions conditions;
    std::string a; // Say: speaker; Choice: text; others: the name
    std::string b; // Say: text; Choice: target node
    int number = 0;
    int line = 0;
};

struct Goal {
    std::string text; // news: the person; need: why
    Conditions conditions;
    bool chat = false;      // news: only a chat
    std::string thing;      // need: an item's key or "money"
    int number = 0;         // need
};

// What an errand will take of a thing: the most of all open errands.
struct Need {
    int number = 0;
    std::string why;
};

// News over a person's head.
enum class News { None, Chat, Errand };

class Story {
public:
    // Reads and checks the text; every problem goes into `errors` as "line N: ...". Broken lines are left out.
    static Story parse(std::string_view text, std::vector<std::string> &errors);

    const std::vector<Statement> *node(const std::string &id) const;
    const std::map<std::string, std::vector<Statement>> &nodes() const { return nodes_; }
    std::vector<std::string> goals(const Farm &farm) const; // with the {values} filled in
    News news(const std::string &person, const Farm &farm) const;
    bool has_news(const std::string &person, const Farm &farm) const { return news(person, farm) != News::None; }
    Need need(const std::string &thing, const Farm &farm) const; // an item's key or "money"
    // The names of `sound` statements, to check that the game has them.
    std::vector<std::string> sounds() const;

private:
    std::map<std::string, std::vector<Statement>> nodes_;
    std::vector<Goal> goals_;
    std::vector<Goal> news_;
    std::vector<Goal> needs_;
};

// A conversation. It changes the farm (flags, things, friendship) as it goes on.
class Talk {
public:
    // False if the node has nothing to say now. What it does otherwise (set, give, ...) has happened.
    bool start(const Story &story, Farm &farm, const std::string &node);
    bool active() const { return active_; }

    const std::string &speaker() const { return speaker_; } // empty: what happens
    const std::string &text() const { return text_; }
    const std::vector<std::string> &choices() const { return choices_; }

    void next(const Story &story, Farm &farm); // only without choices
    void choose(const Story &story, Farm &farm, int index);

    // The events since the last call.
    std::vector<std::string> take_events() { return std::exchange(events_, {}); }
    // The sounds since the last call: to be played with the line that is shown now.
    std::vector<std::string> take_sounds() { return std::exchange(sounds_, {}); }

private:
    void run(const Story &story, Farm &farm);
    bool collect_choices(const std::vector<Statement> &body, const Farm &farm);

    bool active_ = false;
    std::string node_;
    std::size_t at_ = 0; // the next statement
    std::string speaker_;
    std::string text_;
    std::vector<std::string> choices_;
    std::vector<std::string> targets_;
    std::vector<std::string> events_;
    std::vector<std::string> sounds_;
};

} // namespace bf
