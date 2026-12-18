#pragma once

#include "juce_shim.h"
#include <array>
#include <vector>

namespace lk
{
constexpr int numDegrees = 7;

int mod12 (int value) noexcept;

// --- Scales -----------------------------------------------------------------------
struct Scale
{
    const char* name;
    std::array<int, numDegrees> steps; // semitones above the key
    int melodyDegrees;                 // bit per degree the melody may use: all seven, or five in a pentatonic
    int parentMajor;                   // semitones from the key to the major scale with the same notes: its key signature
    const char* colours;               // the mode's own chords, see getScales
};

// Major, Minor, the other church modes, harmonic and melodic minor, and two pentatonics. The
// chords come from major or minor (see harmonyScale); a mode only swaps its characteristic
// chords. The pentatonics keep the melody to five notes.
const std::vector<Scale>& getScales();
juce::StringArray getScaleNames();
const Scale& getScale (int index);

// True if the scale's first chord has a minor third: the styles have progressions for each.
bool hasMinorTonic (const Scale&) noexcept;

// The scale the progressions are written in: Major for a major first chord, else Minor.
const Scale& harmonyScale (const Scale&) noexcept;

// True if the key and scale are written with flats (F major, D minor, G Dorian), else sharps.
bool usesFlats (const Scale&, int key) noexcept;
juce::String getPitchName (int pitchClass, bool flats); // "Bb" or "A#"

// --- Chords -----------------------------------------------------------------------
// The tones of a chord by function. Each is a number of semitones above the root, upwards
// (the 9th is 14 or so), or -1 when the chord leaves it out: a 7th a triad doesn't have, or an
// avoid note, like the b9 on a iii or the natural 11 over a major third.
enum Tone { rootTone, third, fifth, seventh, ninth, eleventh, thirteenth, numTones };

struct ChordShape
{
    int degree = 0;     // 0..6
    int accidental = 0; // -1 flat, +1 sharp: the root moved off the scale
    int root = 0;       // semitones above the key, 0..11
    std::array<int, numTones> tones { 0, 4, 7, 11, 14, -1, 21 };
    bool borrowed = false; // its own quality, not the scale's: some of its notes are outside the scale
};

// The chord the scale builds on a degree, in stacked thirds, without avoid notes.
ChordShape diatonicChord (const Scale&, int degree);

// Reads a progression token. "1" to "7" is a degree of the harmony scale (major or minor), "b"
// or "#" in front moves the root a semitone. The quality after it: "M" major 7, "m" minor 7,
// "d" dominant 7, "s" dominant 7 sus4, "a" dominant 7 #5, "p" a major triad with no 7th (the bVII of minor), "h" half diminished, "o" diminished;
// without one, the harmony scale's own chord. "4m" is the minor iv in a major key, "b7d" the
// bVII7. The scale's colours swap a token first ("4m" becomes "4d" in Dorian). The 9th, 11th and
// 13th come from the scale: the V7 of minor gets a b9 and a b13. A chord with notes outside
// the scale itself is borrowed.
bool parseChordToken (const juce::String& token, const Scale&, ChordShape& result);

// The chord a heard triad makes in a scale, its root a number of semitones above the key: the
// scale's own chord on that degree when it has the triad's quality, else a minor 7 or a major 7
// (a dominant 7 on V, and a plain triad on the bVII of minor). The tensions come from the scale.
// No colours are swapped: the triad is what a sample plays.
ChordShape chordForTriad (int rootAboveKey, bool minor, const Scale&);

// The same for a heard chord with more than a triad: its third, fifth and seventh as heard (a
// bit per semitone above the root, see analysis::shapes), the tensions from the scale. A plain
// major or minor triad gives chordForTriad's chord.
ChordShape chordForShape (int rootAboveKey, int shape, const Scale&);

// A bit mask of the tones that sound (bit = Tone). Names count only those.
juce::String getChordName (int rootPitchClass, const ChordShape&, int toneMask, bool flats = false); // "Fmaj9", "Dm11", "Bbmaj7"
juce::String getDegreeName (const ChordShape&);                                  // "IV", "ii", "bVII", "vii°"

constexpr int nameLength = 16;
using ShortName = std::array<char, nameLength>; // fixed size, so loops copy without allocating

void setName (ShortName&, const juce::String&);
juce::String toString (const ShortName&);
}
