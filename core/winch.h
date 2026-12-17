#pragma once

#include <cstdint>

#include "rng.h"

namespace bf {

// Mini-game of the well: crank up a load of stones that swings on the rope. Cranking is fast
// while the load hangs straight; if it swings too far it slips back to the last notch. It cannot
// be failed: every slip makes the load calmer. Without a slip it takes about 30 seconds.
inline constexpr int kWinchTop = 5400;
inline constexpr int kWinchNotch = 900;
inline constexpr int kWinchLimit = 100'000; // swing to each side
inline constexpr int kWinchStraight = 25'000;
inline constexpr int kWinchWide = 60'000;
inline constexpr int kWinchSlipPause = 45;
inline constexpr int kWinchSteer = 256;

class Winch {
public:
    explicit Winch(std::uint64_t seed = 1) : rng_(seed) {}

    // steer: -kWinchSteer to kWinchSteer, pushes the load to this side.
    void step(int steer, bool cranking);

    int height() const { return height_; } // 0 to kWinchTop
    int swing() const { return swing_; }   // -kWinchLimit to kWinchLimit
    int slips() const { return slips_; }
    bool slipping() const { return pause_ > 0; }
    bool done() const { return height_ >= kWinchTop; }
    int stars() const { return slips_ == 0 ? 3 : slips_ <= 2 ? 2 : 1; }

private:
    Rng rng_;
    int height_ = 0;
    int swing_ = 0;
    int speed_ = 0;
    int gust_ = 0;
    int gust_steps_ = 0;
    int slips_ = 0;
    int pause_ = 0;
};

} // namespace bf
