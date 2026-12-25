// The enemies, their shots and the waves.

#include <algorithm>

#include "world.h"

namespace bf {

int World::spawn(EnemyKind kind, int x, int y) {
    Enemy e;
    e.id = next_id_++;
    e.kind = kind;
    e.x = x;
    e.y = y;
    e.max_health = spec(kind).health * (100 + (spec(kind).anchored ? 0 : kDepthHealth * level())) / 100;
    e.health = e.max_health;
    e.pause = spec(kind).pause / 2 + static_cast<int>(rng_.uniform(0, 30));
    enemies_.push_back(e);
    return e.id;
}

void World::spawn_crowd(int count) {
    for (int i = 0; i < count && !gates_.empty(); ++i) {
        const Vec gate = gates_[static_cast<std::size_t>(i) % gates_.size()];
        spawn(static_cast<EnemyKind>(i % kWaveKinds), gate.x, gate.y);
    }
}

Enemy *World::find_enemy(int id) {
    const auto it = std::find_if(enemies_.begin(), enemies_.end(), [id](const Enemy &e) { return e.id == id; });
    return it == enemies_.end() ? nullptr : &*it;
}

void World::set_enemy_state(Enemy &enemy, EnemyState state) {
    enemy.state = state;
    enemy.timer = 0;
}

// The dead stay in the list until here, so loops over the enemies stay valid.
void World::remove_dead() {
    std::erase_if(enemies_, [](const Enemy &e) { return e.health <= 0; });
}

// Whether the lid of a spud is between it and a blow that pushes it this way. It is down during and
// after its own attack. A blow strong enough to unbalance it at once goes right through.
bool blocks(const Enemy &e, int poise, Vec push) {
    return e.kind == EnemyKind::Spud && (e.state == EnemyState::Chase || e.state == EnemyState::Windup) &&
           poise < spec(e.kind).poise && cosine(e.dir, push) < 0;
}

void World::hit_enemy(Enemy &e, int damage, int poise, Vec knock) {
    if (e.kind == EnemyKind::Root) {
        hit_root(e, damage);
        return;
    }
    if (e.kind == EnemyKind::Rootmother) {
        hit_rootmother(e, damage);
        return;
    }
    if (e.kind == EnemyKind::Snag || e.kind == EnemyKind::Stone) { // a stump, a grindstone: nothing to hurt
        if (damage > 0) event(EventType::Block, e.pos(), 1);
        return;
    }
    if (e.kind == EnemyKind::Miller) {
        hit_miller(e, damage);
        return;
    }
    if (shelled(e)) { // neither hurt nor pushed nor unbalanced
        if (damage > 0) event(EventType::Block, e.pos());
        return;
    }
    const EnemySpec &s = spec(e.kind);
    const bool blocked = damage > 0 && blocks(e, poise, knock);
    if (blocked) {
        damage = 0;
        knock = {knock.x / 4, knock.y / 4};
    }
    if (e.state == EnemyState::Stunned) damage *= 2;
    e.health -= damage;
    e.knock = s.heavy ? Vec{knock.x / 4, knock.y / 4} : knock;
    if (damage > 0) event(EventType::Hit, e.pos(), damage);
    if (blocked) event(EventType::Block, e.pos());
    if (e.health <= 0) {
        event(EventType::Kill, e.pos(), static_cast<int>(e.kind));
        freeze(4);
        if (e.bleed > 0 && e.spreads) { // Spreading: those close to it start to bleed
            e.bleed = 0;
            for (Enemy &other : enemies_) {
                if (other.id == e.id || other.health <= 0 || other.bleed > 0 || length(other.pos() - e.pos()) > px(kSpreadReach)) continue;
                bleed(other, kBleedSteps, true);
            }
        }
        if (setup_.room > 0) {
            const Drop &loot = kDrops[static_cast<std::size_t>(e.kind)];
            if (rng_.chance(loot.chance)) {
                for (int i = 0; i < loot.count; ++i) drop(loot.kind, e.pos() + Vec{px(i * 8), 0});
            }
        }
        return;
    }
    e.poise_lost += poise;
    if (e.poise_lost < s.poise) return;
    e.poise_lost = 0;
    e.pause = std::max(e.pause, s.pause / 2);
    if (e.state != EnemyState::Stunned && e.state != EnemyState::Rooted) { // held, it cannot reel
        set_enemy_state(e, EnemyState::Stagger);
        event(EventType::Stagger, e.pos());
    }
}

void World::step_enemies() {
    remove_dead();
    for (Enemy &e : enemies_) {
        if (e.health > 0) step_enemy(e);
    }
    remove_dead();
    separate();
}

void World::step_enemy(Enemy &e) {
    const EnemySpec &s = spec(e.kind);
    ++e.timer;
    e.pause = std::max(0, e.pause - 1);
    e.shoved = std::max(0, e.shoved - 1);
    if (e.timer % 8 == 0) e.poise_lost = std::max(0, e.poise_lost - 1);
    if (e.bleed > 0) {
        --e.bleed;
        if (e.bleed % kBleedEvery == 0 && !shelled(e)) {
            event(EventType::Bleed, e.pos(), 1);
            const Vec knock = e.knock; // a wound does not stop what is flying
            hit_enemy(e, strength(kBleedDamage), 0, {});
            e.knock = knock;
            if (e.health <= 0) return;
        }
    }
    if (e.burn > 0) {
        step_burn(e);
        if (e.health <= 0) return;
    }
    if (s.anchored) {
        e.knock = {};
        e.flung = 0;
        if (e.kind == EnemyKind::Root) {
            step_root(e);
        } else if (e.kind == EnemyKind::Snag) {
            step_owner(e);
        } else if (e.kind == EnemyKind::Miller) {
            step_miller(e);
        } else if (e.kind == EnemyKind::Stone) {
            step_stone(e);
        } else {
            step_rootmother(e);
        }
        return;
    }
    if (!e.knock.zero()) {
        const bool free = move_enemy(e, e.knock);
        if (e.flung > 0) crash(e, free);
        e.knock = {e.knock.x * 13 / 16, e.knock.y * 13 / 16};
    }
    e.flung = e.knock.zero() ? 0 : std::max(0, e.flung - 1);
    if (e.health <= 0) return;
    const Vec to_player = player_.pos() - e.pos();
    const int distance = length(to_player);

    switch (e.state) {
    case EnemyState::Emerge:
        if (e.timer >= kEmergeSteps) set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Chase:
        if (player_.state != PlayerState::Dead) chase(e, to_player, distance);
        break;
    case EnemyState::Windup:
        if (e.timer <= s.windup - kAimLockSteps && !to_player.zero()) e.dir = with_length(to_player, kUnit);
        if (e.timer >= s.windup) {
            set_enemy_state(e, EnemyState::Act);
            if (e.kind == EnemyKind::Onion || e.kind == EnemyKind::Snail) shoot(e);
            if (e.kind == EnemyKind::Puffball) burst(e);
        }
        break;
    case EnemyState::Act:
        act(e, to_player, distance);
        break;
    case EnemyState::Recover:
        if (e.timer >= s.recover) set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Stagger:
        if (e.timer >= kStaggerSteps) set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Stunned:
        if (e.timer >= kStunSteps) set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Hooked: // moved by the rope
        break;
    case EnemyState::Rooted:
        if (e.timer >= e.hold) set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Sweep: // only roots of the Rootmother
    case EnemyState::Regrow:
        set_enemy_state(e, EnemyState::Chase);
        break;
    case EnemyState::Pinned: // only the Rootmother and her roots, handled in step_rootmother()
    case EnemyState::Tangled:
    case EnemyState::Buried:
    case EnemyState::Uprooting:
    case EnemyState::Uprooted:
        break;
    }
}

void World::chase(Enemy &e, Vec to_player, int distance) {
    const EnemySpec &s = spec(e.kind);
    if (!to_player.zero()) e.dir = with_length(to_player, kUnit);
    const bool snail = e.kind == EnemyKind::Snail;
    // A snail on dry floor only wants back.
    if (distance <= px(s.attack_range) && e.pause == 0 && !in_cloud(e) && (!snail || in_water(e.pos()))) {
        const auto attackers = std::count_if(enemies_.begin(), enemies_.end(), [](const Enemy &o) {
            return o.state == EnemyState::Windup || o.state == EnemyState::Act;
        });
        if (attackers < kMaxAttackers + level()) {
            set_enemy_state(e, EnemyState::Windup);
            return;
        }
    }
    if (snail) {
        crawl(e, to_player, distance);
        return;
    }
    // Where to wait: most crowd in, casks keep charging distance, onions stay far away.
    int near_by = 30;
    int far_off = 38;
    if (e.kind == EnemyKind::Onion) {
        near_by = kOnionNear;
        far_off = kOnionFar;
    } else if (e.kind == EnemyKind::Cask) {
        near_by = 60;
        far_off = 110;
    }
    const Vec forward = with_length(to_player, s.speed);
    // Half of them circle to the left, the others to the right.
    const Vec around = e.id % 2 == 0 ? Vec{-forward.y / 2, forward.x / 2} : Vec{forward.y / 2, -forward.x / 2};
    const Vec by = distance > px(far_off) ? forward : distance < px(near_by) ? -forward : around;
    if (!move_enemy(e, by)) move_enemy(e, around); // past a post, or out of a corner
}

// --- Spores (Wild, R2) ------------------------------------------------------------

bool World::in_cloud(const Enemy &e) const {
    if (spec(e.kind).anchored) return false; // roots do not breathe
    return std::any_of(clouds_.begin(), clouds_.end(), [&e](const Cloud &c) {
        return length(e.pos() - c.pos()) <= px(c.reach + spec(e.kind).radius);
    });
}

// --- Bleed (Blade) and Seedling (Wild) ----------------------------------------------

void World::bleed(Enemy &e, int steps, bool spreads) {
    if (spec(e.kind).anchored || e.health <= 0 || shelled(e)) return; // roots do not bleed
    e.bleed = std::max(e.bleed, steps);
    e.spreads = e.spreads || spreads;
    event(EventType::Bleed, e.pos());
}

// --- Fire (the ember rune) -----------------------------------------------------------

void World::ignite(Enemy &e, int steps) {
    if (spec(e.kind).anchored || e.health <= 0 || e.state == EnemyState::Emerge || in_water(e.pos())) return;
    if (e.burn == 0) event(EventType::Burn, e.pos());
    e.burn = std::max(e.burn, steps);
}

void World::step_burn(Enemy &e) {
    if (in_water(e.pos())) {
        e.burn = 0;
        event(EventType::Burn, e.pos(), 2);
        return;
    }
    if (--e.burn % kBurnEvery != 0) return;
    // Before it hurts: also what falls now passes it on. The time that is left shrinks, so it burns out in the end.
    for (Enemy &other : enemies_) {
        if (other.id == e.id || other.burn > 0 || e.burn == 0) continue;
        if (length(other.pos() - e.pos()) <= px(kBurnReach + spec(e.kind).radius + spec(other.kind).radius)) ignite(other, e.burn);
    }
    event(EventType::Burn, e.pos(), 1);
    const Vec knock = e.knock; // fire does not stop what is flying
    hit_enemy(e, strength(kBurnDamage), 0, {});
    e.knock = knock;
}

void World::step_sprouts() {
    for (Sprout &s : sprouts_) {
        ++s.steps;
        if (s.steps < kSproutGrow || ++s.bite < s.every || player_.state == PlayerState::Dead) continue;
        Enemy *closest = nullptr;
        int best = px(kSproutReach) + 1;
        for (Enemy &e : enemies_) {
            if (e.health <= 0 || e.state == EnemyState::Emerge || !vulnerable(e)) continue;
            const int distance = length(body_point(e, s.pos()) - s.pos()) - px(spec(e.kind).radius);
            if (distance < best) {
                best = distance;
                closest = &e;
            }
        }
        if (!closest) continue;
        s.bite = 0;
        const Vec away = closest->pos() - s.pos();
        event(EventType::Bite, body_point(*closest, s.pos()));
        hit_enemy(*closest, strength(kSproutDamage), kSproutPoise, with_length(away, speed(120)));
    }
    std::erase_if(sprouts_, [](const Sprout &s) { return s.steps >= s.life; });
}

void World::step_clouds() {
    for (Cloud &c : clouds_) --c.steps;
    std::erase_if(clouds_, [](const Cloud &c) { return c.steps <= 0; });
    for (Enemy &e : enemies_) {
        if (e.state != EnemyState::Windup || e.health <= 0 || !in_cloud(e)) continue;
        set_enemy_state(e, EnemyState::Chase);
        e.pause = std::max(e.pause, spec(e.kind).pause / 2);
        event(EventType::Fizzle, e.pos());
    }
}

void World::act(Enemy &e, Vec to_player, int distance) {
    const EnemySpec &s = spec(e.kind);
    const bool free = move_enemy(e, with_length(e.dir, s.act_speed));
    const bool touches = e.kind != EnemyKind::Onion && e.kind != EnemyKind::Puffball && e.kind != EnemyKind::Snail;
    if (touches && distance <= px(s.radius + kPlayerRadius)) {
        hurt_player(s.damage, to_player.zero() ? e.dir : to_player, e.kind, &e);
    }
    if (e.kind == EnemyKind::Cask) {
        for (Enemy &other : enemies_) {
            if (other.id == e.id || other.shoved > 0 || other.health <= 0 || other.state == EnemyState::Emerge) continue;
            const Vec to = other.pos() - e.pos();
            if (length(to) > px(s.radius + spec(other.kind).radius)) continue;
            other.shoved = 30;
            hit_enemy(other, kCaskShoveDamage, 20, with_length(to.zero() ? e.dir : to, speed(280)));
        }
        if (!free) {
            event(EventType::Slam, e.pos());
            e.knock = with_length(-e.dir, speed(90));
            e.pause = s.pause;
            set_enemy_state(e, EnemyState::Stunned);
            return;
        }
    }
    if (e.timer >= s.act) {
        e.pause = s.pause + static_cast<int>(rng_.uniform(0, 40));
        set_enemy_state(e, EnemyState::Recover);
    }
}

// Enemies push each other apart, so a crowd does not become one spot.
void World::separate() {
    const auto pushable = [](const Enemy &e) {
        return !spec(e.kind).anchored && e.state != EnemyState::Act && e.state != EnemyState::Hooked && e.state != EnemyState::Rooted;
    };
    for (std::size_t i = 0; i < enemies_.size(); ++i) {
        for (std::size_t j = i + 1; j < enemies_.size(); ++j) {
            Enemy &a = enemies_[i];
            Enemy &b = enemies_[j];
            const Vec between = b.pos() - a.pos();
            const int room = px(spec(a.kind).radius + spec(b.kind).radius);
            if (between.x >= room || between.x <= -room || between.y >= room || between.y <= -room) continue;
            if (length(between) >= room) continue;
            const Vec push = with_length(between.zero() ? Vec{a.id % 2 == 0 ? 1 : -1, 1} : between, kSub / 2);
            if (pushable(a)) move_enemy(a, -push);
            if (pushable(b)) move_enemy(b, push);
        }
    }
}

// The first thing it runs into takes the blow, and so does the enemy itself if that is a wall. Then it stops.
void World::crash(Enemy &e, bool free) {
    bool crashed = !free;
    for (Enemy &other : enemies_) {
        if (other.id == e.id || other.health <= 0 || other.state == EnemyState::Emerge) continue;
        const Vec to = other.pos() - e.pos();
        if (length(to) > px(spec(e.kind).radius + spec(other.kind).radius)) continue;
        crashed = true;
        hit_enemy(other, strength(kFlingDamage), kFlingPoise, with_length(to.zero() ? e.knock : to, speed(220)));
    }
    if (!crashed) return;
    event(EventType::Crash, e.pos());
    e.flung = 0;
    e.knock = {};
    if (!free) hit_enemy(e, strength(kFlingDamage), kFlingPoise, {});
}

// All at once in the first step, so that a roll at the right moment passes through it.
void World::burst(const Enemy &e) {
    event(EventType::Burst, e.pos());
    const Vec to_player = player_.pos() - e.pos();
    if (length(to_player) <= px(kBurstReach)) hurt_player(spec(e.kind).damage, to_player.zero() ? e.dir : to_player, e.kind);
    for (Enemy &other : enemies_) {
        if (other.id == e.id || other.health <= 0 || other.state == EnemyState::Emerge) continue;
        const Vec to = other.pos() - e.pos();
        if (length(to) > px(kBurstReach)) continue;
        hit_enemy(other, kBurstDamage, 20, with_length(to.zero() ? e.dir : to, speed(220)));
    }
}

// --- Shots ---------------------------------------------------------------------

void World::shoot(const Enemy &e) {
    constexpr int kCos = 247; // 15 degrees between the three
    constexpr int kSin = 66;
    const Vec d = with_length(e.dir, kShotSpeed);
    if (e.kind == EnemyKind::Snail) { // one jet
        shots_.push_back({next_id_++, e.x, e.y, d, 0, false, e.kind});
        event(EventType::Shoot, e.pos(), 1);
        return;
    }
    for (const int side : {-1, 0, 1}) {
        const Vec v = side == 0 ? d
                                : Vec{(d.x * kCos - side * d.y * kSin) / kUnit, (d.y * kCos + side * d.x * kSin) / kUnit};
        shots_.push_back({next_id_++, e.x, e.y, v});
    }
    event(EventType::Shoot, e.pos());
}

void World::step_shots() {
    std::erase_if(shots_, [this](Shot &s) {
        s.x += s.velocity.x;
        s.y += s.velocity.y;
        if (++s.steps > kShotSteps || map_.solid(s.x / px(kTileSize), s.y / px(kTileSize))) return true;
        if (!s.reflected) {
            if (length(player_.pos() - s.pos()) > px(kShotRadius + kPlayerRadius)) return false;
            const int before = player_.health;
            hurt_player(spec(s.from).damage, s.velocity, s.from);
            if (player_.health == before) return false; // flies on past a rolling Ben
            if (s.from == EnemyKind::Snail) player_.knock = with_length(s.velocity, kJetPush);
            event(EventType::ShotImpact, s.pos());
            return true;
        }
        for (Enemy &e : enemies_) {
            if (e.health <= 0 || e.state == EnemyState::Emerge) continue;
            if (length(e.pos() - s.pos()) > px(kShotRadius + spec(e.kind).radius)) continue;
            hit_enemy(e, kReflectedDamage, 20, with_length(s.velocity, speed(160)));
            event(EventType::ShotImpact, s.pos(), 1);
            return true;
        }
        return false;
    });
    remove_dead();
}

// --- Waves ---------------------------------------------------------------------

void World::step_waves() {
    if (player_.state == PlayerState::Dead) return;
    ++wave_timer_;
    if (!to_spawn_.empty()) {
        if (wave_timer_ < kSpawnPause || static_cast<int>(enemies_.size()) >= kMaxAlive) return;
        wave_timer_ = 0;
        if (to_spawn_.back() == EnemyKind::Snail) {
            const Vec at = race_gate();
            spawn(EnemyKind::Snail, at.x, at.y);
            to_spawn_.pop_back();
            return;
        }
        // A random gate, but not one right next to Ben.
        const auto last = static_cast<std::int64_t>(gates_.size()) - 1;
        std::size_t gate = static_cast<std::size_t>(rng_.uniform(0, last));
        for (std::size_t tries = 0; tries < gates_.size(); ++tries) {
            if (length(gates_[gate] - player_.pos()) >= px(56)) break;
            gate = (gate + 1) % gates_.size();
        }
        spawn(to_spawn_.back(), gates_[gate].x, gates_[gate].y);
        to_spawn_.pop_back();
    } else if (enemies_.empty()) {
        if (!wave_cleared_) {
            wave_cleared_ = true;
            wave_timer_ = 0;
            event(EventType::WaveClear, player_.pos(), wave_);
            if (setup_.room == 0) player_.health = std::min(kPlayerHealth, player_.health + kWaveHeal);
        }
        if (room() && wave_ >= room()->waves) {
            clear_room();
            return;
        }
        if (wave_timer_ < kWavePause) return;
        ++wave_;
        wave_cleared_ = false;
        wave_timer_ = 0;
        const Wave wave = setup_.room == 0 && setup_.practice > 0 ? practice_wave(static_cast<EnemyKind>(setup_.practice - 1), wave_)
                          : setup_.room == 0
                              ? wave_spec(wave_)
                              : room()->wave[static_cast<std::size_t>(wave_ - 1)];
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.spuds), EnemyKind::Spud);
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.puffballs), EnemyKind::Puffball);
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.casks), EnemyKind::Cask);
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.onions), EnemyKind::Onion);
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.turnips), EnemyKind::Turnip);
        to_spawn_.insert(to_spawn_.end(), static_cast<std::size_t>(wave.snails), EnemyKind::Snail);
        event(EventType::WaveStart, player_.pos(), wave_);
    }
}

} // namespace bf
