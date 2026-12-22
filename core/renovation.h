#pragma once

#include <cstdint>

#include "rng.h"

namespace bf {

// The renovation mini-games. Like the well's winch, none of them can be failed: a slip costs a moment
// and a star, and so some of the material. Each takes about half a minute.
//   Roof:  nail shingles in time with the rain: press on the beat.
//   Fence: fit the planks: press while the sliding plank lies over the gap.
//   Barn:  raise the frame: push left or right when the call comes down to the line.
//   Forge: keep the heat: hold to work the bellows, let go to cool, and stay in the band.
enum class Project : std::uint8_t { Roof = 0, Fence, Barn, Forge };
inline constexpr int kProjectCount = 4;

inline constexpr int kBeat = 54;        // roof: steps from one drop to the next
inline constexpr int kBeatHit = 40;     // the moment to strike, counted in the beat
inline constexpr int kBeatWindow = 7;   // steps to each side
inline constexpr int kNails = 30;
inline constexpr int kTrack = 1000;     // fence and forge count along this
inline constexpr int kPlankFit = 55;    // to each side of the gap
inline constexpr int kPlanks = 12;
inline constexpr int kPlankRest = 50;   // steps after a plank, fitted or not
inline constexpr int kFall = 70;        // barn: steps a call takes down to the line
inline constexpr int kHeaveWindow = 9;
inline constexpr int kHeaves = 20;
inline constexpr int kHeatBand = 130;   // forge: to each side
inline constexpr int kHeatGoal = 1800;  // steps in the band

class Renovation {
public:
    explicit Renovation(Project project = Project::Roof, std::uint64_t seed = 1);

    // steer: -1, 0 or 1; button: whether it is held down.
    void step(int steer, bool button);

    Project project() const { return project_; }
    bool done() const { return progress_ >= goal(); }
    int progress() const { return progress_; }
    int goal() const;
    int mistakes() const; // the forge also counts the time it was too hot or too cold
    int stars() const { return mistakes() <= 1 ? 3 : mistakes() <= 5 ? 2 : 1; }
    bool resting() const { return rest_ > 0; }

    // For the picture. Roof: where the beat is. Fence: the plank. Barn: how far the call has come down.
    // Forge: the heat.
    int cursor() const { return cursor_; }
    // Roof: the moment to strike. Fence: the gap. Barn: the line. Forge: the middle of the band.
    int target() const { return target_; }
    int window() const; // to each side of the target
    int side() const { return side_; } // barn: -1 left, 1 right

private:
    void next_call();
    void slip(int rest);

    Project project_;
    Rng rng_;
    int progress_ = 0;
    int slips_ = 0;
    int rest_ = 0;
    int steps_ = 0;
    int cursor_ = 0;
    int target_ = 0;
    int side_ = 1;
    int speed_ = 0;
    bool struck_ = false;   // roof: this beat has its nail
    bool was_button_ = true; // the press that opened the game does not count
    int was_steer_ = 0;
};

} // namespace bf
