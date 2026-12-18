#pragma once

// GAME: stand-ins for DustyKeys' ChordImport.h and AudioAnalysis/ChordChart.h. DustyKeys can take the chords
// of a MIDI file or of a sample; the game never does (generate() gets no file and no chart), so these
// types only have to let the copied generator compile. They always come out empty.

#include <array>
#include <vector>

#include "theory.h"

namespace lk
{
struct ImportedNote
{
    float start = 0.0f;
    float length = 1.0f;
    int pitch = 60;
    float velocity = 0.6f;
};

struct ImportedProgression
{
    int numBars = 0;
    int stepsPerChange = 16;
    int keyRoot = 0;
    int barSteps = 16;
    std::vector<ImportedNote> notes;

    bool isEmpty() const noexcept { return notes.empty(); }
};

struct HeardChord
{
    int root = -1;
    std::array<int, numTones> tones { 0, 4, 7, -1, -1, -1, -1 };
    int toneMask = 0;
};

inline HeardChord recogniseChord (const std::array<float, 12>&, int) { return {}; }
}

namespace analysis
{
struct ChordChart
{
    static constexpr int maxBars = 16;
    static constexpr int maxSlots = maxBars * 2;

    int numBars = 0;
    int stepsPerSlot = 16;
    int key = -1;
    int numSlots = 0;
    std::array<int, maxSlots> chords {};
    std::array<int, maxSlots> shapes {};

    bool isEmpty() const noexcept { return numSlots == 0; }
};

inline int keyRoot (int) { return 0; }
inline int triadShape (int) { return 0; }
}
