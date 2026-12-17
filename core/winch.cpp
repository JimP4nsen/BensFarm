#include "winch.h"

#include <algorithm>
#include <cstdlib>

namespace bf {

void Winch::step(int steer, bool cranking) {
    if (done()) return;
    if (pause_ > 0) {
        --pause_;
        return;
    }
    if (--gust_steps_ <= 0) {
        gust_steps_ = static_cast<int>(rng_.uniform(35, 80));
        gust_ = static_cast<int>(rng_.uniform(8, 20)) * (rng_.chance(5000) ? 1 : -1);
    }
    const int calm = 2 + slips_; // halves
    const int tipping = swing_ / (900 * calm); // by itself, like a broom balanced on a hand
    const int wind = (cranking ? gust_ : gust_ / 2) * 2 / calm;
    speed_ += tipping + wind + std::clamp(steer, -kWinchSteer, kWinchSteer) * 70 / kWinchSteer;
    speed_ -= speed_ / (cranking ? 48 : 24);
    swing_ += speed_;
    if (std::abs(swing_) >= kWinchLimit) {
        ++slips_;
        height_ -= height_ % kWinchNotch;
        swing_ = 0;
        speed_ = 0;
        pause_ = kWinchSlipPause;
        return;
    }
    if (cranking) {
        const int off = std::abs(swing_);
        height_ = std::min(kWinchTop, height_ + (off < kWinchStraight ? 3 : off < kWinchWide ? 2 : 1));
    }
}

} // namespace bf
