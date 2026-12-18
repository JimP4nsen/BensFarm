#include "story.h"

#include <algorithm>
#include <sstream>

namespace bf {

namespace {

constexpr int kMaxJumps = 1000; // a story that only goes round in circles ends

std::string trim(const std::string &text) {
    const auto begin = text.find_first_not_of(" \t\r");
    if (begin == std::string::npos) return {};
    return text.substr(begin, text.find_last_not_of(" \t\r") - begin + 1);
}

// Reads "[a, !b, c>=3]" from the front of the text and cuts it off. Returns what is wrong, or nothing.
std::string read_conditions(std::string &text, Conditions &conditions) {
    if (text.empty() || text[0] != '[') return {};
    const auto close = text.find(']');
    if (close == std::string::npos) return "missing ]";
    std::istringstream parts(text.substr(1, close - 1));
    for (std::string part; std::getline(parts, part, ',');) {
        part = trim(part);
        Condition c;
        const auto compare = part.find_first_of("<>");
        if (compare != std::string::npos) {
            const bool below = part[compare] == '<';
            if (!below && part.substr(compare, 2) != ">=") return "expected >= or < in '" + part + "'";
            c.kind = below ? Condition::Kind::Below : Condition::Kind::AtLeast;
            c.name = trim(part.substr(0, compare));
            std::istringstream number(part.substr(compare + (below ? 1 : 2)));
            if (!(number >> c.number) || !number.eof()) return "expected a number in '" + part + "'";
            if (!Farm{}.value(c.name)) return "unknown value '" + c.name + "'";
        } else {
            if (!part.empty() && part[0] == '!') {
                c.kind = Condition::Kind::NoFlag;
                part.erase(0, 1);
            }
            c.name = part;
            if (!valid_flag(c.name)) return "bad condition '" + part + "'";
        }
        conditions.push_back(c);
    }
    text = trim(text.substr(close + 1));
    return {};
}

// The {values} in a goal's text; returns what is wrong, or nothing. With a farm, fills them in.
std::string fill_values(std::string &text, const Farm *farm) {
    for (std::size_t open = text.find('{'); open != std::string::npos; open = text.find('{', open)) {
        const auto close = text.find('}', open);
        if (close == std::string::npos) return "missing }";
        const std::string name = text.substr(open + 1, close - open - 1);
        const auto value = (farm ? *farm : Farm{}).value(name);
        if (!value) return "unknown value '" + name + "'";
        const std::string number = farm ? std::to_string(*value) : text.substr(open, close - open + 1);
        text.replace(open, close - open + 1, number);
        open += number.size();
    }
    return {};
}

// Reads a statement without its conditions. Returns what is wrong, or nothing.
std::string read_statement(const std::string &text, Statement &st) {
    if (text.empty()) return "conditions without a statement";
    if (text[0] == '>') {
        const auto arrow = text.rfind("->");
        if (arrow == std::string::npos) return "expected: > text -> node";
        st.op = Op::Choice;
        st.a = trim(text.substr(1, arrow - 1));
        st.b = trim(text.substr(arrow + 2));
        const std::string problem = read_conditions(st.a, st.conditions);
        return problem.empty() && st.a.empty() ? "a choice without text" : problem;
    }
    static const std::map<std::string, Op> kOps{
        {"set", Op::Set},       {"clear", Op::Clear}, {"give", Op::Give}, {"take", Op::Take},
        {"friend", Op::Friend}, {"goto", Op::Goto},   {"end", Op::End},   {"event", Op::Event},
        {"sound", Op::Sound},
    };
    std::istringstream words(text);
    std::string first;
    words >> first;
    const auto op = kOps.find(first);
    if (op == kOps.end()) {
        const auto colon = text.find(':');
        if (colon == std::string::npos) return "unknown statement '" + text + "'";
        st.op = Op::Say;
        st.a = trim(text.substr(0, colon));
        st.b = trim(text.substr(colon + 1));
        return st.b.empty() ? "nothing is said" : "";
    }
    st.op = op->second;
    if (st.op != Op::End && !(words >> st.a)) return "'" + first + "' needs a name";
    if (st.op == Op::Give || st.op == Op::Take || st.op == Op::Friend) {
        if (!(words >> st.number) || st.number <= 0) return "'" + first + "' needs a number";
    }
    if (std::string more; words >> more) return "too many words";
    if (st.op == Op::Friend && !find_person(st.a)) return "unknown person '" + st.a + "'";
    if ((st.op == Op::Give || st.op == Op::Take) && st.a != "money" && !find_item(st.a)) {
        return "unknown thing '" + st.a + "'";
    }
    if ((st.op == Op::Set || st.op == Op::Clear) && !valid_flag(st.a)) return "bad flag '" + st.a + "'";
    return {};
}

} // namespace

bool Condition::holds(const Farm &farm) const {
    switch (kind) {
    case Kind::Flag: return farm.flag(name);
    case Kind::NoFlag: return !farm.flag(name);
    case Kind::AtLeast: return farm.value(name).value_or(0) >= number;
    case Kind::Below: return farm.value(name).value_or(0) < number;
    }
    return false;
}

bool all_hold(const Conditions &conditions, const Farm &farm) {
    return std::all_of(conditions.begin(), conditions.end(), [&farm](const Condition &c) { return c.holds(farm); });
}

Story Story::parse(std::string_view text, std::vector<std::string> &errors) {
    Story story;
    std::istringstream lines{std::string(text)};
    std::vector<Statement> *current = nullptr;
    int number = 0;
    const auto check = [&errors, &number](const std::string &problem) {
        if (!problem.empty()) errors.push_back("line " + std::to_string(number) + ": " + problem);
        return problem.empty();
    };
    for (std::string raw; std::getline(lines, raw);) {
        ++number;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        if (raw[0] == ' ' || raw[0] == '\t') {
            if (!current) {
                check("statement outside a node");
                continue;
            }
            Statement st;
            st.line = number;
            std::string rest = line;
            if (check(read_conditions(rest, st.conditions)) && check(read_statement(rest, st))) current->push_back(st);
            continue;
        }
        current = nullptr;
        const auto space = line.find(' ');
        const std::string first = line.substr(0, space);
        std::string rest = space == std::string::npos ? "" : trim(line.substr(space));
        if (first == "node") {
            if (!valid_flag(rest) || rest == "end") {
                check("bad node name '" + rest + "'");
            } else if (story.nodes_.contains(rest)) {
                check("node '" + rest + "' defined twice");
            } else {
                current = &story.nodes_[rest];
            }
        } else if (first == "goal") {
            Goal goal;
            if (!check(read_conditions(rest, goal.conditions))) continue;
            goal.text = rest;
            if (check(rest.empty() ? "a goal without text" : "") && check(fill_values(rest, nullptr))) {
                story.goals_.push_back(goal);
            }
        } else if (first == "news" || first == "chat") {
            Goal news;
            news.chat = first == "chat";
            const auto bracket = rest.find('[');
            news.text = trim(rest.substr(0, bracket));
            rest = bracket == std::string::npos ? "" : rest.substr(bracket);
            if (check(find_person(news.text) ? "" : "unknown person '" + news.text + "'") &&
                check(read_conditions(rest, news.conditions))) {
                story.news_.push_back(news);
            }
        } else if (first == "need") {
            Goal need;
            std::istringstream words(rest);
            words >> need.thing >> need.number;
            if (!words || need.number <= 0) {
                check("expected: need <thing> <number> [conditions] why");
                continue;
            }
            std::getline(words, rest);
            rest = trim(rest);
            if (check(need.thing == "money" || find_item(need.thing) ? "" : "unknown thing '" + need.thing + "'") &&
                check(read_conditions(rest, need.conditions)) && check(rest.empty() ? "a need without why" : "")) {
                need.text = rest;
                story.needs_.push_back(need);
            }
        } else {
            check("expected node, goal, news, chat or need");
        }
    }
    for (const auto &[id, body] : story.nodes_) {
        for (const Statement &st : body) {
            if (st.op != Op::Goto && st.op != Op::Choice) continue;
            number = st.line;
            const std::string &target = st.op == Op::Goto ? st.a : st.b;
            const bool ends = st.op == Op::Choice && target == "end";
            if (!ends && !story.nodes_.contains(target)) check("unknown node '" + target + "'");
        }
    }
    return story;
}

const std::vector<Statement> *Story::node(const std::string &id) const {
    const auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

std::vector<std::string> Story::goals(const Farm &farm) const {
    std::vector<std::string> out;
    for (const Goal &goal : goals_) {
        if (!all_hold(goal.conditions, farm)) continue;
        std::string text = goal.text;
        fill_values(text, &farm);
        out.push_back(text);
    }
    return out;
}

News Story::news(const std::string &person, const Farm &farm) const {
    News out = News::None;
    for (const Goal &news : news_) {
        if (news.text != person || !all_hold(news.conditions, farm)) continue;
        if (!news.chat) return News::Errand;
        out = News::Chat;
    }
    return out;
}

Need Story::need(const std::string &thing, const Farm &farm) const {
    Need out;
    for (const Goal &need : needs_) {
        if (need.thing == thing && need.number > out.number && all_hold(need.conditions, farm)) {
            out = {need.number, need.text};
        }
    }
    return out;
}

std::vector<std::string> Story::sounds() const {
    std::vector<std::string> out;
    for (const auto &[id, body] : nodes_) {
        for (const Statement &st : body) {
            if (st.op == Op::Sound) out.push_back(st.a);
        }
    }
    return out;
}

// --- The conversation -------------------------------------------------------------

bool Talk::start(const Story &story, Farm &farm, const std::string &node) {
    *this = Talk{};
    node_ = node;
    active_ = true;
    run(story, farm);
    return active_;
}

void Talk::next(const Story &story, Farm &farm) {
    if (active_ && choices_.empty()) run(story, farm);
}

void Talk::choose(const Story &story, Farm &farm, int index) {
    if (!active_ || index < 0 || index >= static_cast<int>(targets_.size())) return;
    node_ = targets_[static_cast<std::size_t>(index)];
    at_ = 0;
    active_ = node_ != "end";
    run(story, farm);
}

// Takes the choices from here on; true if there is one.
bool Talk::collect_choices(const std::vector<Statement> &body, const Farm &farm) {
    for (; at_ < body.size() && body[at_].op == Op::Choice; ++at_) {
        if (!all_hold(body[at_].conditions, farm)) continue;
        choices_.push_back(body[at_].a);
        targets_.push_back(body[at_].b);
    }
    return !choices_.empty();
}

// Goes on until somebody says something, there is something to choose, or it is over.
void Talk::run(const Story &story, Farm &farm) {
    choices_.clear();
    targets_.clear();
    for (int jumps = 0; active_ && jumps < kMaxJumps;) {
        const std::vector<Statement> *body = story.node(node_);
        if (!body || at_ >= body->size()) break;
        if ((*body)[at_].op == Op::Choice) {
            if (collect_choices(*body, farm)) return;
            continue;
        }
        const Statement &st = (*body)[at_++];
        if (!all_hold(st.conditions, farm)) continue;
        switch (st.op) {
        case Op::Say:
            speaker_ = st.a;
            text_ = st.b;
            collect_choices(*body, farm);
            return;
        case Op::Set: farm.set_flag(st.a, true); break;
        case Op::Clear:
            if (st.a == "skills") {
                farm.forget_skills();
            } else {
                farm.set_flag(st.a, false);
            }
            break;
        case Op::Give:
        case Op::Take: {
            const int number = st.op == Op::Give ? st.number : -st.number;
            if (st.a == "money") {
                farm.add_money(std::max(number, -farm.money()));
            } else {
                const Item item = *find_item(st.a);
                farm.add(item, std::max(number, -farm.count(item)));
            }
            break;
        }
        case Op::Friend: farm.befriend(*find_person(st.a), st.number); break;
        case Op::Event: events_.push_back(st.a); break;
        case Op::Sound: sounds_.push_back(st.a); break;
        case Op::Goto:
            node_ = st.a;
            at_ = 0;
            ++jumps;
            break;
        case Op::End: active_ = false; break;
        case Op::Choice: break; // handled above
        }
    }
    active_ = false;
}

} // namespace bf
