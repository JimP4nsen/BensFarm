#include "renovation.h"

#include <algorithm>
#include <cstdlib>

namespace bf {

Renovation::Renovation(Project project, std::uint64_t seed) : project_(project), rng_(seed) {
    switch (project_) {
    case Project::Roof: target_ = kBeatHit; break;
    case Project::Fence:
        target_ = static_cast<int>(rng_.uniform(200, 800));
        speed_ = 9;
        break;
    case Project::Barn:
        target_ = kFall;
        next_call();
        break;
    case Project::Forge:
        target_ = kTrack / 2;
        cursor_ = 200;
        speed_ = 1;
        break;
    }
}

int Renovation::goal() const {
    switch (project_) {
    case Project::Roof: return kNails;
    case Project::Fence: return kPlanks;
    case Project::Barn: return kHeaves;
    case Project::Forge: return kHeatGoal;
    }
    return 1;
}

int Renovation::window() const {
    switch (project_) {
    case Project::Roof: return kBeatWindow;
    case Project::Fence: return kPlankFit;
    case Project::Barn: return kHeaveWindow;
    case Project::Forge: return kHeatBand;
    }
    return 0;
}

int Renovation::mistakes() const {
    if (project_ != Project::Forge) return slips_;
    return slips_ + std::max(0, steps_ - progress_ - 240) / 180; // the first seconds go into heating up
}

void Renovation::slip(int rest) {
    ++slips_;
    rest_ = rest;
}

void Renovation::next_call() {
    side_ = rng_.chance(5000) ? 1 : -1;
    cursor_ = -static_cast<int>(rng_.uniform(0, 30)); // calls do not come like clockwork
}

void Renovation::step(int steer, bool button) {
    const bool pressed = button && !was_button_;
    const int pushed = steer != was_steer_ ? steer : 0;
    was_button_ = button;
    was_steer_ = steer;
    if (done()) return;
    ++steps_;

    switch (project_) {
    case Project::Roof:
        if (rest_ > 0) --rest_; // the bent nail is pulled out; the rain keeps its time
        if (++cursor_ >= kBeat) {
            cursor_ = 0;
            struck_ = false;
        }
        if (pressed && rest_ == 0 && !struck_) {
            if (std::abs(cursor_ - kBeatHit) <= kBeatWindow) {
                struck_ = true;
                ++progress_;
            } else {
                slip(20);
            }
        }
        break;
    case Project::Fence:
        if (rest_ > 0) {
            if (--rest_ == 0) target_ = static_cast<int>(rng_.uniform(150, 850));
            break;
        }
        cursor_ += speed_;
        if (cursor_ >= kTrack || cursor_ <= 0) {
            cursor_ = std::clamp(cursor_, 0, kTrack);
            speed_ = -speed_;
        }
        if (pressed) {
            if (std::abs(cursor_ - target_) <= kPlankFit) {
                ++progress_;
                speed_ += speed_ > 0 ? 1 : -1; // and the next comes a little quicker
                if (std::abs(speed_) > 16) speed_ = speed_ > 0 ? 16 : -16;
                rest_ = kPlankRest;
            } else {
                slip(kPlankRest);
            }
        }
        break;
    case Project::Barn:
        if (rest_ > 0) {
            if (--rest_ == 0) next_call();
            break;
        }
        ++cursor_;
        if (pushed != 0 && cursor_ > 0) {
            if (pushed == side_ && std::abs(cursor_ - kFall) <= kHeaveWindow) {
                ++progress_;
                next_call();
            } else {
                slip(30);
            }
        } else if (cursor_ > kFall + kHeaveWindow) {
            slip(30);
        }
        break;
    case Project::Forge: {
        if (rest_ > 0) {
            --rest_;
            break;
        }
        if (steps_ % 90 == 0 && rng_.chance(5000)) speed_ = -speed_;
        if (steps_ % 3 == 0) {
            target_ += speed_;
            if (target_ <= 420 || target_ >= 750) speed_ = -speed_;
        }
        cursor_ = std::max(0, cursor_ + (button ? 6 : -4));
        if (cursor_ >= kTrack) {
            cursor_ = kTrack / 2;
            slip(60);
        } else if (std::abs(cursor_ - target_) <= kHeatBand) {
            ++progress_;
        }
        break;
    }
    }
}

} // namespace bf
