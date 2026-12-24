#pragma once

// A simple fighter for tests and for judging the balance: walks up to the closest enemy, swings
// when it is in reach, and rolls aside when an attack is about to land. reaction: steps it takes
// to notice a windup; 1000 never rolls. With `rope` it throws the rope at whoever stands a little
// further away, whenever the rope is ready: that is when a skill does something.

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <vector>

#include "world.h"

namespace bf_test {

// For what the balance tests print, by Weapon.
inline const char *weapon_name(int weapon) {
    constexpr const char *kNames[]{"scythe", "hammer", "sword", "spear"};
    static_assert(std::size(kNames) == bf::kWeaponCount);
    return kNames[weapon];
}

inline bf::Input bot_input(const bf::World &world, int step, int reaction, bool rope = false) {
    using namespace bf;
    const Player &p = world.player();
    Input in;
    const Enemy *closest = nullptr;
    int closest_distance = 1 << 30;
    Vec danger;
    for (const Enemy &e : world.enemies()) {
        if (e.state == EnemyState::Emerge || world.shelled(e)) continue; // a closed snail: see mill_floor_input
        const Vec to = e.pos() - p.pos();
        const int distance = length(to);
        // A cask that rolls is nothing to walk up to.
        if (distance < closest_distance && !(e.kind == EnemyKind::Cask && e.state == EnemyState::Act)) {
            closest = &e;
            closest_distance = distance;
        }
        const bool soon = e.state == EnemyState::Windup && e.timer >= reaction && e.timer >= spec(e.kind).windup - 4;
        const bool now = e.state == EnemyState::Act && e.timer >= reaction - spec(e.kind).windup;
        if (e.kind != EnemyKind::Onion && e.kind != EnemyKind::Snail && (soon || now) && distance < px(60)) danger = e.dir;
    }
    // With a move on R2 it uses that, as long as R2 is ready: Counter, Bash and Spores when an attack is coming,
    // towards the attacker; Bleed, Thorns and Seedling as soon as an enemy is close.
    const Active r2 = world.setup().slots[0];
    const bool ready_r2 = r2 != Active::None && p.pauses[0] == 0 && (p.state == PlayerState::Walk || p.state == PlayerState::Charge);
    const bool answers = r2 == Active::Counter || r2 == Active::Bash || r2 == Active::Spores;
    if (!danger.zero() && ready_r2 && answers) {
        in.aim_x = -danger.x;
        in.aim_y = -danger.y;
        if (step % 2 == 0) in.buttons = kActive;
        return in;
    }
    if (ready_r2 && !answers && closest && closest_distance < px(40)) {
        const Vec to = with_length(closest->pos() - p.pos(), kAxisMax);
        in.aim_x = to.x;
        in.aim_y = to.y;
        if (step % 2 == 0) in.buttons = kActive;
        return in;
    }
    if (!danger.zero()) { // across the line of attack
        in.x = -danger.y;
        in.y = danger.x;
        if (step % 2 == 0) in.buttons = kDodge;
        return in;
    }
    if (!closest) return in;
    const Vec to = with_length(closest->pos() - p.pos(), kAxisMax);
    // The special attack: in the whirlwind it walks at the closest one. With the bar full it waits for a crowd, two
    // or more close by, holds the heavy attack at the closest until the special is ready, and lets go.
    if (p.state == PlayerState::Special) {
        in.x = to.x;
        in.y = to.y;
        return in;
    }
    const bool holds = p.state == PlayerState::Walk || p.state == PlayerState::Swing || p.state == PlayerState::Charge;
    const auto crowd = std::count_if(world.enemies().begin(), world.enemies().end(), [&](const Enemy &e) {
        return e.state != EnemyState::Emerge && length(e.pos() - p.pos()) < px(70);
    });
    if (world.special_ready() && holds && closest_distance < px(60) && (crowd >= 2 || p.state == PlayerState::Charge)) {
        in.aim_x = to.x;
        in.aim_y = to.y;
        // A fresh press to start; then held through the swing and the charge.
        in.buttons = world.special_held() || (p.state == PlayerState::Walk && step % 2 == 1) ? 0 : kAttack;
        return in;
    }
    const bool ready = p.state == PlayerState::Walk && p.hitch_pause == 0;
    if (rope && ready && closest_distance > px(50) && closest_distance < px(kHitchRange - 20)) {
        in.aim_x = to.x;
        in.aim_y = to.y;
        if (step % 2 == 0) in.buttons = kHitch;
        return in;
    }
    // Close enough to strike: 30 px, or with a longer weapon a little inside its reach, where the spear's tip is.
    if (closest_distance > px(std::max(30, spec(world.setup().held).swings[0].reach - 8))) {
        in.x = to.x;
        in.y = to.y;
    } else {
        in.aim_x = to.x;
        in.aim_y = to.y;
        if (step % 2 == 0) in.buttons = kAttack; // a fresh press every other step
    }
    return in;
}

// --- Against roots: the Rootmother's, or a snag's -------------------------------------------
// Baits each lash through a brazier, cuts a root while it burns, makes braided roots cross over the coals,
// breaks the burning knot and, against the Rootmother, harvests her with the rope.

namespace detail {

inline std::vector<const bf::Enemy *> roots(const bf::World &w) {
    std::vector<const bf::Enemy *> out;
    for (const bf::Enemy &e : w.enemies()) {
        if (e.kind == bf::EnemyKind::Root) out.push_back(&e);
    }
    return out;
}

inline const bf::Enemy *root_in(const bf::World &w, bf::EnemyState state) {
    for (const bf::Enemy *r : roots(w)) {
        if (r->state == state) return r;
    }
    return nullptr;
}

inline std::vector<bf::Vec> braziers(const bf::World &w) {
    std::vector<bf::Vec> out;
    for (int y = 0; y < w.map().height(); ++y) {
        for (int x = 0; x < w.map().width(); ++x) {
            if (w.map().at(x, y) == '*') out.push_back({bf::px(x * bf::kTileSize + 8), bf::px(y * bf::kTileSize + 8)});
        }
    }
    return out;
}

inline bf::Input towards(bf::Vec from, bf::Vec to, int buttons = 0) {
    const bf::Vec d = bf::with_length(to - from, bf::kAxisMax);
    return {d.x, d.y, d.x, d.y, buttons};
}

} // namespace detail

// Whether there is something that roots grow from.
inline const bf::Enemy *root_owner(const bf::World &w) {
    for (const bf::Enemy &e : w.enemies()) {
        if (e.kind == bf::EnemyKind::Root) {
            if (const bf::Enemy *owner = w.owner_of(e)) return owner;
        }
    }
    return w.rootmother();
}

inline bf::Input root_input(const bf::World &w, int step) {
    using namespace bf;
    using namespace detail;
    const Player &p = w.player();
    const Enemy *owner = root_owner(w);
    if (!owner || p.state == PlayerState::Dead) return {};
    const bool mother = owner->kind == EnemyKind::Rootmother;
    const auto press = [step](int button) { return step % 2 == 0 ? button : 0; };
    const auto across = [&](const Enemy &r, int sign) {
        return Input{-r.dir.y * sign * kAxisMax / kUnit, r.dir.x * sign * kAxisMax / kUnit, 0, 0, 0};
    };
    const auto side_of = [&](const Enemy &r) {
        const Vec to = p.pos() - r.pos();
        return std::int64_t{r.dir.x} * to.y - std::int64_t{r.dir.y} * to.x >= 0 ? 1 : -1;
    };
    // Out of every line that is about to come down, and to the far side of every sweep.
    for (const Enemy *r : roots(w)) {
        const Vec on = closest_on_line(r->pos(), w.tip(*r), p.pos());
        const int off = length(p.pos() - on);
        if (r->state == EnemyState::Windup && r->timer > w.state_steps(*r) - kLashAim && off < px(24)) {
            Input in = across(*r, side_of(*r));
            in.buttons = r->timer > w.state_steps(*r) - 6 ? press(kDodge) : 0;
            return in;
        }
        if (r->state == EnemyState::Act && off < px(24)) {
            Input in = across(*r, side_of(*r));
            in.buttons = press(kDodge);
            return in;
        }
        if (r->state == EnemyState::Sweep && off < px(40) && length(p.pos() - r->pos()) < r->length + px(20)) {
            Input in = across(*r, -r->turn);
            if (r->timer >= w.state_steps(*r) - 4) in.buttons = press(kDodge);
            return in;
        }
    }
    if (mother && owner->health == 1) {
        const Vec at = w.body_point(*owner, p.pos());
        if (owner->state == EnemyState::Chase) {
            if (length(at - p.pos()) > px(95)) return towards(p.pos(), at);
            Input in = towards(p.pos(), at, press(kHitch));
            in.x = in.y = 0;
            return in;
        }
        if (owner->state == EnemyState::Uprooted) {
            if (length(at - p.pos()) > px(22)) return towards(p.pos(), at);
            Input in = towards(p.pos(), at, press(kAttack));
            in.x = in.y = 0;
            return in;
        }
        return {};
    }
    if (w.paired(*owner)) {
        if (const Enemy *pinned = root_in(w, EnemyState::Pinned)) {
            const Enemy *second = nullptr;
            for (const Enemy *r : roots(w)) second = r != pinned && r->owner == pinned->owner ? r : second;
            if (second && second->state != EnemyState::Pinned) {
                if (second->state == EnemyState::Act ||
                    (second->state == EnemyState::Windup && second->timer > w.state_steps(*second) - kLashAim)) return {};
                Vec best;
                int distance = px(500);
                const int keep_off = mother ? 75 : 40; // from her basket, or from each stump
                for (int y = 6; y < w.map().height() * kTileSize; y += 6) {
                    for (int x = 6; x < w.map().width() * kTileSize; x += 6) {
                        if (w.map().solid(x / kTileSize, y / kTileSize)) continue;
                        const Vec at{px(x), px(y)};
                        if (length(at - (mother ? owner->pos() : second->pos())) < px(keep_off)) continue;
                        if (!mother && length(at - pinned->pos()) < px(keep_off)) continue;
                        // Where the second one sees him, or it never rises.
                        if (!mother && length(at - second->pos()) > px(kLashReach + kLashWatch - 8)) continue;
                        const int trip = length(at - p.pos());
                        if (trip >= distance) continue;
                        Enemy aim = *second;
                        const Vec to = at - aim.pos();
                        aim.dir = with_length(to, kUnit);
                        aim.length = std::min(px(kLashReach), length(to) + px(kLashPast));
                        const Vec knot = w.root_crossing(aim);
                        if (knot.zero() || length(knot - at) < px(16)) continue;
                        if (!pinned->fire && w.lash_brazier(aim).zero()) continue;
                        best = at;
                        distance = trip;
                    }
                }
                if (!best.zero()) {
                    if (distance <= px(2)) return {};
                    return towards(p.pos(), best);
                }
            }
        }
        if (root_in(w, EnemyState::Tangled) &&
            std::none_of(w.enemies().begin(), w.enemies().end(), [&](const Enemy &r) {
                return r.kind == EnemyKind::Root && r.state == EnemyState::Tangled && w.vulnerable(r);
            })) return {};
    }
    // Too close to the basket, and she shoves.
    if (mother && length(p.pos() - owner->pos()) < px(spec(EnemyKind::Rootmother).attack_range + 10)) {
        return towards(owner->pos(), p.pos());
    }
    // A burning root to cut; a snag's also when it is cold, before it can sweep: it only grows back.
    for (const Enemy *r : roots(w)) {
        if ((r->fire == 0 && mother) || !w.vulnerable(*r)) continue;
        if (r->state == EnemyState::Sweep && r->timer > w.state_steps(*r) - 8) continue;
        const Vec at = w.body_point(*r, p.pos());
        if (length(at - p.pos()) > px(22)) return towards(p.pos(), at);
        Input in = towards(p.pos(), at, press(kAttack));
        in.x = in.y = 0;
        return in;
    }
    // Waits behind a brazier, as seen from the root that will rise.
    Vec best;
    int closest = 1 << 30;
    // Against a snag: the root that rises now, while it still follows him.
    const Enemy *rising = nullptr;
    for (const Enemy *r : roots(w)) {
        if (!mother && r->state == EnemyState::Windup && r->timer < w.state_steps(*r) - kLashAim - 4) rising = r;
    }
    for (const Vec brazier : braziers(w)) {
        for (const Enemy *r : roots(w)) {
            // Against a snag also while a cut root grows back: there is time to get there.
            if (rising ? r != rising : r->state != EnemyState::Chase && (mother || r->state != EnemyState::Regrow)) continue;
            const Vec bait = brazier + with_length(brazier - r->pos(), px(24));
            if (w.map().solid(bait.x / px(kTileSize), bait.y / px(kTileSize))) continue;
            bool first = true; // the resting root closest to him rises
            for (const Enemy *o : roots(w)) {
                if (o->state == r->state && length(bait - o->pos()) < length(bait - r->pos())) first = false;
            }
            if (!first || length(bait - r->pos()) > px(kLashReach - 10)) continue;
            if (length(bait - p.pos()) < closest) {
                closest = length(bait - p.pos());
                best = bait;
            }
        }
    }
    if (closest == 1 << 30 || closest < px(2)) return {};
    Input in = towards(p.pos(), best);
    if (closest < px(8)) in = {in.x / 3, in.y / 3, 0, 0, 0};
    return in;
}

// --- Against the Miller ------------------------------------------------------------------
// Waits behind a frame of the mill, so that the stone jams on it; keeps out of the line of a stone that will not jam,
// and of one that rolls or is hauled back; while he strains at the chain it goes up beside the furrow and strikes him.
// `bait` false: it never stands behind a frame, it only keeps out of the way and strikes when it can.

namespace detail {

inline std::vector<bf::Vec> frames(const bf::World &w) {
    std::vector<bf::Vec> out;
    for (int y = 0; y < w.map().height(); ++y) {
        for (int x = 0; x < w.map().width(); ++x) {
            if (w.map().at(x, y) == '|') out.push_back({bf::px(x * bf::kTileSize + 8), bf::px(y * bf::kTileSize + 8)});
        }
    }
    return out;
}

// Straight there, round a frame or a post in the way.
inline bf::Input go(const bf::World &w, bf::Vec to, int buttons = 0) {
    using namespace bf;
    const Vec from = w.player().pos();
    if (length(to - from) < px(3)) return {0, 0, 0, 0, buttons};
    const Vec dir = with_length(to - from, kUnit);
    const Vec probe = from + with_length(dir, px(12)) - Vec{0, px(3)};
    if (w.map().solid(probe.x / px(kTileSize), probe.y / px(kTileSize))) {
        // Along it, on the side away from its middle, and a little on.
        const Vec middle{probe.x / px(kTileSize) * px(kTileSize) + px(8), probe.y / px(kTileSize) * px(kTileSize) + px(8)};
        Vec along{-dir.y, dir.x};
        if (dot(along, from - middle) < 0) along = -along;
        const Vec d = with_length(along + Vec{dir.x / 4, dir.y / 4}, kAxisMax);
        return {d.x, d.y, 0, 0, buttons};
    }
    // Water that runs against him: across it, never up it.
    const Vec current = w.current_at(from);
    if (!current.zero() && dot(current, dir) < 0) {
        Vec across{-current.y, current.x};
        if (dot(across, dir) < 0) across = -across;
        const Vec d = with_length(across, kAxisMax);
        return {d.x, d.y, 0, 0, buttons};
    }
    return towards(from, to, buttons);
}

} // namespace detail

inline bf::Input mill_input(const bf::World &w, int step, bool bait = true) {
    using namespace bf;
    using namespace detail;
    const Player &p = w.player();
    const Enemy *m = w.miller();
    if (!m || p.state == PlayerState::Dead) return {};
    const Enemy *s = nullptr;
    for (const Enemy &e : w.enemies()) s = e.kind == EnemyKind::Stone ? &e : s;
    if (!s) return {};
    const auto press = [step](int button) { return step % 2 == 0 ? button : 0; };
    const Vec rest = m->pos() + Vec{0, px(kStoneAhead)};
    // Out of the stone's way.
    const bool locked = s->state == EnemyState::Windup && s->timer > w.state_steps(*s) - kHeaveAim;
    Vec a = rest;
    Vec b = rest + with_length(s->dir, s->reach);
    if (s->state == EnemyState::Act) a = s->pos();
    if (s->state == EnemyState::Sweep) b = s->pos();
    const bool danger = (locked && s->turn == 0) || s->state == EnemyState::Act || s->state == EnemyState::Sweep ||
                        (s->state == EnemyState::Recover && s->timer > w.state_steps(*s) - 20);
    const Vec on = closest_on_line(a, b, p.pos());
    if (danger && length(p.pos() - on) < px(spec(EnemyKind::Stone).radius + 16)) {
        Vec off{-s->dir.y, s->dir.x}; // straight off its line, to the side he is on
        if (dot(off, p.pos() - on) < 0) off = -off;
        const Vec d = with_length(off, kAxisMax);
        const bool close = length(p.pos() - s->pos()) < px(40) && s->state != EnemyState::Windup;
        return {d.x, d.y, 0, 0, close ? press(kDodge) : 0};
    }
    // His swat: away from him as soon as he no longer strains.
    if (m->state != EnemyState::Pinned && length(p.pos() - m->pos()) < px(spec(EnemyKind::Miller).attack_range + 30)) {
        const Vec d = with_length(p.pos() - m->pos() + Vec{0, px(20)}, kAxisMax);
        return {d.x, d.y, 0, 0, 0};
    }
    if (m->state == EnemyState::Pinned) { // he strains: up beside the furrow, and strike
        // The side the race runs to, so that it does not carry him into the furrow; with no race, his own.
        int side = p.x < m->x ? -1 : 1;
        for (int y = m->y; y < w.map().height() * px(kTileSize); y += px(kTileSize)) {
            const int flow = w.map().flow(m->x / px(kTileSize), y / px(kTileSize));
            if (flow != 0) {
                side = flow;
                break;
            }
        }
        const Vec spot = m->pos() + Vec{side * px(28), px(20)};
        if (length(spot - p.pos()) > px(6)) return go(w, spot);
        Input in = towards(p.pos(), m->pos(), press(kAttack));
        in.x = in.y = 0;
        return in;
    }
    // Behind the frame closest to him, as seen from the stone; without baiting, on open floor below the race.
    if (!bait) return go(w, m->pos() + Vec{px(170), px(72)});
    Vec best = p.pos() + Vec{0, px(40)};
    int closest = 1 << 30;
    for (const Vec frame : frames(w)) {
        const Vec spot = frame + with_length(frame - rest, px(36));
        if (length(spot - p.pos()) < closest) {
            closest = length(spot - p.pos());
            best = spot;
        }
    }
    // Far from him while the stone is out, so his swat does not reach.
    return go(w, best);
}

// --- On the floors of the Drowned Mill -------------------------------------------------------
// Fights as bot_input does what stands on dry floor. A water snail in the race it pulls out with the rope, from dry
// floor, and strikes it on its back. `rope` false: it never throws the rope and strikes at the shells.
inline bf::Input mill_floor_input(const bf::World &w, int step, int reaction, bool rope = true) {
    using namespace bf;
    const Player &p = w.player();
    const Enemy *snail = nullptr;
    int snail_distance = 1 << 30;
    int other_distance = 1 << 30;
    for (const Enemy &e : w.enemies()) {
        if (e.state == EnemyState::Emerge) continue;
        const int distance = length(e.pos() - p.pos());
        if (!w.shelled(e)) {
            other_distance = std::min(other_distance, distance);
        } else if (distance < snail_distance) {
            snail = &e;
            snail_distance = distance;
        }
    }
    const auto row = [](int y) { return (y - 1) / px(kTileSize); };
    const int column = p.x / px(kTileSize);
    const auto to_bank = [&] {
        int up = 0;
        int down = 0;
        while (w.map().water(column, row(p.y) - up)) ++up;
        while (w.map().water(column, row(p.y) + down)) ++down;
        return Input{0, up < down ? -kAxisMax : kAxisMax, 0, 0, 0};
    };
    if (!snail || other_distance < px(110) || p.state == PlayerState::Dead) {
        const Input in = bot_input(w, step, reaction);
        // Nobody wades up the race: out of it first.
        const Vec current = w.current_at(p.pos());
        return p.wet && in.buttons == 0 && dot(current, {in.x, in.y}) < 0 ? to_bank() : in;
    }
    const Vec to = snail->pos() - p.pos();
    if (!rope) {
        Input in = detail::towards(p.pos(), snail->pos());
        if (snail_distance < px(26) && step % 2 == 0) in.buttons = kAttack;
        return in;
    }
    if (p.wet) { // on to its race, or out of it to the nearer bank
        const int way = to.y < 0 ? -1 : 1;
        bool same = true;
        for (int y = row(p.y); y != row(snail->y); y += way) same = same && w.map().water(column, y);
        if (!same) return {0, way * kAxisMax, 0, 0, 0};
        return to_bank();
    }
    // Along the bank first, so that it does not wade; across only towards a race that is still too far.
    if (snail_distance > px(kHitchRange - 25)) {
        const bool along = std::abs(to.x) > px(60);
        return {along ? (to.x < 0 ? -kAxisMax : kAxisMax) : 0, along ? 0 : (to.y < 0 ? -kAxisMax : kAxisMax), 0, 0, 0};
    }
    if (p.state != PlayerState::Walk || p.hitch_pause > 0) return {};
    const Vec d = with_length(to, kAxisMax);
    return {0, 0, d.x, d.y, step % 2 == 0 ? kHitch : 0};
}

} // namespace bf_test
