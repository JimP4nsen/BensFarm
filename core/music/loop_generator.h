// Copied from DustyKeys (Source/LoopGenerator.h, VstExperiments 88b3f12), changed only where marked "GAME:". Keep it close to the
// original so that changes there can be carried over (a diff against DustyKeys shows nothing else): the same
// settings and seeds then make the same loop as in the plugin.
#pragma once

#include "theory.h"
#include "chord_import.h" // GAME: stubs, the game takes no chords from files or samples

namespace lk
{
constexpr int stepsPerBar   = 16;            // the grid is 16th notes
constexpr int maxBars       = 16;
constexpr int maxSlots      = maxBars * 2;   // a chord change every two beats at most
constexpr int maxNotes      = 3072;
constexpr int maxChordNotes = 6;
constexpr int numLanes      = 6;             // the melody, three more melody lanes, the violin and the accordion
constexpr int numMelodyLanes = 4;            // the lanes with a LaneRole: the melody and lanes 2 to 4
constexpr int violinLane    = 4;             // lanes 4 and 5 are written for an instrument, not by a role
constexpr int accordionLane = 5;
constexpr bool isInstrumentLane (int lane) noexcept { return lane >= numMelodyLanes; }

// The lanes: lane 0 is the melody, lanes 1 to 3 (Lane 2 to Lane 4 on screen) play with it, lane 4
// is the violin and lane 5 the accordion.
enum class Part { bass, chords, melody, lane2, lane3, lane4, violin, accordion };
constexpr int numParts = 8;
constexpr int partBit (Part part) noexcept { return 1 << (int) part; }
constexpr int allParts = (1 << numParts) - 1;
constexpr int chordParts = partBit (Part::chords) | partBit (Part::bass); // the left hand goes with the chords
constexpr int melodyParts = partBit (Part::melody);
constexpr int instrumentParts = partBit (Part::violin) | partBit (Part::accordion); // the lanes with a built-in instrument of their own
constexpr Part partForLane (int lane) noexcept { return (Part) ((int) Part::melody + lane); }
constexpr int laneOf (Part part) noexcept { return (int) part - (int) Part::melody; } // < 0 for the chords and the bass

// The layers of a loop that roll on their own seeds, so a locked one stays when Generate or
// Variation rolls the others. Chords: the progression and its voicings. Rhythm: when the
// chords, the bass and the melody play. Melody: the motifs' shapes and notes. Lane 2 to 4, the
// violin and the accordion: everything of that lane.
enum class Layer { chords, rhythm, melody, lane2, lane3, lane4, violin, accordion };
constexpr int numLayers = 8;
constexpr int numLoopLayers = 3;  // the layers before the lanes'
constexpr int numLayersBefore = 6; // the layers of a session from before the violin and the accordion
constexpr Layer layerForLane (int lane) noexcept { return lane == 0 ? Layer::melody : (Layer) ((int) Layer::melody + lane); }

// What a melody lane plays, measured against the melody (lane 0).
//   Response: answers the melody in turns (Every); Space silences the melody where it answers.
//   Echo:     the melody again, later by half of Every, an octave up and softer.
//   Harmony:  the melody's notes a third or a sixth under it, in the scale.
//   Counter:  a slower line in the tenor, under the chords, moving against the melody.
//   Hook:     one bar of its own on every bar, fitted to each chord, an octave over the melody.
//   Free:     a melody of its own over the same chords, an octave over the melody.
enum class LaneRole { response, echo, harmony, counter, hook, free };

// What the violin plays (its lane's "Role").
//   Long Tones: a held note a chord, the guide tones (thirds and sevenths) led by the smallest
//               step, over the melody; Density splits a change in two, Energy adds a pickup.
//   Counter:    a bowed line in quarters and halves under the melody, stepping through the
//               scale to a chord tone on each change, quiet where the melody is busy.
//   Answer:     short phrases in the melody's rests, falling onto a chord tone.
enum class ViolinStyle { longTones, counter, answer };

// What the accordion plays (its lane's "Role").
//   Held:    the chord as three or four reeds held through each change, as a bellows breathes.
//   Pulse:   the chord on the off-beats, short, like a dance band's second line.
//   Musette: the left hand's buttons: a bass note on the strong beats and the chord on the others
//            (oom-pah, oom-pah-pah in 3/4).
enum class AccordionStyle { held, pulse, musette };

struct LaneSettings
{
    bool on = false;
    LaneRole role = LaneRole::response;
    int style = 0;        // the violin's or the accordion's style (ViolinStyle, AccordionStyle); role is not read for them
    int octave = 0;       // -2..+2, from where the role plays
    int every = 1;        // the turns of a response: 0 half a bar, 1 a bar, 2 two bars
    float space = 1.0f;   // 0..1, how much of the melody a response silences in its turns
    float density = 0.5f; // 0.5 = as the role plays it; lower/higher removes/adds notes
    float energy = 0.5f;  // as the Energy knob, for this lane
};

// What the left hand plays under each chord.
enum class BassMode { root, rootFifth, shell, octaves, off };

// One chord of the loop, as voiced.
struct LoopChord
{
    ChordShape shape;
    int root = 0;      // pitch class
    int toneMask = 0;  // the tones that sound (bit = Tone)
    ShortName name {}; // "Fmaj9"
    int numNotes = 0;  // the right hand, ascending
    std::array<int, maxChordNotes> notes {};
    int numBass = 0;   // the left hand, ascending
    std::array<int, 2> bass {};
    int pin = -1;      // the hand edit that supplies this chord, if any

    bool sameAs (const LoopChord& other) const noexcept; // the same chord, voiced the same
};

enum class ChordSource { generated, midi, chart };

// A chord kept over a span of the loop, in its meter and relative to its key.
struct ChordPin
{
    int from = 0, to = 0, barSteps = stepsPerBar;
    int root = 0, toneMask = 0;
    std::array<int, numTones> tones {};
    ChordSource source = ChordSource::generated;
};

juce::String chordPinsToString (const std::vector<ChordPin>&);
std::vector<ChordPin> chordPinsFromString (const juce::String&);

struct Note
{
    float start = 0.0f;  // in 16th steps from the start of the loop, before swing
    float length = 1.0f; // in 16th steps
    float velocity = 0.6f;
    int pitch = 60;
    int channel = 1;
    int slot = 0;        // the chord it belongs to
    Part part = Part::chords;
};

// The chords and the notes of a loop. Fixed capacity, so the audio thread can copy it
// without allocating.
struct Loop
{
    int numBars = 4;
    int barSteps = stepsPerBar; // 16 in 4/4, 12 in 3/4
    int stepsPerSlot = stepsPerBar;
    int numSlots = 4;
    std::array<LoopChord, maxSlots> chords {};
    int numNotes = 0;
    std::array<Note, maxNotes> notes {}; // sorted by start

    int totalSteps() const noexcept { return numBars * barSteps; }
    int countNotes (Part part) const noexcept;
    void clear() noexcept; // as a new Loop, without a temporary one on the stack
};

struct Accompaniment
{
    int steps = 0;
    std::array<bool, 128> busy {};

    bool operator== (const Accompaniment& other) const noexcept { return steps == other.steps && busy == other.busy; }
};

// Hold the first voicing of each chord and leave the extra keys parts out of busy places.
void leaveRoom (Loop&, const Accompaniment&);

struct Style
{
    const char*              name;
    std::vector<const char*> chordBars;         // 16-char cells, see LoopGenerator.cpp
    std::vector<const char*> bassBars;
    std::vector<const char*> melodyBars;        // the melody's call
    std::vector<const char*> answerBars;        // the melody bar that ends a phrase
    std::vector<const char*> majorProgressions; // scale degrees, "2 5 1 6", see Theory.h
    std::vector<const char*> minorProgressions;
    int changes;                                // defaults for the choices and knobs
    BassMode bass;
    float richness;                             // 0 triads, 1 sevenths, 2 ninths, 3 elevenths and thirteenths
    float roll, sustain, swing, bpm;
    int scale;                                  // the scale the mood proposes (getScales()), see DustyKeysProcessor::loadPreset
    bool octaveMelody = false;                  // the melody doubled an octave up, as a pianist plays a tune in octaves
    int meter = 0;                              // the meter choice the mood is written for, 1 = 3/4 (a waltz)
    std::vector<const char*> originalMajor = {}, originalMinor = {}; // the progressions of library 0, see latestLibrary
    std::vector<const char*> library1Major = {}, library1Minor = {}; // the progressions of library 1
    std::vector<const char*> earlierChordBars = {}, earlierMelodyBars = {}, earlierAnswerBars = {}; // the cells of libraries 0 and 1
    std::vector<const char*> contours = {}; // library 2: melodic figures, see Sketches.cpp
};

// A way of playing over a style's harmony: its own comping cells (or the style's when empty),
// and offsets to the Density and Melody knobs.
struct Playing
{
    const char*              name;
    std::vector<const char*> chordBars;
    float density, melody;
    bool improvise; // every bar bends the motif, so phrases never come back the same
};

// The cells of a mood in 3/4, 12 characters a bar (the three beats), written for an oom-pah-pah
// left hand and chords on the second and third beat. The same order as getStyles().
struct WaltzCells
{
    std::vector<const char*> chordBars, bassBars, melodyBars, answerBars;
};

// Adds the progressions and melody cells of Sketches.cpp to the moods, in getStyles() order.
void addSketches (std::vector<Style>&);
void addSketches (std::vector<WaltzCells>&);

const std::vector<Style>& getStyles();
const WaltzCells& getWaltzCells (int style);
const std::vector<const char*>& getWaltzPlayingBars (int playing); // empty: the mood's own
juce::StringArray getStyleNames();
const std::vector<Playing>& getPlayings(); // the first one plays the style as written
juce::StringArray getPlayingNames();
juce::StringArray getLengthNames();   // "1 Bar" ... "16 Bars"
juce::StringArray getChangeNames();   // "Every 2 Bars", "Every Bar", "Every 2 Beats"
juce::StringArray getOctaveNames();   // "-2" ... "+2"
juce::StringArray getBassModeNames(); // "Root", "Root + 5th", "Shell", "Octaves", "Off"
juce::StringArray getChannelNames();  // "One Channel", "Split Channels"
juce::StringArray getVoicingNames();  // "Auto", "Close", "Drop 2", "Open", "Real"
juce::StringArray getMeterNames();    // "4/4", "3/4"
juce::StringArray getLaneRoleNames(); // "Response", "Echo", "Harmony", "Counter", "Hook", "Free"
juce::StringArray getEveryNames();    // "Half Bar", "Bar", "2 Bars"
juce::StringArray getViolinStyleNames();    // "Long Tones", "Counter", "Answer"
juce::StringArray getAccordionStyleNames(); // "Held", "Pulse", "Musette"
juce::StringArray getLaneStyleNames (int lane); // the roles of a melody lane, the styles of an instrument lane
juce::String getLaneName (int lane);          // "Melody", "Lane 2" ... "Lane 4", "Violin", "Accordion"
int barsForLength (int lengthChoice);
int stepsPerMeter (int meterChoice);  // 16 or 12 steps in a bar
int stepsPerChange (int changeChoice, int barSteps = stepsPerBar); // the third choice is half a bar
int channelFor (Part, bool split) noexcept; // split: chords on 1, melody on 2, bass on 3, lanes 2 to 4 on 4 to 6, violin on 7, accordion on 8

// The dice pick a progression or a cell by the length of its list, and a chord for Variation by its
// counts, so anything added would change every seed. A session keeps the library it was saved
// with: 0 is everything from before the library had a number. Library 3 draws what 2 does, but plays it
// with each mood's touch: phrases that swell and fade, instead of a random level per note.
// Library 4 keeps the progression lists and gives each mood its own phrasing and articulation.
constexpr int latestLibrary = 4;

// --- Song energy ----------------------------------------------------------------------------
// One knob over the whole loop, for playing a song live (the Perform page). 50 % (Groove) plays the
// loop as the other knobs set it; lower thins it out, higher fills it up. Five levels to step through.
constexpr int numEnergyLevels = 5;
constexpr int grooveLevel = 2;
juce::StringArray getEnergyNames(); // "Breakdown", "Low", "Groove", "High", "Peak"
float energyOfLevel (int level) noexcept;
int nearestEnergyLevel (float energy) noexcept;

struct Settings
{
    int style = 0, playing = 0, key = 5, scale = 0, octave = 0, bars = 4, changes = 1;
    int library = latestLibrary;
    int interpretation = 0; // Original, Intimate, Flowing, Full
    int meter = 0; // 0 = 4/4, 1 = 3/4: a bar of three beats uses the first 12 steps of every cell. A progression from a file stays in 4/4.
    BassMode bass = BassMode::root;
    bool splitChannels = false;

    // The right hand's shape: 0 picks the best fit of everything (as before), 1 close position, 2 drop 2,
    // 3 open (the middle voices an octave down), 4 voicings of real progressions. A style that has no
    // chord for it (a triad can't drop 2) falls back to 0 for that chord.
    int voicing = 0;
    // Rounds of a progression that repeats inside the loop voice their chords again (the same chords
    // and richness, another shape, led from the chord before), instead of copying the first round.
    bool revoice = false;

    // 0.5 = as the style intends; lower/higher removes/adds.
    float complexity = 0.5f; // triads below, 9ths, 11ths and 13ths above
    float density = 0.5f;    // chord hits
    float melody = 0.5f;     // 0 = no melody, above 50 % more notes and grace notes
    float energy = 0.5f;     // the speed of the melody and the comping: below 50 % slower and longer notes, above faster, up to 16th runs
    float roll = 0.0f;       // 0..1, spreads each chord upwards like a hand rolling it
    float sustain = 0.5f;    // 0..1, short to held; at the top the pedal holds the chord until it changes
    float humanise = 0.0f;   // 0..1, laid-back timing and uneven velocity

    // The song's energy over everything (see shapeForEnergy): 0.5 leaves the settings as they are.
    float songEnergy = 0.5f;

    // Where a song puts the tune (see SongPlace): octaves up, and doubled an octave above.
    int tuneOctave = 0;
    bool doubleTune = false;
    float loudness = 1.0f; // how hard the whole section is played
    bool ringOut = false; // only the first bar is struck, and it rings to the end of the loop

    // The melody lanes. lanes[0] is the melody itself, set by the knobs above; its entry is not read.
    std::array<LaneSettings, numLanes> lanes {};

    // A seed per layer, and the number of variation passes applied on top of it. With the same
    // seed and count for every layer, a loop is what one seed made before layers had their own.
    std::array<int, numLayers> seeds { 1, 1, 1, 1, 1, 1, 1, 1 };
    std::array<int, numLayers> variations {};
    std::vector<ChordPin> chordPins;

    int seedOf (Layer layer) const noexcept      { return seeds[(size_t) layer]; }
    int variationOf (Layer layer) const noexcept { return variations[(size_t) layer]; }
    void setSeed (int seed, int variation = 0) noexcept { seeds.fill (seed); variations.fill (variation); }
};

// The settings as the song's energy plays them. Below Groove the lanes drop out one by one (lane 4,
// lane 3, the violin, lane 2, the accordion), the melody and the comping thin out and slow down, the
// chords are held longer; the melody and the left hand stay, in long notes. Above it the comping,
// the melody and the lanes get denser and faster. Lanes that are off stay off.
// Called by generate; songEnergy 0.5 returns the settings unchanged.
Settings shapeForEnergy (const Settings&);

struct ImportedProgression; // see ChordImport.h

// Deterministic: the same settings always give the same loop. Changing the key moves it;
// changing a knob changes it a little. With a progression from a MIDI file, its notes are the
// right hand, moved to the key, and its bars and chord changes replace Length and Changes; the
// left hand and the melody follow its chords. With a chart (the chords of a sample) instead,
// its chords replace the style's progression, moved from the chart's key to Key, and are voiced
// and played in the mood and playing style; its bars and chord changes replace Length and Changes.
// Lanes that are off leave the loop as it was without them.
Loop generate (const Settings&, const ImportedProgression* own = nullptr, const analysis::ChordChart* chart = nullptr);

// The same loop, written into one the caller holds. A Loop is about 90 KB: a processor generates
// into its member, so a host's thread with a small stack never holds a copy.
void generate (Loop& into, const Settings&, const ImportedProgression* own = nullptr, const analysis::ChordChart* chart = nullptr);

// The chords of the progression after the variations, before voicing, and each one's length in
// halves of a chord change (2 a whole change, 1 half). For the tests.
std::vector<ChordShape> generateProgression (const Settings&, std::vector<int>* halves = nullptr);

// The progressions a mood draws from in a library (see latestLibrary), for a scale with a minor or a
// major first chord. SoulChords plays them too.
const std::vector<const char*>& getProgressions (const Style&, bool minorTonic, int library);

// Variation on a progression's tokens: passes 1 to variations each swap a chord now and then for one
// that real progressions play between its neighbours, by how often they do. The first chord and the
// tonic stay, every chord keeps its length ("/2"). Deterministic for a seed.
void varyProgression (juce::StringArray& tokens, juce::int64 seed, int variations, const Scale&, int library);
}
