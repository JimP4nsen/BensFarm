#pragma once

// A simple fighter for tests and for judging the balance: walks up to the closest enemy, swings
// when it is in reach, and rolls aside when an attack is about to land. reaction: steps it takes
// to notice a windup; 1000 never rolls. With `rope` it throws the rope at whoever stands a little
// further away, whenever the rope is ready: that is when a skill does something.

#include "world.h"

namespace bf_test {

inline bf::Input bot_input(const bf::World &world, int step, int reaction, bool rope = false) {
    using namespace bf;
    const Player &p = world.player();
    Input in;
    const Enemy *closest = nullptr;
    int closest_distance = 1 << 30;
    Vec danger;
    for (const Enemy &e : world.enemies()) {
        if (e.state == EnemyState::Emerge) continue;
        const Vec to = e.pos() - p.pos();
        const int distance = length(to);
        // A cask that rolls is nothing to walk up to.
        if (distance < closest_distance && !(e.kind == EnemyKind::Cask && e.state == EnemyState::Act)) {
            closest = &e;
            closest_distance = distance;
        }
        const bool soon = e.state == EnemyState::Windup && e.timer >= reaction && e.timer >= spec(e.kind).windup - 4;
        const bool now = e.state == EnemyState::Act && e.timer >= reaction - spec(e.kind).windup;
        if (e.kind != EnemyKind::Onion && (soon || now) && distance < px(60)) danger = e.dir;
    }
    if (!danger.zero()) { // across the line of attack
        in.x = -danger.y;
        in.y = danger.x;
        if (step % 2 == 0) in.buttons = kDodge;
        return in;
    }
    if (!closest) return in;
    const Vec to = with_length(closest->pos() - p.pos(), kAxisMax);
    const bool ready = p.state == PlayerState::Walk && p.hitch_pause == 0;
    if (rope && ready && closest_distance > px(50) && closest_distance < px(kHitchRange - 20)) {
        in.aim_x = to.x;
        in.aim_y = to.y;
        if (step % 2 == 0) in.buttons = kHitch;
        return in;
    }
    if (closest_distance > px(30)) {
        in.x = to.x;
        in.y = to.y;
    } else {
        in.aim_x = to.x;
        in.aim_y = to.y;
        if (step % 2 == 0) in.buttons = kAttack; // a fresh press every other step
    }
    return in;
}

} // namespace bf_test
