// Ben: walking, the weapon, the roll and the rope.

#include <algorithm>
#include <cstdlib>

#include "world.h"

namespace bf {

namespace {

constexpr int kAimDeadzone = kAxisMax / 4;

Facing facing_of(Vec dir, Facing before) {
    if (std::abs(dir.x) > std::abs(dir.y)) return dir.x > 0 ? Facing::Right : Facing::Left;
    if (std::abs(dir.y) > std::abs(dir.x)) return dir.y > 0 ? Facing::Down : Facing::Up;
    return before; // an exact diagonal keeps the facing
}

// The stick, never longer than kAxisMax: diagonals are not faster.
Vec limited(int x, int y) {
    const Vec v{std::clamp(x, -kAxisMax, kAxisMax), std::clamp(y, -kAxisMax, kAxisMax)};
    return length(v) > kAxisMax ? with_length(v, kAxisMax) : v;
}

} // namespace

void World::set_player_state(PlayerState state) {
    player_.state = state;
    player_.timer = 0;
}

void World::step_player(const Input &input) {
    Player &p = player_;
    const Vec move = limited(input.x, input.y);
    p.safe = std::max(0, p.safe - 1);
    p.dodge_pause = std::max(0, p.dodge_pause - 1);
    p.hitch_pause = std::max(0, p.hitch_pause - 1);
    p.guard = std::max(0, p.guard - 1);
    for (int &pause : p.pauses) pause = std::max(0, pause - 1);
    step_thorns();
    p.combo_window = std::max(0, p.combo_window - 1);
    p.moving = false;
    if (!p.knock.zero()) {
        move_player(p.knock);
        p.knock = {p.knock.x * 13 / 16, p.knock.y * 13 / 16};
    }
    ++p.timer;

    switch (p.state) {
    case PlayerState::Walk:
        if (try_dodge(move) || try_hitch(input, move) || try_active(input, move) || try_swing(input, move)) break;
        walk(move, p.wet ? kWadeSpeed : kWalkSpeed);
        break;
    case PlayerState::Swing:
        step_swing(input, move);
        break;
    case PlayerState::Charge:
        if (try_dodge(move) || try_hitch(input, move) || try_active(input, move)) break;
        if (p.timer == weapon().charge) event(EventType::ChargeReady, p.pos());
        if (special_ready() && p.timer == weapon().charge + kSpecialHold) {
            event(EventType::SpecialReady, p.pos(), static_cast<int>(setup_.held));
        }
        if (!(input.buttons & kAttack)) {
            if (special_held()) {
                start_special(input, move);
            } else if (p.timer >= weapon().charge) {
                start_swing(kHeavy, input, move);
            } else {
                set_player_state(PlayerState::Walk);
            }
            break;
        }
        walk(move, kWalkSpeed * 2 / 5);
        break;
    case PlayerState::Dodge: {
        // Fast at first, then running out.
        const int left = kDodgeSteps - p.timer;
        move_player(with_length(p.dir, kDodgeSpeed * std::min(left + 4, 12) / 12));
        if (p.timer >= kDodgeSteps) {
            p.dodge_pause = kDodgePause;
            set_player_state(PlayerState::Walk);
        }
        break;
    }
    case PlayerState::Hurt:
        if (p.timer >= kHurtSteps) set_player_state(PlayerState::Walk);
        break;
    case PlayerState::Hitch:
        step_hook();
        break;
    case PlayerState::Fly:
        step_fly();
        break;
    case PlayerState::Counter:
        if (try_dodge(move)) break;
        if (p.timer >= counter_steps()) set_player_state(PlayerState::Walk);
        break;
    case PlayerState::Bash:
        step_bash();
        break;
    case PlayerState::Special:
        step_special(move);
        break;
    case PlayerState::Dead:
        break;
    }
}

void World::walk(Vec move, int speed) {
    if (move.zero()) return;
    player_.moving = true;
    player_.facing = facing_of(move, player_.facing);
    player_.dir = with_length(move, kUnit);
    move_player({move.x * speed / kAxisMax, move.y * speed / kAxisMax});
}

// --- Aiming --------------------------------------------------------------------

Vec World::aim(const Input &input, Vec move) const {
    const Vec stick{input.aim_x, input.aim_y};
    if (length(stick) >= kAimDeadzone) return with_length(stick, kUnit);
    if (!move.zero()) return with_length(move, kUnit);
    return player_.dir;
}

Vec World::aim_help(Vec dir, int range, int cos_limit, bool *found, bool rope) const {
    int closest = px(range);
    Vec best = dir;
    for (const Enemy &e : enemies_) {
        const bool leaves = rope && e.kind == EnemyKind::Rootmother && e.health == 1 && e.state == EnemyState::Chase;
        const bool closed = rope && shelled(e); // in its shell the rope catches it all the same
        if (!leaves && !closed && (!vulnerable(e) || (rope && spec(e.kind).anchored))) continue;
        const Vec to = body_point(e, player_.pos()) - player_.pos();
        const int distance = length(to) - px(spec(e.kind).radius);
        if (distance <= closest && !to.zero() && cosine(dir, to) >= cos_limit) {
            closest = distance;
            best = with_length(to, kUnit);
            if (found) *found = true;
        }
    }
    return best;
}

// --- Roll ----------------------------------------------------------------------

bool World::try_dodge(Vec move) {
    if (dodge_buffer_ == 0 || player_.dodge_pause > 0) return false;
    dodge_buffer_ = 0;
    attack_buffer_ = 0;
    if (!move.zero()) player_.dir = with_length(move, kUnit);
    player_.facing = facing_of(player_.dir, player_.facing);
    set_player_state(PlayerState::Dodge);
    event(EventType::Dodge, player_.pos());
    return true;
}

// --- Weapon --------------------------------------------------------------------

bool World::try_swing(const Input &input, Vec move) {
    if (attack_buffer_ == 0) return false;
    const bool goes_on = player_.combo_window > 0 && player_.swing < weapon().combo - 1;
    start_swing(goes_on ? player_.swing + 1 : 0, input, move);
    return true;
}

void World::start_swing(int index, const Input &input, Vec move) {
    attack_buffer_ = 0;
    ++swings_;
    player_.swing = index;
    player_.dir = aim_help(aim(input, move), swing_spec(index).reach + kAimHelpExtra, kAimHelpCos);
    player_.facing = facing_of(player_.dir, player_.facing);
    set_player_state(PlayerState::Swing);
    event(EventType::Swing, player_.pos(), index);
}

void World::step_swing(const Input &input, Vec move) {
    Player &p = player_;
    if (try_dodge(move)) return; // at any time: the roll always saves
    const Swing &swing = swing_spec(p.swing);
    const int active_end = swing.windup + swing.active;
    if (p.timer <= active_end && swing.lunge > 0) move_player(with_length(p.dir, swing.lunge));
    if (p.timer == swing.windup + 1) event(EventType::Impact, p.pos() + with_length(p.dir, px(swing.reach * 2 / 3)), p.swing);
    if (p.timer > swing.windup && p.timer <= active_end) apply_swing(swing);
    // Double cut, Riposte, the sword's flurry: the next cut at once.
    if (p.timer >= swing.chain && (p.swing == kCut || p.swing == kSpecial) && p.cuts > 0) {
        --p.cuts;
        p.dir = aim_help(p.dir, swing.reach + kAimHelpExtra, kAimHelpCos);
        start_cut(p.swing);
        return;
    }
    if (p.timer >= swing.chain) {
        if (try_hitch(input, move)) return;
        if (attack_buffer_ > 0 && p.swing < weapon().combo - 1) {
            start_swing(p.swing + 1, input, move);
            return;
        }
    }
    if (p.timer >= active_end + swing.recover) {
        if (p.swing != kHeavy && (input.buttons & kAttack) && attack_buffer_ == 0) {
            set_player_state(PlayerState::Charge);
        } else {
            p.combo_window = p.swing < weapon().combo - 1 ? kComboWindow : 0;
            set_player_state(PlayerState::Walk);
        }
    }
}

void World::apply_swing(const Swing &swing) {
    const auto hits = [&](Vec at, int radius) {
        const Vec to = at - player_.pos();
        const int distance = length(to) - px(radius);
        // What touches Ben is hit everywhere in front of him, however narrow the arc.
        const int limit = distance <= px(4) ? std::min(swing.cos_arc, 0) : swing.cos_arc;
        return distance <= px(swing.reach) && cosine(player_.dir, to) >= limit;
    };
    std::erase_if(crates_, [&](const Crate &crate) {
        if (!hits(crate.at, 7)) return false;
        break_crate(crate);
        return true;
    });
    for (Enemy &e : enemies_) {
        const int radius = e.kind == EnemyKind::Rootmother && e.health == 1 ? 12 : spec(e.kind).radius;
        const Vec at = body_point(e, player_.pos());
        if (e.last_swing == swings_ || e.state == EnemyState::Emerge || e.health <= 0 || !hits(at, radius)) continue;
        e.last_swing = swings_;
        if (setup_.oiled && e.kind == EnemyKind::Root && oil_root(e)) setup_.oiled = false;
        const Vec away = e.pos() - player_.pos();
        int damage = swing.damage;
        if (swing.tip > 0 && length(at - player_.pos()) - px(radius) >= px(swing.reach - kTipDepth)) {
            damage = damage * (100 + swing.tip) / 100;
        }
        int poise = swing.poise;
        // The sword: in the last steps of a windup, when the enemy no longer turns after Ben, its attack is broken
        // off, also through a spud's lid. Earlier it is an ordinary blow.
        // The flurry breaks it off at any time of the windup, and goes through a spud's lid.
        const bool late = e.timer > spec(e.kind).windup - kAimLockSteps || swing.breaks;
        const bool closed = shelled(e);
        if (swing.interrupt && e.state == EnemyState::Windup && !spec(e.kind).anchored && late && !closed) {
            poise = std::max(poise, spec(e.kind).poise - e.poise_lost);
            event(EventType::Interrupt, e.pos());
        } else if (swing.breaks && e.kind == EnemyKind::Spud) {
            poise = std::max(poise, spec(e.kind).poise - e.poise_lost);
        }
        int push = swing.knock;
        // Pulled in, but not into him: a push fades out after 16/3 of its first step.
        if (push < 0) push = -std::clamp((length(away) - px(kReapRoom)) * 3 / 16, 1, -push);
        const Vec knock = with_length(away.zero() ? player_.dir : away, push);
        damage = critical(damage, e, poise, knock);
        const bool catches = setup_.ember && player_.swing == weapon().combo - 1 && !blocks(e, poise, knock);
        hit_enemy(e, strength(damage), poise, knock);
        if (!closed) landed(player_.swing, damage); // a shell teaches him nothing
        if (catches) ignite(e, kBurnSteps);
        if (player_.swing == kNotch && e.health > 0) {
            const Variant v = setup_.variant(Active::Bleed);
            bleed(e, v == Variant::A ? kDeepBleedSteps : kBleedSteps, v == Variant::B);
        }
        if (swing.fling > 0 && e.health > 0 && !spec(e.kind).heavy && !e.knock.zero()) e.flung = swing.fling;
        freeze(swing.stop);
    }
    for (Shot &s : shots_) {
        if (s.reflected || !hits(s.pos(), kShotRadius)) continue;
        s.reflected = true;
        s.steps = 0;
        s.velocity = with_length(aim_help(player_.dir, 200, kAimHelpCos), kReflectedSpeed);
        event(EventType::Reflect, s.pos());
        freeze(2);
    }
}

// --- Rope ----------------------------------------------------------------------

bool World::try_hitch(const Input &input, Vec move) {
    if (hitch_buffer_ == 0 || player_.hitch_pause > 0) return false;
    hitch_buffer_ = 0;
    player_.dir = aim_help(aim(input, move), kHitchRange, kHitchCos, nullptr, true);
    player_.facing = facing_of(player_.dir, player_.facing);
    player_.hook = player_.pos();
    player_.hooked = 0;
    player_.land = {};
    set_player_state(PlayerState::Hitch);
    event(EventType::Throw, player_.pos());
    return true;
}

void World::end_hitch(bool landed) {
    if (Enemy *e = find_enemy(player_.hooked); e && e->state == EnemyState::Hooked) {
        set_enemy_state(*e, EnemyState::Stagger);
        e->timer = kStaggerSteps - kHitchStagger; // longer than usual: time for a swing
        // Somebody who stands dry has pulled the snail out of the race: it lies on its back.
        if (e->kind == EnemyKind::Snail && landed && !player_.wet) {
            set_enemy_state(*e, EnemyState::Stunned);
            event(EventType::Flip, e->pos());
        }
    }
    player_.hitch_pause = kHitchPause;
    player_.land = {};
    set_player_state(PlayerState::Walk);
    if (landed) land();
    player_.hooked = 0;
}

// --- R2, L1, L2 -------------------------------------------------------------------

int World::counter_steps() const {
    return player_.counter == Variant::B ? kLongCounterSteps : kCounterSteps;
}

Vec World::ahead(int pixels) const {
    const Player &p = player_;
    Vec at = p.pos();
    for (int i = 0; i < pixels; i += 4) {
        const Vec next = p.pos() + with_length(p.dir, px(i));
        if (map_.solid(next.x / px(kTileSize), (next.y - 1) / px(kTileSize))) break;
        at = next;
    }
    return at;
}

// The first slot whose button was pressed and whose move is ready.
bool World::try_active(const Input &input, Vec move) {
    for (std::size_t i = 0; i < kSlots; ++i) {
        const Active m = setup_.slots[i];
        if (slot_buffers_[i] == 0 || m == Active::None || player_.pauses[i] > 0) continue;
        slot_buffers_[i] = 0;
        player_.dir = aim(input, move);
        player_.facing = facing_of(player_.dir, player_.facing);
        player_.pauses[i] = kActivePauses[static_cast<std::size_t>(m)];
        use_move(m, player_.pos());
        return true;
    }
    return false;
}

void World::use_move(Active move, Vec) {
    Player &p = player_;
    const Variant v = setup_.variant(move);
    switch (move) {
    case Active::None:
        break;
    case Active::Counter:
        p.counter = v;
        set_player_state(PlayerState::Counter);
        event(EventType::Counter, p.pos());
        break;
    case Active::Bash:
        p.bash = v;
        if (v == Variant::A) p.safe = std::max(p.safe, kChargeWindup + 3); // a shoulder first: nothing gets through it
        if (v != Variant::B) p.dir = aim_help(p.dir, kBashReach + kAimHelpExtra, kAimHelpCos);
        p.facing = facing_of(p.dir, p.facing);
        set_player_state(PlayerState::Bash);
        break;
    case Active::Spores: {
        const Vec at = ahead(kSporeAhead);
        clouds_.push_back({at.x, at.y, v == Variant::B ? kLingerSteps : kSporeSteps,
                           v == Variant::A ? kThickSporeReach : kSporeReach, v == Variant::B ? kLingerSteps : kSporeSteps});
        event(EventType::Spores, at, v == Variant::A ? kThickSporeReach : kSporeReach);
        break;
    }
    case Active::Bleed:
        p.dir = aim_help(p.dir, kNotchSwing.reach + kAimHelpExtra, kAimHelpCos);
        start_cut(kNotch);
        break;
    case Active::Thorns:
        p.thorns = kThornSteps;
        p.thorn_variant = v;
        event(EventType::Thorns, p.pos());
        break;
    case Active::Seedling: {
        const Vec at = ahead(kSproutAhead);
        Sprout sprout{at.x, at.y};
        sprout.life = v == Variant::B ? kOldSproutSteps : kSproutSteps;
        sprout.every = v == Variant::A ? kQuickSproutEvery : kSproutEvery;
        sprout.bite = sprout.every; // the first bite as soon as it has grown
        sprouts_.push_back(sprout);
        event(EventType::Sprout, at);
        break;
    }
    }
}

void World::step_bash() {
    Player &p = player_;
    const int windup = bash_windup(p.bash);
    if (p.bash != Variant::B && p.timer <= windup + 3) move_player(with_length(p.dir, kBashLunge));
    if (p.timer == windup) {
        event(EventType::Bash, p.bash == Variant::B ? p.pos() : p.pos() + with_length(p.dir, px(kBashReach / 2)), p.bash == Variant::B);
        freeze(3);
        for (Enemy &e : enemies_) {
            if (e.health <= 0 || e.state == EnemyState::Emerge || spec(e.kind).anchored) continue;
            const Vec to = e.pos() - p.pos();
            const bool in_front = to.zero() || cosine(p.dir, to) >= kBashCos || p.bash == Variant::B;
            if (length(to) - px(spec(e.kind).radius) > px(kBashReach) || !in_front) continue;
            hit_enemy(e, strength(p.bash == Variant::A ? kChargeDamage : kBashDamage), kBashPoise,
                      with_length(to.zero() ? p.dir : to, kBashKnock));
        }
    }
    if (p.timer >= kBashSteps) set_player_state(PlayerState::Walk); // the charge recovers faster
}

// --- Special attacks ------------------------------------------------------------

bool World::special_ready() const { return setup_.special && player_.power >= kPowerFull; }

bool World::special_held() const {
    return player_.state == PlayerState::Charge && special_ready() && player_.timer >= weapon().charge + kSpecialHold;
}

bool World::special_is(Weapon weapon, bool second) const {
    return player_.state == PlayerState::Special && setup_.held == weapon && setup_.second == second;
}

int World::special_steps() const {
    if (setup_.second) {
        switch (setup_.held) {
        case Weapon::Scythe: return 0; // one cut
        case Weapon::Hammer: return kThrowWindup + 2 * px(kThrowReach) / kThrowSpeed; // about: until it is caught
        case Weapon::Sword: return kDashWindup + kDashSteps + kDashRecover;
        case Weapon::Spear: return kSkewerWindup + kSkewerSteps + kSkewerRecover;
        }
    }
    switch (setup_.held) {
    case Weapon::Scythe: return kWhirlSteps;
    case Weapon::Hammer: return kQuakeSteps;
    case Weapon::Sword: return 0;
    case Weapon::Spear: return kVaultSteps;
    }
    return 0;
}

// The damage of what lands is mastery of the weapon; the weapon's own blows fill the bar too. The skills' cuts are not
// the weapon's.
void World::landed(int swing, int damage) {
    if (swing >= kCut && swing != kSpecial) return;
    setup_.mastery += damage;
    if (swing != kSpecial && setup_.special) player_.power = std::min(kPowerFull, player_.power + damage);
}

void World::start_special(const Input &input, Vec move) {
    Player &p = player_;
    p.power = 0;
    attack_buffer_ = 0;
    const Weapon held = setup_.held;
    const bool second = setup_.second;
    const int range = held == Weapon::Spear && !second ? kVaultReach : swing_spec(kSpecial).reach + kAimHelpExtra;
    p.dir = aim_help(aim(input, move), range, kAimHelpCos);
    p.facing = facing_of(p.dir, p.facing);
    event(EventType::Special, p.pos(), static_cast<int>(held));
    if (held == (second ? Weapon::Scythe : Weapon::Sword)) { // the reaping arc, the flurry
        p.cuts = second ? 0 : kFlurryCuts - 1;
        start_cut(kSpecial);
        return;
    }
    p.swing = kSpecial;
    p.mark = p.pos();
    p.back = false;
    p.skewered = 0;
    set_player_state(PlayerState::Special);
    if (held != (second ? Weapon::Sword : Weapon::Spear)) return;
    // Over the closest one in front, or through it, to land a little beyond it; with nobody there, a plain leap.
    int far = px(second ? kDashPlain : kVaultPlain);
    int closest = px(second ? kDashReach : kVaultReach) + 1;
    for (const Enemy &e : enemies_) {
        if (e.health <= 0 || e.state == EnemyState::Emerge) continue;
        const Vec to = e.pos() - p.pos();
        const int edge = length(to) - px(spec(e.kind).radius);
        if (edge >= closest || to.zero() || cosine(p.dir, to) < kAimHelpCos) continue;
        closest = edge;
        far = length(to) + px(second ? kDashPast : kVaultPast);
    }
    if (second) {
        p.leap = with_length(p.dir, far / kDashSteps);
        return;
    }
    p.leap = with_length(p.dir, far / kVaultSteps);
    event(EventType::Vault, p.pos());
}

void World::step_special(Vec move) {
    Player &p = player_;
    if (setup_.second) {
        switch (setup_.held) {
        case Weapon::Scythe: break; // the reaping arc is a cut: never here
        case Weapon::Hammer: step_throw(move); break;
        case Weapon::Sword: step_dash(); break;
        case Weapon::Spear: step_skewer(); break;
        }
        return;
    }
    switch (setup_.held) {
    case Weapon::Scythe: // the whirlwind: a turn all round every so often, and he can walk with it
        if (try_dodge(move)) return;
        walk(move, kWhirlSpeed);
        if ((p.timer - 1) % kWhirlEvery == 0) {
            ++swings_;
            event(EventType::Swing, p.pos(), kSpecial);
            apply_swing(swing_spec(kSpecial));
        }
        break;
    case Weapon::Hammer: // the earthquake: raised, then the crack runs
        if (p.timer < kQuakeWindup) {
            if (try_dodge(move)) return;
        } else {
            step_quake();
        }
        break;
    case Weapon::Sword: // the flurry is made of cuts: never here
        break;
    case Weapon::Spear: // the vault: through the air, then the thrust back at what he leapt over
        move_player(p.leap);
        if (p.timer >= kVaultSteps) {
            event(EventType::Vault, p.pos(), 1);
            p.dir = aim_help(-p.dir, swing_spec(kSpecial).reach + kAimHelpExtra, kAimHelpCos);
            start_cut(kSpecial);
            return;
        }
        break;
    }
    if (p.state == PlayerState::Special && p.timer >= special_steps()) set_player_state(PlayerState::Walk);
}

void World::step_quake() {
    Player &p = player_;
    const Swing &swing = swing_spec(kSpecial);
    if (p.timer == kQuakeWindup) {
        ++swings_;
        p.crack = length(ahead(kQuakeReach) - p.pos());
        event(EventType::Impact, p.pos() + with_length(p.dir, px(12)), kSpecial);
        event(EventType::Quake, p.pos() + with_length(p.dir, p.crack), p.crack / kSub);
        freeze(swing.stop);
    }
    const int run = std::min(p.crack, px((p.timer - kQuakeWindup + 1) * kQuakeSpeed));
    const Vec end = p.pos() + with_length(p.dir, run);
    smash_crates(p.pos(), end, kQuakeWidth);
    for (Enemy &e : enemies_) {
        if (e.last_swing == swings_ || e.health <= 0 || e.state == EnemyState::Emerge) continue;
        const Vec at = body_point(e, p.pos());
        if (length(at - closest_on_line(p.pos(), end, at)) > px(kQuakeWidth + spec(e.kind).radius)) continue;
        e.last_swing = swings_;
        const Vec away = e.pos() - p.pos();
        const Vec knock = with_length(away.zero() ? p.dir : away, swing.knock);
        const int damage = critical(swing.damage, e, swing.poise, knock);
        hit_enemy(e, strength(damage), swing.poise, knock);
        landed(kSpecial, damage);
        if (e.health > 0 && !spec(e.kind).heavy && !e.knock.zero()) e.flung = swing.fling;
    }
}

void World::smash_crates(Vec from, Vec to, int width) {
    std::erase_if(crates_, [&](const Crate &crate) {
        if (length(crate.at - closest_on_line(from, to, crate.at)) > px(width + 7)) return false;
        break_crate(crate);
        return true;
    });
}

void World::strike_line(Vec from, Vec to, int width, Vec knock) {
    const Swing &swing = swing_spec(kSpecial);
    smash_crates(from, to, width);
    for (Enemy &e : enemies_) {
        if (e.last_swing == swings_ || e.health <= 0 || e.state == EnemyState::Emerge) continue;
        const Vec at = body_point(e, from);
        if (length(at - closest_on_line(from, to, at)) > px(width + spec(e.kind).radius)) continue;
        e.last_swing = swings_;
        const bool closed = shelled(e);
        const int damage = critical(swing.damage, e, swing.poise, knock);
        hit_enemy(e, strength(damage), swing.poise, knock);
        if (!closed) landed(kSpecial, damage);
        if (swing.fling > 0 && !player_.back && e.health > 0 && !spec(e.kind).heavy && !e.knock.zero()) e.flung = swing.fling;
        freeze(swing.stop);
    }
}

void World::step_throw(Vec move) {
    Player &p = player_;
    if (try_dodge(move)) return; // and it is back in his hand
    if (p.timer < kThrowWindup) return;
    if (p.timer == kThrowWindup) {
        ++swings_;
        p.mark = p.pos();
        p.leap = with_length(p.dir, kThrowSpeed);
        p.crack = length(ahead(kThrowReach) - p.pos());
        event(EventType::Hurl, p.pos());
        return;
    }
    walk(move, kWhirlSpeed);
    const Vec from = p.mark;
    if (!p.back) {
        p.mark = p.mark + p.leap;
        p.crack -= kThrowSpeed;
        strike_line(from, p.mark, kThrowWidth, with_length(p.leap, swing_spec(kSpecial).knock));
        if (p.crack <= 0) { // a wall, or as far as he can throw it
            p.back = true;
            ++swings_; // it hits once more on the way back
            event(EventType::Hurl, p.mark, 1);
        }
        return;
    }
    const Vec home = p.pos() - p.mark;
    if (length(home) <= kThrowSpeed || p.timer >= kThrowMost) {
        event(EventType::Hurl, p.pos(), 2);
        set_player_state(PlayerState::Walk);
        return;
    }
    p.mark = p.mark + with_length(home, kThrowSpeed);
    strike_line(from, p.mark, kThrowWidth, with_length(home, swing_spec(kSpecial).knock / 3));
}

void World::step_dash() {
    Player &p = player_;
    if (p.timer <= kDashWindup) return;
    if (p.timer <= kDashWindup + kDashSteps) {
        move_player(p.leap);
        if (p.timer < kDashWindup + kDashSteps) return;
        ++swings_;
        const Vec way = p.pos() - p.mark;
        event(EventType::Dash, p.mark, length(way) / kSub);
        strike_line(p.mark, p.pos(), kDashWidth, with_length(way.zero() ? p.dir : -way, swing_spec(kSpecial).knock));
        p.dir = -p.dir; // he turns to them: the next blow meets their backs
        p.facing = facing_of(p.dir, p.facing);
        p.safe = std::max(p.safe, kDashRecover / 2);
        return;
    }
    if (p.timer >= special_steps()) set_player_state(PlayerState::Walk);
}

void World::step_skewer() {
    Player &p = player_;
    const Swing &swing = swing_spec(kSpecial);
    const int run_ends = kSkewerWindup + kSkewerSteps;
    if (p.timer <= kSkewerWindup) {
        if (p.timer == kSkewerWindup) ++swings_;
        return;
    }
    if (p.timer > run_ends) {
        if (p.timer >= special_steps()) set_player_state(PlayerState::Walk);
        return;
    }
    const auto stop = [&] { p.timer = run_ends; }; // only the recovery is left
    const bool free = move_player(with_length(p.dir, kSkewerSpeed));
    const Vec tip = p.pos() + with_length(p.dir, px(kSkewerTip));
    smash_crates(p.pos(), tip, 8);
    Enemy *carried = p.skewered ? find_enemy(p.skewered) : nullptr;
    if (p.skewered && (!carried || carried->health <= 0)) { // it did not live to see the wall: the next one, then
        p.skewered = 0;
        carried = nullptr;
    }
    if (!carried) {
        for (Enemy &e : enemies_) {
            if (e.last_swing == swings_ || e.health <= 0 || e.state == EnemyState::Emerge) continue;
            const Vec at = body_point(e, p.pos());
            if (length(at - closest_on_line(p.pos(), tip, at)) > px(6 + spec(e.kind).radius)) continue;
            e.last_swing = swings_;
            const bool fixed = spec(e.kind).heavy || spec(e.kind).anchored || shelled(e);
            const bool closed = shelled(e);
            const Vec knock = with_length(p.dir, fixed ? swing.knock : 0);
            const int damage = critical(swing.damage, e, swing.poise, p.dir);
            hit_enemy(e, strength(damage), swing.poise, knock);
            if (!closed) landed(kSpecial, damage);
            freeze(swing.stop);
            if (fixed) {
                stop();
                return;
            }
            if (e.health <= 0) continue;
            p.skewered = e.id;
            carried = &e;
            break;
        }
    }
    if (!carried) {
        if (!free) stop();
        return;
    }
    // On the tip: held off balance, and moved along until something solid is in the way.
    set_enemy_state(*carried, EnemyState::Stagger);
    carried->knock = {};
    const bool open = move_enemy(*carried, tip - carried->pos());
    for (Enemy &e : enemies_) { // those it is run into
        if (e.last_swing == swings_ || e.health <= 0 || e.state == EnemyState::Emerge || spec(e.kind).anchored) continue;
        const Vec to = e.pos() - carried->pos();
        if (length(to) > px(spec(e.kind).radius + spec(carried->kind).radius)) continue;
        e.last_swing = swings_;
        hit_enemy(e, strength(kSkewerBump), 30, with_length(to.zero() ? p.dir : to, speed(220)));
    }
    if (!open || !free) {
        event(EventType::Pin, carried->pos());
        hit_enemy(*carried, strength(kPinDamage), 0, {});
        landed(kSpecial, kPinDamage);
        if (carried->health > 0) {
            set_enemy_state(*carried, EnemyState::Rooted);
            carried->hold = kPinSteps;
        }
        freeze(8);
        stop();
    } else if (p.timer == run_ends) { // off the tip, into whoever is behind it
        carried->knock = with_length(p.dir, swing.knock);
        carried->flung = swing.fling;
    }
}

// Thorns: they run out; Bramble pricks who stands close every so often.
void World::step_thorns() {
    Player &p = player_;
    if (p.thorns == 0) return;
    --p.thorns;
    if (p.thorn_variant != Variant::B || p.thorns % kBrambleEvery != 0 || p.state == PlayerState::Dead) return;
    for (Enemy &e : enemies_) {
        if (e.health <= 0 || e.state == EnemyState::Emerge || !vulnerable(e)) continue;
        const Vec at = body_point(e, p.pos());
        if (length(at - p.pos()) - px(spec(e.kind).radius) > px(kBrambleReach)) continue;
        hit_enemy(e, strength(kBrambleDamage), 0, {});
        event(EventType::Thorns, at, 1);
    }
}

// --- Skills --------------------------------------------------------------------

void World::land() {
    Player &p = player_;
    const Variant v = setup_.skill_variant;
    switch (setup_.skill) {
    case Skill::None:
        break;
    case Skill::Blade: {
        // Towards what he caught, else to the closest enemy in front of him; nothing to cut, no cut.
        const Enemy *caught = find_enemy(p.hooked);
        if (caught && caught->health > 0 && caught->pos() != p.pos()) {
            p.dir = with_length(caught->pos() - p.pos(), kUnit);
        } else {
            bool found = false;
            p.dir = aim_help(p.dir, kCutSwing.reach + kAimHelpExtra, kAimHelpCos, &found);
            if (!found && v != Variant::B) break; // the wide cut needs nobody in front
        }
        if (v == Variant::B) {
            start_cut(kWideCut);
        } else {
            p.cuts = v == Variant::A ? 1 : 0;
            start_cut();
        }
        break;
    }
    case Skill::Ward: {
        const int reach = v == Variant::B ? kWideWardReach : kWardReach;
        p.guard = v == Variant::A ? kLongGuardSteps : kGuardSteps;
        event(EventType::Brace, p.pos(), reach);
        for (Enemy &e : enemies_) {
            const Vec away = e.pos() - p.pos();
            if (e.health <= 0 || e.state == EnemyState::Emerge || length(away) > px(reach + spec(e.kind).radius)) continue;
            hit_enemy(e, 0, v == Variant::B ? kWideWardPoise : kWardPoise, with_length(away.zero() ? p.dir : away, kWardKnock));
        }
        break;
    }
    case Skill::Wild: {
        int first = 1;
        const int reach = v == Variant::B ? kWideRootReach : kRootReach;
        for (Enemy &e : enemies_) {
            // A cask stunned against the wall stays stunned: it takes double damage that way.
            if (e.health <= 0 || e.state == EnemyState::Emerge || e.state == EnemyState::Stunned || spec(e.kind).anchored ||
                length(e.pos() - p.pos()) > px(reach)) {
                continue;
            }
            set_enemy_state(e, EnemyState::Rooted);
            e.hold = v == Variant::A ? kDeepRootSteps : kRootSteps;
            e.knock = {};
            event(EventType::Root, e.pos(), first);
            first = 0;
        }
        if (first) event(EventType::Root, p.pos(), 1); // they come up anyway, so that one sees where they would
        break;
    }
    }
}

void World::start_cut(int index) {
    ++swings_;
    attack_buffer_ = 0;
    player_.swing = index;
    player_.facing = facing_of(player_.dir, player_.facing);
    set_player_state(PlayerState::Swing);
    event(EventType::Swing, player_.pos(), index);
}

void World::step_hook() {
    Player &p = player_;
    if (p.hooked != 0) { // pulling a light enemy
        Enemy *e = find_enemy(p.hooked);
        if (e && e->kind == EnemyKind::Rootmother) {
            p.hook = body_point(*e, p.pos());
            if (e->state != EnemyState::Uprooting) end_hitch();
            return;
        }
        if (!e || e->state != EnemyState::Hooked) {
            end_hitch();
            return;
        }
        const Vec to = p.pos() - e->pos();
        const bool free = move_enemy(*e, with_length(to, std::min(kHitchPull, length(to))));
        p.hook = e->pos();
        const bool arrived = length(p.pos() - e->pos()) <= px(kHitchArrive);
        if (!free || arrived) end_hitch(arrived);
        return;
    }

    p.hook = p.hook + with_length(p.dir, kHitchSpeed);
    for (Enemy &e : enemies_) {
        if (e.kind == EnemyKind::Rootmother && hook_rootmother(e)) {
            p.hooked = e.id;
            p.hook = body_point(e, p.pos());
            event(EventType::Hook, p.hook);
            return;
        }
        if (e.state == EnemyState::Emerge || spec(e.kind).anchored || length(e.pos() - p.hook) > px(spec(e.kind).radius + 5)) {
            continue;
        }
        p.hooked = e.id;
        p.hook = e.pos();
        event(EventType::Hook, p.hook);
        freeze(3);
        if (spec(e.kind).heavy) {
            set_player_state(PlayerState::Fly);
        } else {
            set_enemy_state(e, EnemyState::Hooked);
        }
        return;
    }
    const int column = p.hook.x / px(kTileSize);
    const int row = p.hook.y / px(kTileSize);
    if (map_.hookable(column, row)) {
        event(EventType::Hook, p.hook);
        if (map_.water(column, row)) { // a beam: he swings under it and comes down as far beyond it
            const Vec beam{column * px(kTileSize) + px(kTileSize) / 2, row * px(kTileSize) + px(kTileSize) / 2};
            const Vec across = beam - p.pos();
            const int far = length(across);
            p.hook = beam;
            p.land = beam;
            for (int d = 4; px(d) <= far; d += 4) { // up to a wall
                const Vec at = beam + with_length(across, px(d));
                if (map_.solid(at.x / px(kTileSize), (at.y - 1) / px(kTileSize)) ||
                    map_.solid(at.x / px(kTileSize), (at.y - kBodyHeight) / px(kTileSize))) {
                    break;
                }
                p.land = at;
            }
        }
        set_player_state(PlayerState::Fly);
    } else if (map_.solid(column, row) || length(p.hook - p.pos()) >= px(kHitchRange)) {
        end_hitch();
    }
}

void World::step_fly() {
    Player &p = player_;
    Enemy *e = find_enemy(p.hooked);
    if (p.hooked != 0 && !e) {
        end_hitch();
        return;
    }
    if (e) p.hook = e->pos();
    const Vec target = p.land.zero() ? p.hook : p.land;
    const Vec to = target - p.pos();
    const bool free = move_player(with_length(to, std::min(kHitchPull, length(to))));
    const bool arrived = length(target - p.pos()) <= px(e ? kHitchArrive : 4);
    if (arrived && e) hit_enemy(*e, strength(kHitchDamage), kHitchPoise, {});
    if (arrived || !free) {
        p.safe = std::max(p.safe, 10);
        end_hitch(arrived || !e); // a post stops him at its edge: that is where he lands
    }
}

// --- Food ----------------------------------------------------------------------

// Wood, stumps and lids take no damage, so they have nothing to be critical about: no dice for them.
int World::critical(int damage, const Enemy &e, int poise, Vec knock) {
    if (crit_chance_ == 0 || damage <= 0 || !vulnerable(e) || blocks(e, poise, knock) || !rng_.chance(crit_chance_)) {
        return damage;
    }
    damage = damage * (100 + kCritDamage) / 100;
    event(EventType::Crit, e.pos(), strength(damage));
    return damage;
}

int World::strength(int damage) const { // with the level of the weapon and the pepper
    return damage * (100 + level_damage(setup_.weapon) + (setup_.spiced ? kPepperDamage : 0)) / 100;
}

// Possible in the middle of everything, but never wasted: not with full health, no second pepper, no oil on oil.
void World::eat(int pressed) {
    eat_pause_ = std::max(0, eat_pause_ - 1);
    if (eat_pause_ > 0 || player_.state == PlayerState::Dead) return;
    int &carrots = setup_.food[static_cast<std::size_t>(Food::Carrot)];
    int &peppers = setup_.food[static_cast<std::size_t>(Food::Pepper)];
    int &oil = setup_.food[static_cast<std::size_t>(Food::Oil)];
    int &potions = setup_.food[static_cast<std::size_t>(Food::HealthPotion)];
    if ((pressed & kDrinkPotion) && potions > 0 && player_.health < kPlayerHealth) {
        --potions;
        player_.health = std::min(kPlayerHealth, player_.health + kPotionHeal);
        event(EventType::Eat, player_.pos(), static_cast<int>(Food::HealthPotion));
    } else if ((pressed & kEatCarrot) && carrots > 0 && player_.health < kPlayerHealth) {
        --carrots;
        player_.health = std::min(kPlayerHealth, player_.health + kCarrotHeal);
        event(EventType::Eat, player_.pos(), static_cast<int>(Food::Carrot));
    } else if ((pressed & kEatPepper) && peppers > 0 && !setup_.spiced) {
        --peppers;
        setup_.spiced = true;
        event(EventType::Eat, player_.pos(), static_cast<int>(Food::Pepper));
    } else if ((pressed & kOilBlade) && oil > 0 && !setup_.oiled) {
        --oil;
        setup_.oiled = true;
        event(EventType::Eat, player_.pos(), static_cast<int>(Food::Oil));
    } else {
        return;
    }
    eat_pause_ = kEatPause;
}

// --- Being hit -----------------------------------------------------------------

void World::hurt_player(int damage, Vec push, EnemyKind by, Enemy *who) {
    Player &p = player_;
    const bool rolls = p.state == PlayerState::Dodge && p.timer <= kDodgeSafeSteps;
    const bool vaults = special_is(Weapon::Spear, false) || (special_is(Weapon::Sword, true) && p.timer <= kDashWindup + kDashSteps);
    if (p.safe > 0 || rolls || vaults || p.state == PlayerState::Fly || p.state == PlayerState::Dead) return;
    if (p.guard > 0) { // Ward: braced
        p.guard = 0;
        p.safe = kDodgeSafeSteps;
        event(EventType::Guard, p.pos());
        freeze(4);
        if (who) hit_enemy(*who, 0, kWardPoise, with_length(push.zero() ? -p.dir : -push, kWardKnock));
        return;
    }
    if (p.state == PlayerState::Counter) { // Blade, R2: not taken, and answered
        p.safe = kDodgeSafeSteps;
        if (who && who->health > 0 && who->pos() != p.pos()) {
            p.dir = with_length(who->pos() - p.pos(), kUnit);
            event(EventType::Counter, who->pos(), 1);
            if (!spec(who->kind).anchored) hit_enemy(*who, 0, spec(who->kind).poise, {}); // stopped mid-leap
            p.cuts = p.counter == Variant::A ? 1 : 0;
            start_cut();
        } else {
            event(EventType::Counter, p.pos(), 1);
            set_player_state(PlayerState::Walk);
        }
        freeze(5);
        return;
    }
    if (p.thorns > 0) { // Ward: the blow is taken, but whoever struck it is pricked
        if (who && who->health > 0 && !spec(who->kind).anchored) {
            const Vec away = who->pos() - p.pos();
            hit_enemy(*who, strength(kThornDamage), kThornPoise, with_length(away.zero() ? -p.dir : away, kThornKnock));
            event(EventType::Thorns, who->pos(), 1);
        }
        if (p.thorn_variant == Variant::A) damage = (damage + 1) / 2; // Bark
    }
    if (p.state == PlayerState::Hitch) end_hitch();
    last_hurt_by_ = static_cast<int>(by);
    if (!spec(by).anchored) damage = damage * (100 + kDepthDamage * level()) / 100; // roots keep their own numbers
    p.health = std::max(0, p.health - damage);
    p.knock = with_length(push, speed(260));
    p.safe = kHurtSafeSteps;
    p.combo_window = 0;
    attack_buffer_ = 0;
    event(EventType::PlayerHurt, p.pos(), damage);
    freeze(6);
    if (p.health == 0) {
        set_player_state(PlayerState::Dead);
        event(EventType::PlayerDead, p.pos());
    } else {
        set_player_state(PlayerState::Hurt);
    }
}

} // namespace bf
