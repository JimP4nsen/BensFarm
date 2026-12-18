// Copied from DustyKeys (Source/MoodPerformance.h, VstExperiments 88b3f12), changed only where marked "GAME:". Keep it close to the
// original so that changes there can be carried over (a diff against DustyKeys shows nothing else): the same
// settings and seeds then make the same loop as in the plugin.
#pragma once

#include "loop_generator.h"

namespace lk
{
enum class MoodFeel { lofi, jazz, dance, lyrical, ostinato, cinematic, clockwork };
enum class Gesture { none, commonTone, octave, pickup, openFifth };

struct MoodPerformance
{
    MoodFeel feel;
    const char* phrase; // A, varied A, B answer, varied B, C, or a rest
    float melodyDelay, chordDelay, chordGate, grace;
    Gesture gesture;
};

inline const MoodPerformance& moodPerformance (int mood)
{
    using F = MoodFeel;
    using G = Gesture;
    static constexpr MoodPerformance performances[] {
        { F::lofi,      "AaABAAcb", 0.08f, 0.07f, 0.96f, 0.02f, G::none },       // Study Session
        { F::lofi,      "A-aBAacB", 0.13f, 0.05f, 1.00f, 0.02f, G::commonTone }, // Rainy Window
        { F::jazz,      "ABa-cBb-", 0.19f, 0.09f, 0.91f, 0.20f, G::pickup },     // Dusty Jazz
        { F::lofi,      "AaABAcAB", 0.09f, 0.04f, 0.95f, 0.08f, G::pickup },     // Sunday Morning
        { F::lofi,      "A-Aba-CB", 0.14f, 0.07f, 1.00f, 0.04f, G::commonTone }, // Late Night
        { F::lofi,      "AAABAaAb", 0.12f, 0.10f, 0.82f, 0.05f, G::octave },     // Tape Bounce
        { F::lyrical,   "AaBcAaCB", 0.06f, 0.02f, 0.90f, 0.20f, G::pickup },     // Montmartre
        { F::dance,     "AAABAA-B", 0.00f, 0.00f, 0.83f, 0.00f, G::none },       // House Piano
        { F::dance,     "AAAaAacB", 0.04f, 0.01f, 1.00f, 0.03f, G::commonTone }, // Deep House
        { F::dance,     "AaABAA-b", 0.04f, 0.03f, 0.72f, 0.02f, G::none },       // Garage Stabs
        { F::dance,     "AAABAA-B", 0.00f, 0.00f, 0.92f, 0.00f, G::octave },     // Piano House
        { F::ostinato,  "AAAaAACB", 0.00f, 0.00f, 0.89f, 0.00f, G::octave },     // Melodic Techno
        { F::dance,     "AAABAA-B", 0.00f, 0.00f, 0.70f, 0.00f, G::none },       // Chicago Stabs
        { F::dance,     "AaABAcBb", 0.05f, 0.02f, 0.96f, 0.09f, G::pickup },     // Soulful House
        { F::dance,     "AAaBAACB", 0.00f, 0.00f, 0.70f, 0.00f, G::none },       // Disco House
        { F::dance,     "AAAAAaAB", 0.00f, 0.00f, 0.78f, 0.00f, G::none },       // Organ House
        { F::dance,     "AAaBAaAB", 0.02f, 0.00f, 0.88f, 0.00f, G::none },       // Afro House
        { F::dance,     "A-A-AA-B", 0.00f, 0.00f, 0.58f, 0.00f, G::none },       // Tech Stabs
        { F::dance,     "A-aBAACb", 0.03f, 0.01f, 0.95f, 0.04f, G::none },       // Amapiano
        { F::lyrical,   "AaABAcBb", 0.08f, 0.02f, 1.00f, 0.06f, G::pickup },     // Pop Ballad
        { F::cinematic, "AaACCBb-", 0.11f, 0.02f, 1.00f, 0.03f, G::openFifth },  // Cinematic
        { F::lyrical,   "AaBcABCB", 0.04f, 0.00f, 0.82f, 0.19f, G::pickup },     // Carousel Waltz
        { F::ostinato,  "AAAaABCB", 0.07f, 0.01f, 0.96f, 0.08f, G::pickup },     // Ritournelle
        { F::lyrical,   "A-aBA-CB", 0.14f, 0.04f, 1.00f, 0.01f, G::openFifth },  // Breton Coast
        { F::clockwork, "AAABAAaB", 0.00f, 0.00f, 0.67f, 0.00f, G::none },       // Toy Piano
        { F::lyrical,   "AaABAcAB", 0.09f, 0.01f, 1.00f, 0.05f, G::commonTone }, // Late Summer
        { F::ostinato,  "AAAaAAaB", 0.09f, 0.00f, 1.00f, 0.03f, G::commonTone }, // Rolling Tide
        { F::ostinato,  "AAAaAAAB", 0.07f, 0.00f, 1.00f, 0.01f, G::commonTone }, // White Room
        { F::ostinato,  "AAaBAACB", 0.08f, 0.00f, 1.00f, 0.03f, G::none },       // Open Window
        { F::cinematic, "AaACCBcB", 0.05f, 0.00f, 0.93f, 0.04f, G::octave },     // Rising Light
        { F::ostinato,  "AAAaABCB", 0.07f, 0.00f, 1.00f, 0.05f, G::none },       // Long Journey
        { F::jazz,      "ABaBAcBb", 0.08f, 0.04f, 0.94f, 0.17f, G::pickup },     // Gospel
        { F::jazz,      "AaABaBCB", 0.05f, 0.01f, 0.82f, 0.08f, G::none },       // Bossa Nova
        { F::jazz,      "ABa-AcBb", 0.18f, 0.08f, 1.00f, 0.16f, G::pickup },     // Jazz Ballad
        { F::lofi,      "AA-aAC-B", 0.07f, 0.03f, 0.86f, 0.01f, G::octave },     // Dark Keys
        { F::lofi,      "AAa-AAAB", 0.16f, 0.11f, 0.66f, 0.04f, G::none },       // Boom Bap
        { F::lyrical,   "ACBbACcB", 0.20f, 0.02f, 1.00f, 0.13f, G::pickup },     // Nocturne
        { F::jazz,      "ABa-ACBb", 0.14f, 0.07f, 0.89f, 0.17f, G::pickup },     // Soul Blues
        { F::dance,     "A-A-AA-B", 0.03f, 0.01f, 0.60f, 0.00f, G::none },       // Dub Skank
        { F::lyrical,   "A--BA-CB", 0.17f, 0.04f, 1.00f, 0.02f, G::openFifth },  // Slow Air
    };
    const auto count = (int) (sizeof (performances) / sizeof (performances[0]));
    jassert (count == (int) getStyles().size());
    return performances[juce::jlimit (0, count - 1, mood)];
}

inline juce::StringArray getInterpretationNames()
{
    return { "Original", "Intimate", "Flowing", "Full" };
}
}
