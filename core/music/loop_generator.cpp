// Copied from DustyKeys (Source/LoopGenerator.cpp, VstExperiments 88b3f12), changed only where marked "GAME:". Keep it close to the
// original so that changes there can be carried over (a diff against DustyKeys shows nothing else): the same
// settings and seeds then make the same loop as in the plugin.
#include "loop_generator.h"
#include "chord_import.h"
#include "mood_performance.h"

namespace lk
{
/*  Cells: one character per 16th note, 16 per bar.

    Chords (the right hand):
        x a hit of the whole chord      X accented hit        g ghost hit (soft)
        n push: the next chord, played early just before it changes
        1 ... 6 one note of the chord, counted from the bottom; above the chord's size it
                goes on an octave up, so "1-3-5-3-" is an arpeggio whatever the chord
        - hold the previous hit         . rest

    Bass (the left hand):
        x the root (and the second note of Root + 5th, Shell or Octaves)
        f the fifth alone     o the root an octave up     n the next chord's root, early
        - hold      . rest
        A chord change without a bass hit gets one, so every chord has its root.

    Melody (its rhythm; the notes come from the motif, see makeMelody):
        x a note      X a long, important note: always a chord tone      g a soft passing note
        - hold      . rest

    Progressions are chords, one per chord change: a degree of the major scale (in the major
    list) or of the natural minor scale (in the minor list), and its quality: M major 7, m minor
    7, d dominant 7, s dominant 7 sus4, a dominant 7 #5, p major triad (add9 with Complexity), h half
    diminished. "2m 5d 1M 6d" is ii7
    V7 Imaj7 VI7. "b" in front lowers the root: "b7d" is the bVII7. "/2" after a chord makes it
    half a change long: "3m 2m/2 5d/2 1M" plays ii and V in one bar when the chord changes every
    bar. Every chord names its quality, so a mode can't turn it into something else; a mode only
    swaps its own colour chords (see getScales). The 9ths and 13ths come from the scale.

    The progressions are taken from real lo-fi, neo-soul, R&B and gospel progressions. In minor
    they live on i m7, iv m7, v m7, bVImaj7 and bIIImaj7: the falling bVI-v-iv line, i-iv, i-v.
    The V comes as a V7#5 right before i, or as a sus; next to i sit the bIImaj7, the Dorian
    IV7 and ii7. In major: ii-V-I with its turnarounds, the falling IV-iii-ii-I, the sus V, and
    the borrowed iv, bIIImaj7, bVImaj7, bVIImaj7 and bIImaj7.

    A style has progressions for scales with a major and with a minor first chord. The
    progression repeats until the loop ends.
*/
const std::vector<Style>& getStyles()
{
    // Changes: 0 every 2 bars, 1 every bar, 2 every 2 beats.
    static const std::vector<Style> styles = []
    {
    constexpr int major = 0, minor = 1, dorian = 2, mixolydian = 3, lydian = 4, harmonicMinor = 6, minorPentatonic = 9; // the scale a mood proposes, as in getScales()
    std::vector<Style> list {
        { "Study Session",
          { "x-------x-----g-", "x-----x-------x-", "x--g----x-------" },
          { "x-----------x---", "x-------x--x----" },
          { "x--x--x---------", "..x-x-x-x-------", "x---x-x-....x-x-" },
          { "x-x-x---X-------", "..x-x-x-X-------" },
          { "4M 2m 5s 1M", "2m 5s 3m 6d", "1M 6m 2m 5d", "3m 2m/2 5d/2 1M 7d", "4M 3m 2m 1M", "6m 2s 3s 1M", "1M 2m 4M 1M",
            "2m 5d 1M 1M", "4M 5s 3m 6m" },
          { "1m 4m 5a 1m", "6M 5m 4m 1m", "1m 4m 6M 5m", "1m 7p 4m 3M", "1m 6M 3M 7p", "4m 5m 6M 1m", "1m 7p 4m 5m",
            "1m 4m 1m 5m" },
          1, BassMode::root, 1.8f, 0.25f, 0.6f, 0.45f, 82.0f, major },

        { "Rainy Window",
          { "1--3--2--4--3-2-", "1-3-5-3-1-3-5-3-", "x-------2-3-4-3-" },
          { "x---------------", "x-------o-------" },
          { "x-------x---x---", "....x---x-x-----", "x-----x-x-------" },
          { "x---x---X-------", "x-x-x---X-------" },
          { "4M 1M 6m 3m", "6m 3m 4M 1M", "4M 6m 1M 5s", "6m b6M b7M 1M", "4M 5s 3m 6m", "1M 3m 4M 4m", "3m 1M 2m 1M" },
          { "1m 5m 6M 5m", "1m 7p 6M 5m", "6M 5m 4m 1m", "1m 6M 7p 4m", "4m 6M 1m 5m", "1m/2 5m/2 6M/2 5m/2 1m 4m",
            "1m 3M 1m 3M", "4m 1m 7p 6M" },
          1, BassMode::root, 2.0f, 0.0f, 0.95f, 0.15f, 72.0f, minor },

        { "Dusty Jazz",
          { "x-----x-x-----x-", "..x-..x-..x-..x-", "x--x----x--x----", "g-x...x.g-x...x." },
          { "x-------x-------", "x---f---x---f---", "x-------x-----n-" },
          { "x.x.x-x...x-x---", ".xx-x.x-x-------", "x-x-x-x-x-.-x---" },
          { "x-x-x.x-X-------", ".x.xx-x-X-------" },
          { "2m 5d 1M 6d", "2m 5s 1M b7d/2 6d/2", "3m 2m/2 5d/2 1M 7d", "2m b2d 1M 4m/2 b3d/2", "4M 2m b2M 1M",
            "1M 4m b3M 2m/2 b2M/2", "b3M 2m b2M 1M" },
          { "4m 5a 1m 1m", "3M 2m b2m 1m", "6M 5m b2d 1m", "1m 4d 7s 3M", "2h 5a 1m 1m", "6M 5m 4m 5a",
            "2h 5d 1m 6M 4m b2d 1m 1m" },
          2, BassMode::shell, 2.6f, 0.1f, 0.45f, 0.6f, 88.0f, major },

        { "Sunday Morning",
          { "x-----x---x-----", "x-----x-----x---", "x-------g-x-----" },
          { "x-------f-------", "x-----f-x-------" },
          { "x-x-x---x-x-----", "x---x-x-x-------", "..x-x-x---x-x---" },
          { "x-x-x-x-X-------", "x---x-x-X-------" },
          { "1M 4M 1M 4M", "1M 5m 4M b7d", "2m 3m 4M 5s", "1M 3d 4M 4m", "1s b7s 5s 1M", "1M 6m 4M 5s", "4M 5s 1M 1M", "1M 3m 4M 5s" },
          { "1s 1m 7s 5a", "1m 4d 6M 5s/2 5d/2", "1m 4d 1m 4d", "3M 1m b2M 6M", "6M 5s 1m 2m", "1m 7p 4d 1m", "1m 3M 4m 7p" },
          1, BassMode::rootFifth, 1.3f, 0.3f, 0.65f, 0.3f, 86.0f, major },

        { "Late Night",
          { "x---------------", "x-----------x---", "x-------x-------" },
          { "x---------------", "x-----------x---" },
          { "....x---x-x-----", "x-------....x-x-", "..x-----x-------" },
          { "x---x---X-------", "....x-x-X-------" },
          { "4M 1M", "1M 4M", "2m 5s", "3m 2m", "1M b3M", "b2M 1M" },
          { "1m 4m", "1m 5m", "1m b2M", "1m 6M", "1m 3M", "1m 7p" },
          0, BassMode::octaves, 2.8f, 0.2f, 0.9f, 0.2f, 68.0f, dorian },

        { "Tape Bounce",
          { "x..x..x...x..x..", "x..x....x..x..x.", "X..g..x...x.g..." },
          { "x..x......x.....", "x.......x..x...." },
          { "x.x.x...x.x.x...", "x..x..x...x.x...", ".x.x.x..x-......" },
          { "x.x.x.x.X---....", "x..x..x.X---...." },
          { "2m 5d 1M 6m", "4M 1M 6m 3m", "1M 6m 4M 5s", "4M 2m 1M 5s", "3m 4M 5s 6m", "1M 5m 4M b7d", "2m 1M 6m 1M" },
          { "1m 6M 3M 7p", "1m 7p 6M 5m", "1m 4m 1m 5m", "6M 4m 1m 7p", "1m 5m 6M 5m", "4m 6M 1m 7p", "1m 7p 1m 4m", "1m 3M 6M 5m" },
          1, BassMode::root, 1.6f, 0.05f, 0.3f, 0.55f, 90.0f, minorPentatonic },

        // A Parisian piano waltz feel in 4/4: plain triads, the chord rolled out in straight 8ths
        // and 16ths, a simple tune doubled in octaves, no swing, the pedal half down.
        { "Montmartre",
          { "1-3-4-3-2-3-4-3-", "1323132313231323", "1-2-3-4-3-2-3-4-" },
          { "x---------------", "x-------x-------" },
          { "x-x-x-x-x---x---", "x---x-x-x---x---", "x-x-x---x-x-x---" },
          { "x-x-x-x-X-------", "x---x---X-------" },
          { "1M 5p 6m 3m", "4M 1M 5p 6m", "1M 6m 4M 5p", "1M 3m 4M 5p", "6m 4M 1M 5p" },
          { "1m 3M 5m 7p", "1m 6M 3M 7p", "1m 5m 6M 3M", "1m 7p 6M 5m", "1m 4m 3M 7p", "1m 3M 4m 5m" },
          1, BassMode::octaves, 0.2f, 0.0f, 0.85f, 0.0f, 96.0f, minor, true },

        // Dance floor moods, after the lo-fi ones because a session stores the mood by index. Straight
        // or lightly swung, brighter and faster; the chords are stabs on the off-beat pushes.
        // House piano: the stab pattern of the classic piano house records, seventh chords at most,
        // the left hand on the root, no roll and short notes.
        { "House Piano",
          { "x--x--x---x--x--", "x--x--x---x-x---", "..x-..x-..x-..x-", "x--g--x---x--x--" },
          { "x-----x-x-----x-", "x--x--x-x--x--x-", "x-------x--x----" },
          { "x--x--x---x-x---", "..x-x-..x-x-x---", "x-x---x-x-x-----" },
          { "x-x---x-X-------", "x--x--x-X-------" },
          { "2m 5d 1M 1M", "1M 6m 2m 5d", "4M 5d 3m 6m", "2m 5s 1M 6m", "1M 4M 1M 5d", "4M 3m 2m 5s" },
          { "1m 7p 6M 7p", "1m 4m 6M 5m", "6M 7p 1m 1m", "1m 6M 7p 1m", "4m 6M 1m 7p", "1m 3M 4m 5m" },
          1, BassMode::root, 1.4f, 0.0f, 0.3f, 0.1f, 124.0f, minor },

        // Deep house: ninths and elevenths, the chord held under the stabs, rolled a little.
        { "Deep House",
          { "x--x-----x--x---", "x-----x---x-----", "x--x-----x------", "x-------..x-x---" },
          { "x-----x---x-----", "x--x--x---x--x--", "x-----x-x-------" },
          { "..x---x-----x-x-", "x-----x---x-x---", "..x-x---x-------" },
          { "x---x---X-------", "..x-x-x-X-------" },
          { "2m 5s 1M 6m", "1M 3m 4M 5s", "4M 3m 2m 1M", "2m 5d 3m 6m", "1M 6m 4M 5s", "3m 4M 2m 5s" },
          { "1m 4m 1m 5m", "1m 6M 4m 5m", "4m 1m 6M 5m", "1m 7p 6M 4m", "1m 4d 1m 4d", "6M 5m 4m 1m" },
          1, BassMode::rootFifth, 2.4f, 0.25f, 0.6f, 0.15f, 122.0f, dorian },

        // UK garage: shuffled 2-step stabs, a hard swing.
        { "Garage Stabs",
          { "x--x----x--x-x--", "..x-..x-..x-x---", "x--x--x-----x-x-", "x-----x-..x--x--" },
          { "x-----x---x-----", "x--x----x-----x-", "x-------x--x-x--" },
          { "x--x-x----x-x---", "..x--x--x-x-----", "x-x--x--x---x---" },
          { "x--x--x-X-------", "x-x---x-X-------" },
          { "2m 5d 1M 6m", "1M 6m 2m 5d", "4M 5s 1M 3m", "6m 2m 5s 1M", "1M 3m 4M 5s", "2m 5d 3m 6m" },
          { "1m 6M 3M 7p", "1m 4m 5a 1m", "6M 5m 4m 1m", "1m 7p 6M 5m", "4m 5m 1m 1m", "1m 3M 6M 7p" },
          1, BassMode::root, 2.0f, 0.0f, 0.35f, 0.5f, 132.0f, minor },

        // 90s piano house: big triads and sevenths, a simple hook doubled in octaves, gospel turnarounds.
        { "Piano House",
          { "X--g--x---x-x---", "x--x--x-x--x--x-", "x---x--x--x-x---", "X--x--x---x--x-x" },
          { "x-----x-x-----x-", "x-------x--x-x--", "x--x--x---x--x--" },
          { "x-x-x-x-x---x-x-", "x--x--x---x-x---", "x-x---x-x-x-x---" },
          { "x-x-x-x-X-------", "x--x--x-X-------" },
          { "1M 5p 6m 4M", "4M 5p 1M 6m", "1M 4M 5p 4M", "6m 4M 1M 5p", "1M 6m 4M 5d", "2m 5d 1M 4M" },
          { "1m 7p 6M 7p", "1m 6M 7p 1m", "6M 7p 1m 1m", "1m 4m 5m 1m", "1m 3M 7p 6M", "4m 5m 6M 5m" },
          1, BassMode::octaves, 0.8f, 0.05f, 0.5f, 0.05f, 126.0f, major, true },

        // Melodic techno and trance: pulsing chords under a running tune, long minor progressions. Play
        // it Arpeggiated for the broken chord.
        { "Melodic Techno",
          { "x-g-x-g-x-g-x-g-", "x-x-g-x-x-x-g-x-", "x---x---x---x---", "x-g-x-gxx-g-x-g-" },
          { "..x...x...x...x.", "x-x-x-x-x-x-x-x-", "x--x--x-x--x--x-" },
          { "x---x---x-x-----", "x-----x-x---x-x-", "..x-x-x---x-----" },
          { "x---x---X-------", "x-x-x---X-------" },
          { "1M 5p 6m 4M", "6m 4M 1M 5p", "4M 5p 6m 1M", "1M 3m 4M 5p", "6m 5p 4M 1M", "2m 4M 1M 5p" },
          { "1m 6M 3M 7p", "1m 7p 6M 5m", "6M 7p 1m 1m", "1m 4m 6M 7p", "1m 3M 7p 6M", "4m 6M 1m 5m", "1m 1m 6M 7p" },
          1, BassMode::root, 1.2f, 0.0f, 0.4f, 0.0f, 128.0f, minor },

        // House moods whose chords are the rhythm: every comping bar is a groove of its own, written
        // against a four-on-the-floor kick, and most push the next chord in ahead of the bar ("n").
        // Chicago: short seventh stabs on the dotted figure, the left hand answering between them.
        { "Chicago Stabs",
          { "x..x..x..x..x.x.", "..x..x.x..x..xn.", "x.x..x.x..x.x..x", "X..x..x.g.x..x.g", "x..x.x..x..x.xn." },
          { "x.....x...x.....", "x..x..x...x..x..", "x.......x.....n." },
          { "x..x..x...x.x...", "..x.x...x..x....", "x.x...x.x......." },
          { "x..x..x.X-------", "x.x.x...X-------" },
          { "1M 4M 1M 5d", "2m 5d 1M 6m", "4M 5d 6m 6m", "1M 6m 4M 5s", "2m 3m 4M 5s", "6m 4M 1M 5p" },
          { "1m 4m 1m 5m", "1m 7p 6M 5m", "1m 3M 4m 6M", "4m 5m 1m 1m", "1m 6M 4m 7p", "6M 7p 1m 5m" },
          1, BassMode::root, 1.6f, 0.0f, 0.15f, 0.1f, 124.0f, minor },

        // Soulful house: gospel ninths held under the groove, struck again off the beat, the next
        // chord always a 16th or an 8th early.
        { "Soulful House",
          { "x-----x--x----n-", "x--x-----x--x.n-", "x-----g-x--x--n-", "..x--x--x-----n-", "x--x--x-----x-n-" },
          { "x-----x-x-----x-", "x--x--x---x-..n-", "x-------x--x--x-" },
          { "..x-x-x---x-x---", "x---x-x-x-------", "....x-x-x-x---x-" },
          { "x-x-x---X-------", "..x-x-x-X-------" },
          { "2m 5s 1M 6m", "4M 5s 3m 6m", "1M 3m 4M 5s", "2m 3m 4M 5s", "4M 3m 2m 5s", "6m 2m 5s 1M", "1M 6m 2m 5d" },
          { "1m 4m 7p 3M", "4m 5m 1m 1m", "1m 6M 7p 5m", "1m 4d 6M 5m", "4m 7p 3M 6M", "6M 5m 4m 5a", "1m 3M 4m 5m" },
          1, BassMode::rootFifth, 2.3f, 0.1f, 0.5f, 0.2f, 122.0f, dorian },

        // Disco house: chords chopped into 16ths like a rhythm guitar, the left hand jumping octaves.
        { "Disco House",
          { "x.xx.x.xx.xx.x.x", "x..x.xx..x.x.xx.", "..xx..xx..xx..xx", "x.x..xx.x.x..xx.", "X.gx.xg.X.gx.xg." },
          { "x.o.x.o.x.o.x.o.", "x..ox..ox..ox.o.", "x.o.x.o.x.oox.o." },
          { "x.x.x...x.x.....", "..x.x.x...x.x...", "x...x.x.x.x....." },
          { "x.x.x.x.X-------", "x..x..x.X-------" },
          { "4M 3m 2m 1M", "2m 3m 4M 5s", "4M 5s 6m 3m", "1M 6m 2m 5s", "4M 1M 2m 6m", "2m 5s 1M 4M" },
          { "1m 7p 6M 5m", "6M 7p 1m 1m", "4m 5m 6M 7p", "1m 3M 4m 5m", "6M 5m 4m 5m", "1m 4m 6M 7p" },
          1, BassMode::root, 2.0f, 0.0f, 0.2f, 0.0f, 124.0f, major },

        // Organ house: plain chords bouncing on the upbeats, the left hand on the beat between them.
        { "Organ House",
          { "..x...x...x...x.", "..x..x....x..x..", "..x...x..x..x.n.", "x.x...x...x..x..", "..x..x..x.x...x." },
          { "x..x..x...x.x...", "x.....x..x..x...", "x..x....x..x..o." },
          { "x-..x-..x-x-....", "..x-..x-x---x-..", "x-x-..x-..x-x-.." },
          { "x-..x-x-X-------", "..x-x-..X-------" },
          { "1M 4M 5p 4M", "1M 5p 6m 4M", "4M 5p 1M 1M", "6m 4M 1M 5p", "1M 2m 4M 5p", "4M 1M 5p 6m" },
          { "1m 7p 6M 7p", "1m 4m 5m 4m", "1m 3M 7p 4m", "6M 7p 1m 7p", "1m 5m 6M 7p", "4m 1m 7p 1m" },
          1, BassMode::root, 1.0f, 0.0f, 0.25f, 0.15f, 126.0f, minor },

        // Afro house: the tresillo, three and three and two, the chord held from hit to hit.
        { "Afro House",
          { "x--x--x-x--x--x-", "x--x--x---x--x--", "..x--x--x--x--x-", "x-----x--x--x-n-", "x--x--x-g-x--xn-" },
          { "x--x--x-x--x--x-", "x-----x---x-----", "x--x----x--x--n-" },
          { "x--x--x---x-x---", "..x-x--x--x-----", "x-----x--x--x---" },
          { "x--x--x-X-------", "x-x--x--X-------" },
          { "1M 5p 6m 4M", "6m 4M 1M 5p", "4M 1M 5p 6m", "2m 4M 1M 5p", "1M 3m 4M 5p", "4M 5p 6m 6m" },
          { "1m 6M 7p 5m", "1m 4m 6M 7p", "6M 7p 1m 1m", "1m 5m 4m 5m", "4m 1m 6M 5m", "1m 3M 6M 7p" },
          1, BassMode::root, 2.0f, 0.0f, 0.45f, 0.05f, 120.0f, minorPentatonic },

        // Tech house: one chord for two bars, a few dry stabs placed around the kick.
        { "Tech Stabs",
          { "...x..x......x..", "x..x.....x..x...", ".x....x..x......", "..x..x..x.....x.", "x.....x..x...x.." },
          { "x.....x.......x.", "x..x......x.....", "..x...x...x...x." },
          { "...x..x...x.....", "x.....x..x......", "..x..x......x.x." },
          { "x..x..x.X---....", "...x..x.X---...." },
          { "1M 4M", "2m 5s", "6m 4M", "1M 2m", "4M 5s", "1M b7M" },
          { "1m 7p", "1m 4m", "1m 6M", "1m 5m", "1m b2M", "1m 3M" },
          0, BassMode::root, 1.8f, 0.0f, 0.1f, 0.1f, 126.0f, minor },

        // Amapiano: jazzy ninths struck in the 3-3-2 of the log drum and held, the next chord pushed in
        // early; the left hand stays sparse, since the log drum is the bass. Straight, around 113. New
        // moods go at the end: sessions, SoulChords, Orbit and Terrarium find the others by their place.
        { "Amapiano",
          { "x--x--x---x--x--", "..x--x--x-----n-", "x-----x--x--x---" },
          { "x---------------", "x-------..x-----", "x-----x---------" },
          { "..x-x--x--x-----", "x--x--x---x-x---" },
          { "x--x--x-X-------" },
          { "4M 3m 6m 6m", "2m 5s 1M 6m", "1M 3m 4M 4M", "4M 5s 3m 6m", "6m 2m 5s 1M", "2m 3m 4M 4M" },
          { "1m 4m", "1m 4m 6M 5m", "1m 6M 3M 7p", "4m 5m 1m 1m", "1m 4d 1m 4d", "6M 7p 1m 1m" },
          1, BassMode::root, 2.6f, 0.15f, 0.6f, 0.0f, 113.0f, major },

        // Pop ballad: the four-chord loops of real pop songs (vi-IV-I-V and its turns, i-bVI-bIII-bVII in
        // minor), block chords held for the bar, struck again on the dotted figure or pushed ahead of the
        // beat, plain triads, 90.
        { "Pop Ballad",
          { "x---------------", "x-------x-------", "x-----------x---", "x-----x---------", "x---x---....x---", "x---x---x-x---x-" },
          { "x---------------", "x-------x-------", "x-----x---------" },
          { "x-x-x---x-x-x---", "..x-x-x-x---x---", "x---x-x-x-x-----" },
          { "x-x-x---X-------" },
          { "6m 4M 1M 5p", "1M 5p 6m 4M", "1M 2m 6m 5p", "6m 4M 1M 3m", "1M 3d 4M 4M 1M 3d 4M 2m", "2m 6m 1M 5p",
            "4M 5p 3m 6m", "6m 4M 1M 5s", "6m 1M 5p 4M", "4M 1M 3m 6m", "4M 6m 1M 5p", "2m 5p 1M 6m",
            "3m/2 5p/2 6m/2 3m/2 1M/2 5p/2 2d", "1M 4M 1M 5p", "4M 6m 2d b7M", "2m 6m 4M 5p", "3m 2d 6m 5p", "4M 3d 6m 5s",
            "6m 5p 2m 4M", "6m 1M 4M 3m", "4M 1M 6m 5p 1M 4M 6m 5p", "6m 1s 4s 5p", "4M 3d 6m 4M/2 3d/2", "6m 5p 1M 3m/2 5p/2",
            "6m 2m 4M 5p", "1M 3d 6m 4M", "1M 5p 2m 4M", "4M 2m 6m 5p", "6m 1M 5p 2m", "1M 6m 4M 1M/2 5p/2",
            "4M/2 1M/2 2m/2 6m/2 4M/2 1M/2 5p", "2m 1M 6m 3d 4M 6m 3d 3d", "6m 1M 4M 1M", "6m 3m 4M 5p", "6m 4M 5p 1M/2 5p/2",
            "4M 5s 6m 5p", "6m 1M 3m 4M", "4M 6m 2m 1M", "4M 5p 6m 5p", "1M 3m 6m 4M", "3m 1M 2d 6m", "4M 1M 6m 5p",
            "6m 2m 5p 1M", "2m 4M 1M 2m", "4M 5p 3d 6m/2 5p/2", "6m/2 5p/2 2m/2 6d/2 4M/2 1M/2 5p", "2m 1M b7M 1M",
            "5p 2m 4M 1M", "6m/2 5p/2 1M 4M 5p", "6m 5p 1M 2m", "6m 5p 3m 4M", "1M 2m b7M 4s", "3m 5p 6m 4M", "4M 5p 6m 1M",
            "2m 6m 4M 1M", "4M 6m 5p 1M", "2m 1M 6m 5p", "6m 3d 4M 5p", "4M 5p 6m 1s", "4M 6m 5p 3m",
            "1M 1M 4M 3m", "1M 1M 1d 1M", "1M 1M 1d 4M", "1M 4M 1s 4M", "1M 4M 5p 5p", "1M 4M 5p 4M", "1M 4M 2m 5p",
            "1M 4M 6m 5p", "1M 5p 1M 4M", "1M 5p 4M 6m", "1M 5p 6m 5p", "1M 5p 6m 2m", "1M 5p 6m 3m 4M 1M 4M 5p",
            "1M 3m 4M 6m", "1M 3m 6m 1s", "1M 6m 1M 4M", "1M 6m 4M 5p", "1M 6m 4M 3m", "1M 6m 2m 4M", "1M 6m 2m 5p",
            "1M 5d 6d 4M", "4M 1M", "4M 1M 5p 6m", "4M 1M 2m 6m", "4M 1M 3m 4M", "4M 4M 1M 5p", "4M 6m", "4M 6m 3m 1M",
            "5p 1M 6m 5p", "5p 4M 6m 1M", "5p 6m 4M 1M", "2m 4M 5p 5p", "2m 4M 6m 5p", "2m 5p 1M 1M", "2m 5p 1M 4M",
            "3m 6m 4M 1M", "6m 4M 3m 5p", "6m 5p 4M 5p", "6m 5p 4M 5p 2m 5p 1M 1M", "1M 1M 1d 4M 4m 1M 4m 5d", "1M 3d 6m 5p",
            "1M 2d 3m 5p", "6m 4M 1M 2d", "1M 4M b7M 4M", "1M b7M 4M 5p" },
          { "1m 6M 3M 7p", "3M 7p 1m 6M", "3M 4m 1m 7p", "1m 6M 3M 5m", "4m 1m 3M 7p", "6M 7p 5m 1m", "1m 6M 3M 7s",
            "1m 3M 7p 6M", "6M 3M 5m 1m", "6M 1m 3M 7p", "4m 7p 3M 1m", "5m/2 7p/2 1m/2 5m/2 3M/2 7p/2 4d", "3M 6M 3M 7p",
            "6M 1m 4d b2M", "4m 1m 6M 7p", "5m 4d 1m 7p", "6M 5d 1m 7s", "1m 7p 4m 6M", "1m 3M 6M 5m",
            "6M 3M 1m 7p 3M 6M 1m 7p", "1m 3s 6s 7p", "1m 7p 3M 5m/2 7p/2", "1m 4m 6M 7p", "3M 5d 1m 6M", "3M 7p 4m 6M",
            "6M 4m 1m 7p", "1m 3M 7p 4m", "3M 1m 6M 3M/2 7p/2", "6M/2 3M/2 4m/2 1m/2 6M/2 3M/2 7p", "1m 3M 6M 3M",
            "1m 5m 6M 7p", "1m 6M 7p 3M/2 7p/2", "6M 7s 1m 7p", "1m 3M 5m 6M", "6M 1m 4m 3M", "6M 7p 1m 7p", "3M 5m 1m 6M",
            "5m 3M 4d 1m", "6M 3M 1m 7p", "1m 4m 7p 3M", "4m 6M 3M 4m", "6M 7p 5d 1m/2 7p/2",
            "1m/2 7p/2 4m/2 1p/2 6M/2 3M/2 7p", "4m 3M b2M 3M", "7p 4m 6M 3M", "1m/2 7p/2 3M 6M 7p", "1m 7p 3M 4m",
            "1m 7p 5m 6M", "3M 4m b2M 6s", "5m 7p 1m 6M", "6M 7p 1m 3M", "4m 1m 6M 3M", "6M 1m 7p 3M", "4m 3M 1m 7p",
            "1m 5d 6M 7p", "6M 7p 1m 3s", "6M 1m 7p 5m",
            "6M 3M 1m 5m", "6M 6M 1m 7p", "6M 7p 1m 3M 7p 6M 4m 1m", "6M 7p 5m 3M", "6M 1m 5m 5m", "6M 1m 5m 3M",
            "6M 4m 1m 5m", "6M 7p 1m 5m 6M 7p 1m 4m", "7p 4m 7p 1m", "7p 4m 5m 1m", "1m 3M 4m 6M", "1m 3M 6M 4m",
            "1m 6M 7p 7p", "1m 6M 7p 4m", "1m 6M 7p 5m", "1m 6M 4m 3M", "1m 6M 4m 5m", "1m 7p 3M 6M", "1m 7p 6M 3M",
            "1m 7p 6M 3M 4m 6M 7p 1m", "1m 7p 6M 7p", "1m 7p 6M 4m", "1m 7p 6M 7p 1m 5m 6M 7s", "1m 7p 1m 5m", "1m 4m 3M 6M",
            "1m 4m 6M 5m", "1m 4m 7p 1m", "1m 4m 5m 5m", "1m 4m 5m 4m", "1m 5m 4m 7p", "1m 6M 3M 7p 1m 1m 3M 4m",
            "1m 4s 5m 1s", "4m 3M 7p 1m", "4m 3M 5s 6M 4m 1m 3M 6M", "4m 6M 7p 1m", "4m 6M 5m 7p", "4m 1m 5m 6M",
            "4m 5m 6M 7p", "5m 6M 3M 1m", "5m 6M 5m 1m", "5m 1m 4m 7p", "5m 4m 1m 1m" },
          1, BassMode::root, 0.6f, 0.05f, 0.8f, 0.0f, 90.0f, major },

        // Cinematic piano: slow film-score harmony, a chord a bar under a broken-chord ostinato in 16ths
        // (three notes against four), the left hand in octaves, the pedal down. In minor the bVI turns
        // minor (F to Fm in A minor), the V comes suspended or augmented; in major the borrowed bIII, bVII
        // and iv; a minor key also gets the Phrygian bII and the Dorian IV. Read from real cinematic piano
        // pieces and modal progressions. The tune is doubled in octaves.
        { "Cinematic",
          { "x---------------", "1231231231231231", "1232123212321232" },
          { "x---------------", "x-------x-------", "x---x-----------" },
          { "x...x...x...x...", "x-x-x-x.x---x...", "..xx-----.xx----", ".xxx-----xxx----" },
          { "x-------------..", "...xx-----......" },
          { "1M b3M 5s 4M", "1M b3M 4M 1M", "1M b3M 4M 5p 6m b7M 1M 1M", "1M b3M", "1M 4M 1M 5s", "6m 1M 5s 1M", "6m 6m 4M 4M",
            "2m 3m 4M 5s", "1M b7M", "1M 6m 1m 1M", "1M 6m b7M b7M", "1M 3m 6m 4M", "1M 3m 6m 5p 4M 1M 2d 2d", "1M 2d 4M 1M",
            "4M 1M 2m 5p", "4M 5p 3s 6m", "6m 4M 1M 5p", "1M 4M 4m 1M", "4M 4m 1M 1M", "6m 4M 4m 6m", "6m 3m 4M 1M",
            "1M 4M 5p b7M", "1M 4M b3M b6M", "1M 5p b7M 4M", "1M 5p 4m b6M", "1M b3M b7M 1M", "1M b3M b7M 4M",
            "1M b3M b6M b7M", "1M b2M 1M 3m", "1M b2M b3M b2M 1M 1m b7M b2M", "1M b7M b6M b2M", "1M b6M 1M b2M",
            "1M b6M b7M 4m", "1M 1m b7M b6M", "1M 4m b3M b7M", "1M 4m 1M 1M", "1M 6m b6M 5p", "b3M 5d 1M 1M",
            "b3M 2m b2M 1M", "b7M 5d 1M 1M", "b6M 4m 1M 1M", "2m 4M 5m b7M", "2m b2M 1M b7M", "2m b7M 1M 1M", "1m 5m 1s 1M",
            "4m 3d b2M 1M", "4m b3M b2M 1M", "4m b3M b6M 1M", "4m b3M 2m 5p", "6m b6M b7M 1M" },
          { "6M 3M 4m 7p", "6M 4m 1m 7p", "6M 1m 7p 6M", "4m 1m/2 6M/2 4m 1m/2 6M/2", "3M 5m", "6M 5m", "6M 1m/2 7p/2",
            "1m 5m 6M 7p", "6M 7p 5s 1m", "6M 5s 4m 4m", "6M 1m 4m 6M", "1m 2h 3M 6M", "1m 1m 6M 6M", "4m 6M 1m 6M",
            "1m 6M 6m 1m", "1m 1m 6M 5d", "1m 4d 7p 3M 6M 6M 5s 5a", "6M 4m 7p 3M", "1m 6M 3M 6M", "1m 3M 7s 6M",
            "1M 1m 6M 5a", "6M 7p 1m 5s", "1m 6M 6M 5d", "5m 3M", "1m 5m 6M 3M", "1m 7p",
            "7p b2M 3M 1m", "6M 7m 1m b2M", "1m 3M 4d 5d", "1m 3M 4d 6M", "1m 3M 7p 4d", "1m 3M 6M 5d", "1m b2M 3M b2M",
            "1m b2M 1m 7m", "1m b2M 5m 1m", "1m 7p 4d 1m", "1m 7p b2M 5m", "1m 6M 1m 4d", "1m 6M 4m 5d", "1m 7m 6M b2M",
            "1m 2m 5m 4d", "1m 4m b2M 1m", "1m 4m b2M 1m 5m 4m b2M 1m", "1m 5m 7p 4d", "1m 5m 6M b2M", "1m 5m 4m b2M",
            "4m 1m 7m 6M" },
          1, BassMode::octaves, 1.0f, 0.35f, 1.0f, 0.0f, 70.0f, minor, true },

        // Montmartre's family: the piano of French film scores and street bands. Plain triads, straight
        // time, short figures that go round while the harmony walks down under them.
        // Carousel Waltz: a fast fairground waltz in 3/4, oom-pah-pah under a tune in octaves. The cells here
        // are its two-step for a loop in 4/4.
        { "Carousel Waltz",
          { "....x-......x-..", "..x-..x-..x-..x-", "....x-..x-..x-.." },
          { "x-------x-------", "x-------f-------" },
          { "x---x-x-x---x---", "x-x-x-x-x---x---", "x---x---x-x-x-x-" },
          { "x-x-x---X-------", "x---x---X-------" },
          { "1M 1M 5p 5p 4M 1M 5p 1M", "1M 3m 4M 5p", "1M 6m 2m 5p", "4M 1M 5p 1M", "1M 5p 6m 3m 4M 1M 2m 5p", "6m 3m 4M 1M" },
          { "1m 1m 4m 1m 6M 3M 5p 1m", "1m 5m 6M 3M 4m 1m 4m 5p", "1m 7p 6M 5p", "1m 4m 7p 3M", "1m 4m 5p 1m",
            "1m 7p 3M 6M 4m 1m 5p 1m", "4m 1m 5p 1m" },
          1, BassMode::octaves, 0.0f, 0.0f, 0.4f, 0.0f, 138.0f, minor, true, 1 },

        // Ritournelle: both hands run, a broken chord in 8ths that never stops under a tune in 16ths.
        { "Ritournelle",
          { "1-3-2-3-1-3-2-3-", "1-2-3-2-1-2-3-2-", "1-3-4-3-1-3-4-3-" },
          { "x---------------", "x-------x-------" },
          { "x---xxxxx---x---", "x-xxx-xxx-x-x---", "x-x-x-x-xxxxx---", "xxxxx---xxxxx---" },
          { "xxxxx---X-------", "x-x-xxxxX-------" },
          { "6m 3m 4M 1M", "1M 3m 6m 5p", "6m 1M 3m 5p", "4M 5p 6m 3m", "1M 5p 2m 6m", "6m 5p 4M 5p" },
          { "1m 3M 7p 5m", "1m 5m 3M 7p", "1m 3M 5m 6M", "6M 3M 7p 1m", "1m 7p 4m 6M", "1m 5m 4m 7p", "1m 1m 3M 3M 5m 5m 7p 7p" },
          1, BassMode::root, 0.0f, 0.0f, 0.7f, 0.0f, 100.0f, minor },

        // Breton Coast: a slow piano out of doors. Few notes, a chord for two bars, modal, the pedal down.
        { "Breton Coast",
          { "x---------------", "1---3---2-------", "x-------3---2---", "1-----3-----2---" },
          { "x---------------", "x-----------f---" },
          { "x-----x-x-------", "......x-x---x---", "x-----------x-x-", "x---x-----------" },
          { "x-----X---------", "....x---X-------" },
          { "1M 4M", "1M 2m", "6m 4M", "1M 6m 4M 1M", "6m 3m 4M 1M", "4M 1M", "1M b7M" },
          { "1m 7p", "1m 4m", "1m 5m", "1m 6M 7p 1m", "1m 3M 7p 4m", "1m 4p", "1m 5m 4m 1m", "6M 1m" },
          0, BassMode::rootFifth, 0.3f, 0.4f, 1.0f, 0.0f, 63.0f, dorian },

        // Toy Piano: short dry notes, a child's tune over a clockwork accompaniment.
        { "Toy Piano",
          { "x...x...x...x...", "1.3.2.3.1.3.2.3.", "..x...x...x...x.", "1.2.3.2.1.2.3.2." },
          { "x.......x.......", "x.......f......." },
          { "x.x.x.x.x...x...", "x...x.x.x...x...", "x.x.x...x.x.x...", "x.xxx.x.x...x..." },
          { "x.x.x.x.X.......", "x...x...X......." },
          { "1M 5p 1M 5p", "1M 4M 5p 1M", "1M 6m 4M 5p", "1M 3m 4M 1M", "4M 1M 2m 5p", "1M 2m 3m 4M" },
          { "1m 5m 1m 5m", "1m 4m 5p 1m", "1m 3M 6M 7p", "1m 7p 1m 7p", "1m 6M 4m 5p", "4m 1m 7p 3M" },
          1, BassMode::root, 0.0f, 0.0f, 0.1f, 0.0f, 116.0f, major },

        // Late Summer: the broken chord in three, three and two, a tune in long notes over a falling bass.
        { "Late Summer",
          { "1--2--3-1--2--3-", "1--3--4-3--2--1-", "1--3--2-1--3--2-" },
          { "x---------------", "x-----------x---" },
          { "x-------x---x---", "x---x---x-------", "x-----x-x-------", "....x---x---x---" },
          { "x---x---X-------", "x-------X-------" },
          { "1M 5p 6m 4M", "1M 3m 6m 4M", "4M 3m 2m 1M", "6m 5p 4M 1M", "1M 5p 4M 4m", "4M 5p 3m 6m 4M 1M 2m 5p", "1M 6m 3m 4M" },
          { "1m 7p 6M 3M", "1m 5m 6M 4m", "6M 7p 5m 1m", "1m 3M 6M 4m", "4m 7p 3M 6M", "1m 7p 6M 5m 4m 3M 7p 1m", "3M 7p 1m 5m" },
          1, BassMode::octaves, 0.3f, 0.1f, 0.9f, 0.0f, 82.0f, major },

        // Minimal modern piano: four chords that go round under one broken-chord figure, a tune of a few
        // notes that keeps coming back, the pedal down, triads with an added ninth when Complexity asks.
        // Rolling Tide: the figure is a wave in 16ths, up through two octaves and down again.
        { "Rolling Tide",
          { "1234543212345432", "1235321512353215", "1-23454-1-23454-" },
          { "x---------------", "x-------x-------" },
          { "x-------x-------", "x-----------x---", "x-----x-x-------", "....x-------x---" },
          { "x-------X-------", "X---------------" },
          { "1M 5p 6m 4M", "6m 4M 1M 5p", "4M 1M 5p 6m", "1M 3m 4M 5p", "4M 6m 5p 1M", "6m 3m 4M 1M" },
          { "1m 6M 3M 7p", "6M 7p 1m 1m", "1m 3M 7p 4m", "4m 1m 6M 7p", "1m 5m 6M 4m", "6M 3M 7p 1m" },
          1, BassMode::octaves, 0.3f, 0.05f, 1.0f, 0.0f, 66.0f, minor },

        // White Room: an even broken chord in 8ths, the tune in repeated notes that fall a step.
        { "White Room",
          { "1-3-2-3-4-3-2-3-", "1-2-3-4-3-4-3-2-", "1-3-4-3-5-3-4-3-" },
          { "x---------------", "x-------x-------" },
          { "x-x-x-----x-x---", "..x-x-x-x-------", "x-----x-x-x-----", "x-x-x-x-x-------" },
          { "x-x-x---X-------", "..x-x---X-------" },
          { "6m 4M 1M 5p", "1M 5p 4M 4M", "4M 5p 6m 1M", "1M 6m 3m 4M", "6m 1M 5p 4M" },
          { "1m 6M 3M 7p", "1m 6M 3M 7p 4m 6M 1m 7p", "1m 7p 6M 7p", "6M 3M 1m 7p", "4m 6M 3M 7p", "1m 3M 6M 7p" },
          1, BassMode::octaves, 0.3f, 0.0f, 0.95f, 0.0f, 70.0f, minor },

        // Open Window: quiet and bright, a chord and its answer, the tune in plain quarters.
        { "Open Window",
          { "x-------3-------", "1---3---2---3---", "x-------2---3---" },
          { "x---------------", "x-----------f---" },
          { "x---x---x-------", "x---x---x---x---", "x-------x---x---", "....x---x---x---" },
          { "x---x---X-------", "x-------X-------" },
          { "1M 4M 1M 5p", "1M 3m 4M 1M", "4M 1M 2m 5p", "1M 6m 4M 5p", "6m 5p 4M 1M", "1M 2m 4M 1M" },
          { "1m 7p 4m 1m", "1m 3M 6M 7p", "6M 7p 5m 1m", "1m 4m 3M 7p", "3M 7p 4m 1m" },
          1, BassMode::rootFifth, 0.4f, 0.15f, 0.9f, 0.0f, 76.0f, major },

        // Rising Light: the whole chord beating in 8ths, leaning on three, three and two, a tune in octaves
        // over it. Song Energy and Density make it build.
        { "Rising Light",
          { "X-x-x-X-x-x-X-x-", "x-x-x-x-x-x-x-x-", "X-g-g-X-g-g-X-g-" },
          { "x-------x-------", "x-----x-----x---" },
          { "x-----x-----x---", "x-------x-x-x---", "x-----x---------", "x---x-x-x---x---" },
          { "x-----x-X-------", "x-------X-------" },
          { "4M 1M 5p 6m", "1M 5p 6m 4M", "6m 4M 1M 5p", "4M 5p 6m 6m", "1M 1M 4M 5p" },
          { "1m 3M 7p 6M", "6M 7p 1m 3M", "1m 1m 6M 6M 3M 3M 7p 7p", "1m 7p 6M 4m", "4m 6M 1m 7p", "1m 5m 6M 7p" },
          1, BassMode::octaves, 0.3f, 0.0f, 0.85f, 0.0f, 96.0f, minor, true },

        // Long Journey: a figure in two threes to the bar of 3/4 that never changes while the tune grows over it.
        { "Long Journey",
          { "1--2--3-4--3--2-", "1-2-3-4-3-2-3-2-", "1-3-5-3-4-3-5-3-" },
          { "x---------------", "x-------x-------" },
          { "x-----------x---", "x---x-------x---", "x-------x-x-x---" },
          { "x---x---X-------", "x-------X-------" },
          { "6m 4M 1M 5p", "1M 5p 2m 4M", "6m 1M 4M 4M", "4M 5p 1M 6m" },
          { "1m 7p 3M 6M", "1m 6M 7p 4m", "1m 1m 6M 6M 4m 4m 7p 7p", "1m 3M 7p 5m", "6M 1m 7p 4m", "4m 7p 1m 6M" },
          1, BassMode::octaves, 0.3f, 0.0f, 0.95f, 0.0f, 112.0f, minor, false, 1 },

        // Moods with a touch of their own (see getTouches). Gospel: sevenths and ninths over a walking
        // harmony, passing chords on the last beats, hits pushed ahead of the bar, 75.
        { "Gospel",
          { "x-----x---x-x---", "x---x-----x---n-", "x--x--x---x-g-x-", "x-------x-g-x-n-" },
          { "x-------x-----x-", "x-----f-----o---", "x---------x-x---" },
          { "x-x-x-----x-x---", "..x-x-x---x-x-x-", "x---..x-x-x-x---" },
          { "x-x-x-x-X-------", "..x-x-x-X-------" },
          { "1M 3d 6m 4M/2 5s/2", "4M 5d/2 3d/2 6m 2m/2 5s/2", "1M/2 1d/2 4M 4m/2 5s/2 1M", "2m 3m 4M 5s", "1M 6m/2 6d/2 2m 5s/2 5d/2",
            "4M 4m 3m 6d", "4M 3m/2 6d/2 2m/2 5s/2 1M" },
          { "1m 4m/2 5d/2 1m 6M/2 7p/2", "6M 7p/2 5m/2 1m 4d", "1m 3M/2 7p/2 6M 4m/2 5s/2", "4m 7p 3M 6M", "1m 4d 6M 5s" },
          1, BassMode::root, 2.3f, 0.2f, 0.7f, 0.35f, 75.0f, major },

        // Bossa Nova: a cell is two beats of the dance in 8ths, so the 16ths here are its 8ths at 130. The
        // thumb plays root and fifth on the surdo's dotted figure, the fingers the chord across it.
        { "Bossa Nova",
          { "x---x-----x---x-", "x-----x-----x---", "..x---x---x-----", "x---x-----x---n-" },
          { "x-----f-f-----x-", "x-------f-----f-" },
          { "x---x-x-----x---", "..x-x---x-x-----", "x-----x-x-----x-", "x-x---x---x-----" },
          { "x---x-x-X-------", "..x---x-X-------" },
          { "1M 1M 2m 5d", "1M 2d 2m 5d", "1M 6d 2m 5d", "1M 4m 3m 6d 2m 5d 1M 1M", "2m 5d 1M 4M", "1M b2M 1M b2M" },
          { "1m 1m 4m 4m", "1m 4m 7p 3M", "1m 6M 4m 5d", "4m 7p 3M 6M", "1m b2M 1m b2M", "1m 1m 6M 5s" },
          1, BassMode::root, 2.4f, 0.0f, 0.4f, 0.0f, 130.0f, major },

        // Jazz Ballad: rich chords rolled and left to ring, the root only in the left hand, a tune that
        // waits for the chord, 60.
        { "Jazz Ballad",
          { "x---------------", "x---------x-----", "..x-------x-----", "x-----------x-g-" },
          { "x---------------", "x-------x-------", "x-----------f---" },
          { "....x-x-x-------", "x-----x-x---x---", "......x-x-x-x---", "x---------x-x-x-" },
          { "x-x-x---X-------", "....x---X-------" },
          { "2m 5d 1M 6d", "1M 6m 2m 5d", "4M 4m 3m 6d", "3m 6d 2m 5d", "1M 4M 3m/2 6d/2 2m/2 5d/2", "4M b7d 1M 6m" },
          { "1m 4m 7p 3M", "1m 6M 2h 5d", "6M 4m 2h 5a", "4m 7p 3M 6M", "1m 4d 1m 5s" },
          1, BassMode::shell, 3.0f, 0.35f, 0.95f, 0.35f, 60.0f, major },

        // Dark Keys: one cold chord for two bars and a short figure high above it, half time at 140.
        { "Dark Keys",
          { "x---------------", "1---2---3---2---", "1-2-3-------2---", "x-----------x---" },
          { "x---------------", "x-------------x-" },
          { "x---x---x-----x-", "x-----x-----x---", "x---x-x---------", "..x-x-----x-x---" },
          { "x---x---X-------", "x-----X---------" },
          { "6m 4M", "6m 3m", "1M 4m", "6m 4M 3m 3m", "4M 3m" },
          { "1m 6M", "1m 5d", "1m 4m", "1m b2M", "1m 6M 4m 5d", "6M 5m", "1m 3M 6M 5m" },
          0, BassMode::root, 0.2f, 0.0f, 0.75f, 0.0f, 140.0f, harmonicMinor },

        // Boom Bap: a chopped record. Short seventh chords cut off before the next hit, a tune of three
        // or four notes, a hard swing, 90.
        { "Boom Bap",
          { "x--.x-....x-....", "x-....x-..x-.x..", "x---..x.......x.", "x..x..x-....x-.." },
          { "x-....x-..x-....", "x-........x-..x." },
          { "x.x.....x.x-....", "..x.x-....x.x-..", "x-..x.x-........", "x.xx....x-......" },
          { "x.x.x...X---....", "x.....x.X---...." },
          { "2m 5d 1M 1M", "1M 3m 6m 2m", "4M 3m", "6m 2m", "4M 3m 2m 1M", "1M 4M" },
          { "1m 4m", "1m 6M", "1m 1m 4m 5m", "6M 5m 1m 1m", "1m 7p 6M 5m", "1m 3M 4m 1m", "4m 1m" },
          1, BassMode::root, 1.9f, 0.1f, 0.3f, 0.55f, 90.0f, minorPentatonic },

        // Nocturne: the left hand runs root, fifth and octave, the right one fills in softly and sings
        // over it in long notes. Plain triads, the pedal down, 66.
        { "Nocturne",
          { "..1-2-3-..1-2-3-", "....2---..1-3---", "..1-3-2-..1-3-2-" },
          { "x---f---o---f---", "x---f---o-------", "x---o---f---o---" },
          { "x-------x-x-x---", "x-----x-x-------", "x-----------x-x-", "x---x-------x---" },
          { "x---x---X-------", "x-x-x---X-------" },
          { "1M 6m 2m 5p", "1M 3m 4M 4m", "1M 5p 6m 3m 4M 1M 2m 5p", "4M 4m 1M 1M", "6m 2m 5p 1M" },
          { "1m 4m 5p 1m", "1m 6M 4m 5p", "1m 7p 3M 6M", "1m 4m 7p 3M 6M 4m 5p 1m", "6M 3M 4m 5p" },
          1, BassMode::root, 0.3f, 0.1f, 1.0f, 0.0f, 66.0f, minor },

        // Soul Blues: 12/8 without a triplet grid. At 62 the swung 16ths are a shuffle of 124: every pair is
        // a triplet's long and short note. Dominant sevenths on I, IV and V.
        { "Soul Blues",
          { "x---x--xx---x--x", "x--xx-----x-x---", "x-----x-x--xx---", "..x-..x-..x-..xn" },
          { "x---f---o---f---", "x-ox--x-x-ox--x-", "x---x---x---x--x" },
          { "x-xxx-----x-x---", "..xxx-x-x-------", "x--xx-x---x-x---", "...xx--xx-------" },
          { "x-xxx---X-------", "x--xx-x-X-------" },
          { "1d 4d 1d 5s", "1d 4d 1d 1d", "1d 1d 4d 1d", "1d 6m 4d 5s", "1d 1d 4d 4d 1d 1d 5s 4d", "4d 1d 5s 1d" },
          { "1m 4m 1m 5m", "1m 1m 4m 1m", "1m 4d 1m 5d", "1m 6M 5d 1m", "1m 1m 4m 4m 1m 1m 5m 4m" },
          1, BassMode::root, 1.6f, 0.15f, 0.5f, 0.66f, 62.0f, mixolydian },

        // Dub Skank: the chord off the beat and short, the bubble between, two chords, 74. The long rests
        // are for the echo.
        { "Dub Skank",
          { "..x...x...x...x.", "..xx..x...xx..x.", "..x.g.x.g.x.g.x.", "..x...x.......x." },
          { "x-----x-x---x---", "....x---x-x-x---", "x---..x-......x-" },
          { "x---x-x---------", "..x-x---x-------", "........x-x-x---", "x-x-x-----------" },
          { "x-x-X-----------", "..x-x---X-------" },
          { "1M 4M", "1M 2m", "1M 5p", "6m 2m", "1M 6m 4M 5p", "2m 1M" },
          { "1m 4m", "1m 7p", "1m 5m", "1m 1m 7p 7p", "1m 4m 5m 1m", "1m 7p 6M 7p" },
          1, BassMode::root, 0.3f, 0.0f, 0.1f, 0.2f, 74.0f, minor },

        // Slow Air: a chord for two bars, rolled out and left alone, now and then two notes over it, 60.
        { "Slow Air",
          { "x---------------", "1-------3-------", "x-----------4---" },
          { "x---------------" },
          { "x---------------", "........x-------", "x-------....x---", "............x---" },
          { "X---------------", "....X-----------" },
          { "1M 4M", "1M 2m", "4M 1M", "1M 3m", "1M 6m 4M 4M", "4M 6m" },
          { "1m 6M", "1m 4m", "6M 3M", "1m 3M", "1m 7p 6M 6M", "4m 6M" },
          0, BassMode::rootFifth, 1.7f, 0.6f, 1.0f, 0.0f, 60.0f, lydian },
    };
    addSketches (list); // more progressions and melody cells, see Sketches.cpp
    return list;
    }();
    return styles;
}

/*  The same moods in 3/4: 12-step cells, beats on 0, 4 and 8. The left hand sits on the first
    beat, the chords come on the second and third (oom-pah-pah) or are rolled out.
*/
const WaltzCells& getWaltzCells (int style)
{
    static const std::vector<WaltzCells> waltzes = []
    {
    std::vector<WaltzCells> list {
        // Study Session
        { { "x-----x---x-", "x-------x---", "x---g---x-g-" },
          { "x-----------", "x-------f---" },
          { "x--x--x-----", "..x-x-x-x---", "x---x-x-...." },
          { "x-x-x---X---", "..x-x-x-X---" } },
        // Rainy Window
        { { "1--3--2--4--", "1-3-5-3-5-3-", "x-------2-3-" },
          { "x-----------", "x-------o---" },
          { "x-------x---", "....x---x---", "x-----x-x---" },
          { "x---x---X---", "x-x-x---X---" } },
        // Dusty Jazz
        { { "x-----x-x---", "..x-..x-..x-", "x--x----x---", "g-x...x.g-x." },
          { "x-----------", "x---f-------", "x-------x-n-" },
          { "x.x.x-x...x-", ".xx-x.x-x---", "x-x-x-x-x-.-" },
          { "x-x-x.x-X---", ".x.xx-x-X---" } },
        // Sunday Morning
        { { "x-----x---x-", "x-----x-----", "x-------g-x-" },
          { "x-------f---", "x-----f-x---" },
          { "x-x-x---x-x-", "x---x-x-x---", "..x-x-x---x-" },
          { "x-x-x-x-X---", "x---x-x-X---" } },
        // Late Night
        { { "x-----------", "x-----x-----", "x-------x---" },
          { "x-----------", "x-----x-----" },
          { "....x---x-x-", "x-------..x-", "..x-----x---" },
          { "x---x---X---", "....x-x-X---" } },
        // Tape Bounce
        { { "x..x..x...x.", "x..x....x..x", "X..g..x...x." },
          { "x..x......x.", "x.......x..x" },
          { "x.x.x...x.x.", "x..x..x...x.", ".x.x.x..x-.." },
          { "x.x.x.x.X---", "x..x..x.X---" } },
        // Montmartre: a Parisian waltz, the left hand an octave bass on the first beat
        { { "1-3-4-3-2-3-", "132313231323", "1---3-3-3-3-" },
          { "x-----------", "x-------x---" },
          { "x-x-x-x-x---", "x---x-x-x---", "x-x-x---x-x-" },
          { "x-x-x-x-X---", "x---x---X---" } },
        // House Piano
        { { "x--x--x---x-", "x--x--x-x---", "..x-..x-..x-" },
          { "x-----x-x---", "x--x--x-x---" },
          { "x--x--x-x---", "..x-x-..x-x-" },
          { "x-x---x-X---", "x--x--x-X---" } },
        // Deep House
        { { "x--x-----x--", "x-----x-----" },
          { "x-----x-----", "x--x--x-----" },
          { "..x---x-----", "x-----x---x-", "..x-x---x---" },
          { "x---x---X---", "..x-x-x-X---" } },
        // Garage Stabs
        { { "x--x----x--x", "..x-..x-..x-" },
          { "x-----x-----", "x--x----x---" },
          { "x--x-x----x-", "..x--x--x-x-" },
          { "x--x--x-X---", "x-x---x-X---" } },
        // Piano House
        { { "X--g--x---x-", "x--x--x-x---", "x---x--x--x-" },
          { "x-----x-x---", "x-------x--x" },
          { "x-x-x-x-x---", "x--x--x---x-", "x-x---x-x-x-" },
          { "x-x-x-x-X---", "x--x--x-X---" } },
        // Melodic Techno
        { { "x-g-x-g-x-g-", "x-x-g-x-x-x-", "x---x---x---" },
          { "..x...x...x.", "x-x-x-x-x-x-", "x--x--x-x---" },
          { "x---x---x-x-", "x-----x-x---", "..x-x-x---x-" },
          { "x---x---X---", "x-x-x---X---" } },
        // Chicago Stabs
        { { "x..x..x..x.x", "..x..x.x..xn", "x.x..x.x..x." },
          { "x.....x...x.", "x..x..x.....", "x.......x.n." },
          { "x..x..x...x.", "..x.x...x...", "x.x...x.x..." },
          { "x..x..x.X---", "x.x.x...X---" } },
        // Soulful House
        { { "x-----x--xn-", "x--x-----xn-", "..x--x--x-n-" },
          { "x-----x-x---", "x--x--x---n-" },
          { "..x-x-x---x-", "x---x-x-x---", "....x-x-x-x-" },
          { "x-x-x---X---", "..x-x-x-X---" } },
        // Disco House
        { { "x.xx.x.xx.xx", "x..x.xx..x.x", "..xx..xx..xx" },
          { "x.o.x.o.x.o.", "x..ox..ox.o." },
          { "x.x.x...x.x.", "..x.x.x...x.", "x...x.x.x..." },
          { "x.x.x.x.X---", "x..x..x.X---" } },
        // Organ House
        { { "..x...x...x.", "..x..x....x.", "x.x...x..x.." },
          { "x..x..x...x.", "x.....x..x.." },
          { "x-..x-..x-x-", "..x-..x-x---" },
          { "x-..x-x-X---", "..x-x-..X---" } },
        // Afro House
        { { "x--x--x-x--x", "x--x--x---x-", "..x--x--x-n-" },
          { "x--x--x-x---", "x-----x---x-" },
          { "x--x--x---x-", "..x-x--x--x-", "x-----x--x--" },
          { "x--x--x-X---", "x-x--x--X---" } },
        // Tech Stabs
        { { "...x..x.....", "x..x.....x..", ".x....x..x.." },
          { "x.....x.....", "x..x......x." },
          { "...x..x...x.", "x.....x..x..", "..x..x......" },
          { "x..x..x.X---", "...x..x.X---" } },
        // Amapiano
        { { "x--x--x-x---", "..x--x--x-n-", "x-----x--x--" },
          { "x-----------", "x-------x---" },
          { "..x-x--x--x-", "x--x--x---x-", "....x-x-x---" },
          { "x--x--x-X---", "..x-x-x-X---" } },
        // Pop Ballad
        { { "x-----------", "x---x---x---", "x-------x---" },
          { "x-----------", "x-------f---" },
          { "x-x-x---x---", "..x-x-x-x---", "x---x-x-x-x-" },
          { "x-x-x-X-----", "x---x-X-----" } },
        // Cinematic
        { { "x-----------", "123123123123", "123212321232" },
          { "x-----------", "x-------x---" },
          { "x---x---x---", "x-x-x---x---", "..xx-----.x-" },
          { "x-----------", "...xx-----.." } },
        // Carousel Waltz: oom-pah-pah
        { { "....x-..x-..", "....x---x---", "....x-..x-x-" },
          { "x-----------", "x---........" },
          { "x---x-x-x---", "x-x-x-x-x-x-", "x-------x---", "x-x-x---x---", "x---x---x-x-" },
          { "x---X-------", "x-x-X-------", "X-----------" } },
        // Ritournelle
        { { "1-3-2-3-2-3-", "1-2-3-2-3-2-", "1-3-4-3-4-3-" },
          { "x-----------", "x-------f---" },
          { "x---xxxxx---", "xxxxx---x-x-", "x-x-x-xxx---" },
          { "xxxxX-------", "x-x-X-------" } },
        // Breton Coast
        { { "x-----------", "1---3---2---", "x-------3---" },
          { "x-----------", "x-------f---" },
          { "x-----x-x---", "....x---x---", "x-------x-x-" },
          { "x---X-------", "X-----------" } },
        // Toy Piano
        { { "....x...x...", "1.3.2.3.2.3.", "1.2.3.2.3.2." },
          { "x...........", "x.......f..." },
          { "x.x.x.x.x...", "x...x.x.x...", "x.x.x...x.x." },
          { "x.x.X.......", "x...X......." } },
        // Late Summer
        { { "1--2--3--2--", "1-2-3-4-3-2-", "1--3--2--3--" },
          { "x-----------", "x-------x---" },
          { "x-------x---", "x---x---x---", "x-----x-x---" },
          { "x---X-------", "X-----------" } },
        // Rolling Tide
        { { "123454321232", "1-23454-3-2-", "123543215432" },
          { "x-----------", "x-------x---" },
          { "x-------x---", "x-----------", "x---x-------" },
          { "x---X-------", "X-----------" } },
        // White Room
        { { "1-3-2-3-4-3-", "1-2-3-4-3-2-", "1-3-4-3-5-3-" },
          { "x-----------", "x-------x---" },
          { "x-x-x-------", "..x-x-x-x---", "x-x-x-x-x---" },
          { "x-x-X-------", "x---X-------" } },
        // Open Window
        { { "x-------3---", "1---3---2---", "x---2---3---" },
          { "x-----------", "x-------f---" },
          { "x---x---x---", "x-------x---", "....x---x---" },
          { "x---X-------", "X-----------" } },
        // Rising Light
        { { "X-x-x-X-x-x-", "x-x-x-x-x-x-", "X-g-g-X-g-g-" },
          { "x-----------", "x-----x-----" },
          { "x-----x-----", "x-----x-x---", "x-------x---" },
          { "x---X-------", "x-----X-----" } },
        // Long Journey: two threes to the bar
        { { "1-2-3-4-3-2-", "1-3-5-4-3-2-", "1-2-3-1-2-3-" },
          { "x-----------", "x-----x-----" },
          { "x-----x-----", "x-----x-x---", "x-----------", "x---x-x-----" },
          { "x-----X-----", "X-----------" } },
        // Gospel
        { { "x-----x-x---", "x---x---x-n-", "x--x--x-g-x-" },
          { "x-------x---", "x-----f-o---" },
          { "x-x-x---x---", "..x-x-x-x---", "x---x-x-x-x-" },
          { "x-x-x-x-X---", "x---x---X---" } },
        // Bossa Nova
        { { "x---x---x-x-", "x-----x---x-", "..x---x-x---" },
          { "x-----f-f---", "x-------f---" },
          { "x---x-x-----", "..x-x---x---", "x-----x-x---" },
          { "x---x-x-X---", "..x-x---X---" } },
        // Jazz Ballad
        { { "x-----------", "x-------x---", "..x-----x---" },
          { "x-----------", "x-------f---" },
          { "....x-x-x---", "x-----x-x---", "x---x---x-x-" },
          { "x-x-X-------", "....x---X---" } },
        // Dark Keys
        { { "x-----------", "1---2---3---", "1-2-3---2---" },
          { "x-----------", "x---------x-" },
          { "x---x---x---", "x-----x-----", "x---x-x-----" },
          { "x---X-------", "x-----X-----" } },
        // Boom Bap
        { { "x--.x-..x-..", "x-....x-.x..", "x..x..x-...." },
          { "x-....x-....", "x-......x-.." },
          { "x.x.....x-..", "..x.x-......", "x-..x.x-...." },
          { "x.x.X---....", "x.....X---.." } },
        // Nocturne: a slow waltz, the bass, the fifth and the octave a beat each
        { { "..1-2-3-2-1-", "....1-2-3-2-", "....x---x---" },
          { "x---f---o---", "x-----------" },
          { "x-------x---", "x-----x-x---", "x---x---x---" },
          { "x---X-------", "X-----------" } },
        // Soul Blues
        { { "x---x--xx---", "x--xx---x--x", "..x-..x-..xn" },
          { "x---f---o---", "x---x---x--x" },
          { "x-xxx-----x-", "..xxx-x-----", "x--xx-x-x---" },
          { "x-xxX-------", "x--xx---X---" } },
        // Dub Skank
        { { "..x...x...x.", "..xx..x...x.", "..x.g.x.g.x." },
          { "x-----x-x---", "x-------x---" },
          { "x---x-x-----", "..x-x-------", "....x-x-x---" },
          { "x-x-X-------", "..x-X-------" } },
        // Slow Air
        { { "x-----------", "1-----3-----", "x-------4---" },
          { "x-----------" },
          { "x-----------", "......x-----", "x-------x---" },
          { "X-----------", "....X-------" } },
    };
    addSketches (list);
    return list;
    }();
    return waltzes[(size_t) juce::jlimit (0, (int) waltzes.size() - 1, style)];
}

const std::vector<const char*>& getWaltzPlayingBars (int playing)
{
    // As Written, Sparse, Melodic, Arpeggiated, Chordal, Improvised, Syncopated
    static const std::vector<std::vector<const char*>> bars {
        {},
        { "x-----------", "x-------x---", "x-----g-----" },
        {},
        { "1-2-3-4-3-2-", "1--2--3--4--", "1-3-2-4-3-5-" },
        { "X---x---x---", "x-----x-x---", "x---x-----x-" },
        {},
        { "x---..x-.x-.", "x..x..x..x..", "x---..x---..", "x-----x---x-", "x...x.x--.x.", "x---..xxx.x." },
    };
    return bars[(size_t) juce::jlimit (0, (int) bars.size() - 1, playing)];
}

juce::StringArray getStyleNames()
{
    juce::StringArray names;
    for (const auto& s : getStyles())
        names.add (s.name);
    return names;
}

/*  Playing styles: how the hands play over the style's progressions. Chord cells as above; an
    empty list keeps the style's comping. Density and Melody are added to the knobs.
*/
const std::vector<Playing>& getPlayings()
{
    static const std::vector<Playing> playings {
        { "As Written",  {}, 0.0f, 0.0f, false },
        { "Sparse",      { "x---------------", "x-------x-------", "x-----------g---" }, -0.1f, -0.25f, false },
        { "Melodic",     {}, -0.2f, 0.2f, false },
        { "Arpeggiated", { "1-2-3-4-3-2-1-2-", "1--2--3--4--3-2-", "1-3-2-4-3-5-4-2-" }, 0.0f, -0.15f, false },
        { "Chordal",     { "X-------x-----g-", "x-----x-x-------", "x---x-----x-x---" }, 0.1f, -0.3f, false },
        { "Improvised",  {}, -0.1f, 0.15f, true },
        // Last: a session stores the choice by index. Real syncopated dance grooves, one bar each.
        { "Syncopated",  { "x..x..x..x..x.x.", "x-....x-.x-.x--.", "x---..x-.x-.x.x.", "x...x.x-.x-.x.x.",
                           "x...x.x--.x.x.x.", "..xxx..x..x.x.x.", "x---..x---..x---", "x-------..x.x.x.",
                           "x---..xxx.x.xx--", "x----.xxx--.x--.", "x.x--.x--.x----.", "x.....x----.x.x." }, 0.0f, -0.2f, false },
    };
    return playings;
}

juce::StringArray getPlayingNames()
{
    juce::StringArray names;
    for (const auto& p : getPlayings())
        names.add (p.name);
    return names;
}

// 12 Bars comes last: sessions store the choice by index. It is for chords that repeat three times.
juce::StringArray getLengthNames()   { return { "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars", "12 Bars" }; }
juce::StringArray getChangeNames()   { return { "Every 2 Bars", "Every Bar", "Every 2 Beats" }; }
juce::StringArray getOctaveNames()   { return { "-2", "-1", "0", "+1", "+2" }; }
juce::StringArray getBassModeNames() { return { "Root", "Root + 5th", "Shell", "Octaves", "Off" }; }
juce::StringArray getChannelNames()  { return { "One Channel", "Split Channels" }; }
juce::StringArray getVoicingNames()  { return { "Auto", "Close", "Drop 2", "Open", "Real" }; }
juce::StringArray getMeterNames()    { return { "4/4", "3/4" }; }
juce::StringArray getLaneRoleNames() { return { "Response", "Echo", "Harmony", "Counter", "Hook", "Free" }; }
juce::StringArray getEveryNames()    { return { "Half Bar", "Bar", "2 Bars" }; }
juce::StringArray getViolinStyleNames()    { return { "Long Tones", "Counter", "Answer" }; }
juce::StringArray getAccordionStyleNames() { return { "Held", "Pulse", "Musette" }; }

juce::StringArray getLaneStyleNames (int lane)
{
    if (lane == violinLane)
        return getViolinStyleNames();
    return lane == accordionLane ? getAccordionStyleNames() : getLaneRoleNames();
}

juce::String getLaneName (int lane)
{
    if (lane == violinLane)
        return "Violin";
    if (lane == accordionLane)
        return "Accordion";
    return lane == 0 ? juce::String ("Melody") : "Lane " + juce::String (lane + 1);
}

// --- Song energy -------------------------------------------------------------------------

juce::StringArray getEnergyNames() { return { "Breakdown", "Low", "Groove", "High", "Peak" }; }

float energyOfLevel (int level) noexcept
{
    return (float) juce::jlimit (0, numEnergyLevels - 1, level) / (float) (numEnergyLevels - 1);
}

int nearestEnergyLevel (float energy) noexcept
{
    return juce::jlimit (0, numEnergyLevels - 1, juce::roundToInt (energy * (float) (numEnergyLevels - 1)));
}

Settings shapeForEnergy (const Settings& in)
{
    auto s = in;
    const auto e = juce::jlimit (0.0f, 1.0f, in.songEnergy);
    if (std::abs (e - 0.5f) < 1.0e-4f)
        return s;

    const auto down = juce::jlimit (0.0f, 1.0f, (0.5f - e) * 2.0f); // 0 at Groove, 1 at Breakdown
    const auto up = juce::jlimit (0.0f, 1.0f, (e - 0.5f) * 2.0f);   // 0 at Groove, 1 at Peak
    auto unit = [] (float v) { return juce::jlimit (0.0f, 1.0f, v); };

    // Every knob moves from where it is set, so the loop keeps its character at every level.
    s.density = unit (s.density * (1.0f - 0.5f * down) + (1.0f - s.density) * 0.45f * up);
    // The melody thins but stays: at 0 % it plays long notes with the chords and the bass.
    s.melody = s.melody <= 0.0f ? 0.0f : unit (s.melody * (1.0f - 0.6f * down) + (1.0f - s.melody) * 0.35f * up);
    // (s.energy is the same knob, it already is what it should be; the bass follows it too.)
    s.sustain = unit (s.sustain + (1.0f - s.sustain) * 0.5f * down - 0.15f * up);

    // Where each lane leaves on the way down: lane 4, lane 3, the violin, lane 2, and the accordion
    // last, as it holds the harmony with the chords. Low (25 %) keeps the chords, a thin melody and
    // the accordion.
    constexpr std::array<float, numLanes> leaves { 0.0f, 0.3f, 0.4f, 0.45f, 0.35f, 0.2f };
    for (int lane = 1; lane < numLanes; ++lane)
    {
        auto& l = s.lanes[(size_t) lane];
        l.on = l.on && e >= leaves[(size_t) lane];
        l.density = unit (l.density - 0.3f * down + 0.3f * up);
        l.energy = unit (l.energy - 0.3f * down + 0.3f * up);
    }
    return s;
}

int stepsPerMeter (int meterChoice)
{
    return meterChoice == 1 ? 12 : stepsPerBar;
}

int barsForLength (int lengthChoice)
{
    static constexpr int bars[] = { 1, 2, 4, 8, 16, 12 };
    return bars[juce::jlimit (0, 5, lengthChoice)];
}

int stepsPerChange (int changeChoice, int barSteps)
{
    const int steps[] = { 2 * barSteps, barSteps, barSteps / 2 };
    return steps[juce::jlimit (0, 2, changeChoice)];
}

int channelFor (Part part, bool split) noexcept
{
    if (! split)
        return 1;
    if (laneOf (part) > 0)
        return 3 + laneOf (part);
    return part == Part::chords ? 1 : (part == Part::melody ? 2 : 3);
}

bool LoopChord::sameAs (const LoopChord& other) const noexcept
{
    return root == other.root && toneMask == other.toneMask && numNotes == other.numNotes && numBass == other.numBass
           && std::equal (notes.begin(), notes.begin() + numNotes, other.notes.begin())
           && std::equal (bass.begin(), bass.begin() + numBass, other.bass.begin());
}

juce::String chordPinsToString (const std::vector<ChordPin>& pins)
{
    juce::StringArray rows;
    for (const auto& pin : pins)
    {
        juce::String row;
        row << pin.from << " " << pin.to << " " << pin.barSteps << " " << pin.root << " " << pin.toneMask;
        for (const auto tone : pin.tones)
            row << " " << tone;
        if (pin.source != ChordSource::generated)
            row << " " << (int) pin.source;
        rows.add (row);
    }
    return rows.joinIntoString ("|");
}

std::vector<ChordPin> chordPinsFromString (const juce::String& text)
{
    std::vector<ChordPin> pins;
    for (const auto& row : juce::StringArray::fromTokens (text, "|", ""))
    {
        const auto fields = juce::StringArray::fromTokens (row, " ", "");
        if ((fields.size() != 5 + numTones && fields.size() != 6 + numTones) || pins.size() >= 6 * maxSlots)
            continue;

        ChordPin pin;
        pin.from = fields[0].getIntValue();
        pin.to = fields[1].getIntValue();
        pin.barSteps = fields[2].getIntValue();
        pin.root = fields[3].getIntValue();
        pin.toneMask = fields[4].getIntValue();
        if ((pin.barSteps != 12 && pin.barSteps != stepsPerBar) || pin.from < 0 || pin.from >= pin.to
            || pin.to > maxBars * pin.barSteps || pin.root < 0 || pin.root >= 12
            || pin.toneMask <= 1 || pin.toneMask >= (1 << numTones) || (pin.toneMask & 1) == 0)
            continue;

        auto valid = true;
        for (int i = 0; i < numTones; ++i)
        {
            const auto tone = fields[5 + i].getIntValue();
            pin.tones[(size_t) i] = tone;
            valid = valid && tone >= -1 && tone <= 24 && (tone >= 0 || (pin.toneMask & (1 << i)) == 0);
        }
        if (fields.size() == 6 + numTones)
        {
            const auto source = fields[5 + numTones].getIntValue();
            if (source < 0 || source > (int) ChordSource::chart)
                continue;
            pin.source = (ChordSource) source;
        }
        if (valid && pin.tones[rootTone] == 0)
            pins.push_back (pin);
    }
    return pins;
}

int Loop::countNotes (Part part) const noexcept
{
    auto count = 0;
    for (int i = 0; i < numNotes; ++i)
        count += notes[(size_t) i].part == part ? 1 : 0;
    return count;
}

void Loop::clear() noexcept
{
    numBars = 4;
    barSteps = stepsPerBar;
    stepsPerSlot = stepsPerBar;
    numSlots = 4;
    chords.fill ({});
    numNotes = 0;
    notes.fill ({});
}

namespace
{
using Bar = std::array<char, stepsPerBar>;
constexpr int maxProgression = 8;

bool isDigit (char c) noexcept     { return c >= '1' && c <= '9'; }
bool isChordHit (char c) noexcept  { return c == 'x' || c == 'X' || c == 'g' || c == 'n' || isDigit (c); }
bool isBassHit (char c) noexcept   { return c == 'x' || c == 'f' || c == 'o' || c == 'n'; }
bool isMelodyHit (char c) noexcept { return c == 'x' || c == 'X' || c == 'g'; }

Bar parseBar (const char* cells)
{
    jassert (std::strlen (cells) == (size_t) stepsPerBar || std::strlen (cells) == 12); // 3/4 cells are padded with rests

    Bar bar;
    bar.fill ('.');
    for (int i = 0; i < stepsPerBar && cells[i] != 0; ++i)
        bar[(size_t) i] = cells[i];
    return bar;
}

int heldFrom (const Bar& bar, int i) noexcept
{
    auto held = 1;
    while (i + held < stepsPerBar && bar[(size_t) (i + held)] == '-')
        ++held;
    return held;
}

// Every pass rolls the same number of dice per step whatever the outcome, so turning a
// knob a little changes the loop a little instead of reshuffling everything.
// With two seeds, every roll advances both streams and returns the one in use: two layers draw
// from one sequence of dice, each from its own seed, and with the same seed it is one stream.
struct Dice
{
    explicit Dice (juce::int64 seed) : rng (seed), other (seed) {}
    Dice (juce::int64 seed, juce::int64 otherSeed) : rng (seed), other (otherSeed) {}

    Dice& use (int stream) noexcept { current = stream; return *this; }

    float roll()
    {
        const auto first = rng.nextFloat(), second = other.nextFloat();
        return current == 0 ? first : second;
    }

    int pick (size_t count) { return juce::jlimit (0, (int) count - 1, (int) (roll() * (float) count)); }

    juce::Random rng, other;
    int current = 0;
};

constexpr int rhythmStream = 0, melodyStream = 1;

const Style& styleFor (const Settings& s)
{
    const auto& styles = getStyles();
    return styles[(size_t) juce::jlimit (0, (int) styles.size() - 1, s.style)];
}

// From library 3 on a mood has a touch (see playTouch); before, the dice gave every note its level.
bool hasTouch (const Settings& s) noexcept { return s.library >= 3; }

// From library 3 on no note is louder than MIDI velocity 100: the levels bend towards it from a knee, so the loudest
// accents don't all sit on the same value.
constexpr float touchCeiling = 100.0f / 127.0f;
float softCeiling (float v) noexcept
{
    constexpr auto knee = 0.62f, room = touchCeiling - knee;
    return v <= knee ? v : touchCeiling - room * std::exp (-(v - knee) / room);
}

// How far the dice move a written level while the notes are made.
float unevenness (const Settings& s) noexcept { return hasTouch (s) ? 0.0f : juce::jlimit (0.0f, 1.0f, s.humanise); }

const Playing& playingFor (const Settings& s)
{
    const auto& playings = getPlayings();
    return playings[(size_t) juce::jlimit (0, (int) playings.size() - 1, s.playing)];
}

juce::String baseToken (const juce::String& token)
{
    return token.upToFirstOccurrenceOf ("/", false, false);
}

// The chords of a progression, and each one's length in halves of a chord change.
std::vector<ChordShape> parseProgression (const juce::String& text, const Scale& scale, std::vector<int>& halves)
{
    std::vector<ChordShape> chords;
    halves.clear();
    for (const auto& token : juce::StringArray::fromTokens (text, " ", ""))
    {
        ChordShape c;
        if (token.isNotEmpty() && parseChordToken (baseToken (token), scale, c) && (int) chords.size() < maxProgression)
        {
            chords.push_back (c);
            halves.push_back (token.endsWith ("/2") ? 1 : 2);
        }
    }

    if (chords.empty())
    {
        chords.push_back (diatonicChord (harmonyScale (scale), 0));
        halves.push_back (2);
    }

    return chords;
}

/*  How often one chord follows another in real progressions, counted around the loop too:
    "1m>4m:45" is i m7 to iv m7, 45 times. Chords as in the progressions above; a major triad
    on a degree without a major 7th counts as a dominant 7. In minor only V, bVII, bII and the
    Dorian IV are dominants: no secondary dominants.
*/
const char* const majorTransitions =
    "1M>4M:50 1M>2m:47 4M>1M:47 5d>1M:34 2m>1M:33 1M>6m:32 1M>b3M:27 2m>3m:25 3m>4M:25 b2M>1M:25 "
    "4M>5d:24 1M>5d:22 3m>1M:21 5s>1M:21 6m>1M:21 2m>4M:20 1M>3m:19 3m>2m:18 4M>2m:18 4M>3m:18 "
    "2m>5d:15 2m>5s:15 4m>1M:13 5d>6m:13 b3M>b6M:13 5d>4M:11 6m>4M:11 b6M>b7M:11 1M>4m:10 6m>5d:10 "
    "b3M>1M:10 b3M>b2M:9 b6M>1M:9 1M>b6M:8 2m>b2M:8 4M>6m:8 1m>b6M:7 2m>b3M:7 6d>2m:7 b7M>1M:7 "
    "b7M>4M:7 1M>1m:6 1M>5m:6 1s>b7s:6 2s>b7M:6 4M>4m:6 4M>5m:6 4M>5s:6 4M>b6M:6 5d>2m:6 "
    "6m>2m:6 6m>3m:6 b7s>5s:6 1M>3d:5 1M>7d:5 1m>4M:5 3m>6m:5 4m>b3M:5 5s>5d:5 b3M>2m:5 "
    "b3d>2m:5 b6M>b2M:5 b7d>6d:5 1M>b2M:4 1M>b7d:4 1s>2s:4 2m>b6M:4 2s>3s:4 3s>1M:4 4M>b7d:4 "
    "5m>1M:4 5m>1s:4 5m>4M:4 5m>4m:4 5s>1s:4 5s>4M:4 6d>4M:4 6m>2s:4 7d>3m:4 7m>4M:4 "
    "b6M>2m:4 b6M>5s:4 b6M>b7s:4 b7M>1s:4 1M>1d:3 1M>6d:3 1M>7m:3 1M>b7M:3 1s>1M:3 2d>b2M:3 "
    "2m>4m:3 3m>3d:3 3m>6s:3 3m>b3m:3 4M>1m:3 4M>6s:3 4M>b3M:3 4m>1m:3 4m>3m:3 5d>3m:3 "
    "5d>6d:3 5m>b7M:3 5s>2m:3 6d>3m:3 6m>b6M:3 6s>2m:3 7a>3m:3 b3M>b7M:3 b3m>2m:3 b6M>4m:3 "
    "b7M>2m:3 b7M>5m:3 b7M>6m:3 b7M>b3M:3 1M>1s:2 1M>5s:2 1M>7a:2 1d>4M:2 1m>1M:2 1m>5m:2 "
    "1s>4M:2 2d>1M:2 2m>6m:2 2m>b7M:2 3a>6s:2 3d>1M:2 3d>2d:2 3d>4M:2 3d>6s:2 3m>5d:2 "
    "3m>5m:2 3m>b3d:2 4M>3a:2 4M>3d:2 4M>7m:2 4m>b2M:2 4m>b6M:2 5d>2s:2 5d>b3M:2 5m>2m:2 "
    "5s>3m:2 5s>b7s:2 6d>5s:2 6m>6d:2 6m>b7M:2 6s>2d:2 6s>3m:2 6s>5s:2 7m>1M:2 b2M>1m:2 "
    "b2M>2m:2 b2M>b3M:2 b3M>1m:2 b3M>2d:2 b3M>5d:2 b3M>5m:2 b6M>5m:2 b7d>1M:2 b7s>1M:2 b7s>4m:2 "
    "b7s>6s:2 1M>2d:1 1M>6s:1 1d>2m:1 1d>6m:1 1d>7d:1 1d>b3d:1 1s>5m:1 2d>2m:1 2d>3m:1 "
    "2d>4M:1 2d>5d:1 2m>3a:1 2m>b3d:1 2s>4m:1 2s>5d:1 2s>5s:1 3a>1M:1 3a>6m:1 3d>6m:1 "
    "3m>2d:1 3m>2s:1 3m>4m:1 3m>5s:1 3m>6d:1 3m>7m:1 4M>2d:1 4M>b2M:1 4m>2m:1 4m>5d:1 "
    "4m>b3d:1 4m>b7d:1 5d>1s:1 5d>3d:1 5d>4m:1 5d>5s:1 5d>7a:1 5d>b2M:1 5d>b7M:1 5m>1d:1 "
    "5m>b6M:1 5s>6d:1 5s>6m:1 5s>b7M:1 6d>2d:1 6d>5d:1 6m>1d:1 6m>2d:1 6m>5s:1 6m>7m:1 "
    "6s>4M:1 6s>b6M:1 7d>6d:1 7d>b7d:1 7m>3m:1 b2M>5s:1 b2M>b6M:1 b3M>1s:1 b6M>1s:1 b6M>4M:1 "
    "b6M>6m:1 b6M>b3M:1 b7M>1m:1 b7M>4m:1 b7M>5d:1 b7d>6m:1 b7d>b3M:1";

const char* const minorTransitions =
    "5m>1m:67 1m>6M:66 1m>7p:61 6M>1m:61 1m>4m:59 1m>5m:54 4m>1m:53 5m>6M:44 6M>5m:43 7p>1m:37 "
    "6M>7p:33 7p>6M:31 3M>1m:28 6M>4m:27 1m>3M:26 4m>6M:22 3M>6M:20 7p>4m:20 4m>5m:17 4m>3M:15 "
    "5a>1m:15 5m>4m:14 5d>1m:13 6M>3M:13 1m>b2M:9 7p>3M:9 b2M>1m:9 1m>4d:8 3M>4m:8 6M>4d:8 "
    "1m>7m:7 3M>5m:7 3M>7p:7 4d>1m:7 4d>6M:7 4m>5a:7 6M>5s:7 7p>5m:7 2m>6M:6 3M>2m:6 "
    "4m>5d:6 4m>7p:6 4s>3M:6 1m>5d:5 1m>5s:5 6M>4s:5 b2m>1m:5 2m>3M:4 5s>1m:4 6M>5a:4 "
    "6M>5d:4 6M>7s:4 6M>b2M:4 1m>2h:3 1m>b2m:3 1s>1m:3 1s>5m:3 3M>b2M:3 4d>7p:3 4m>7s:3 "
    "4m>b2M:3 5m>3M:3 5m>4d:3 6M>1s:3 7p>4d:3 7m>6M:3 7s>1m:3 7s>6M:3 b2M>2m:3 b2d>1m:3 "
    "1m>1s:2 1m>2m:2 1m>4s:2 1m>5a:2 1m>7s:2 2h>4m:2 2m>1m:2 2m>5a:2 4d>3M:2 4d>4m:2 "
    "4s>b2m:2 5d>4m:2 5m>1s:2 5m>7p:2 5m>7s:2 5s>5d:2 5s>5m:2 5s>6M:2 6M>7m:2 6m>5a:2 "
    "7m>4m:2 7m>6m:2 7s>3M:2 7s>5a:2 7s>5m:2 7s>5s:2 b2M>4m:2 b2M>6M:2 1s>4d:1 1s>4m:1 "
    "1s>6M:1 1s>7s:1 2h>1m:1 2h>3M:1 2h>5a:1 2h>5d:1 2h>5m:1 2m>5m:1 2m>5s:1 2m>b2d:1 "
    "2m>b2m:1 3M>2h:1 3M>5d:1 3M>7m:1 4d>2h:1 4d>5m:1 4d>5s:1 4d>7s:1 4d>b2M:1 4m>1s:1 "
    "4m>2h:1 4m>2m:1 4m>6m:1 4m>b2d:1 4s>1m:1 5d>3M:1 5d>6M:1 5m>2m:1 5m>5s:1 5m>b2M:1 "
    "5m>b2d:1 6M>2h:1 6m>1m:1 7p>5d:1 7p>5s:1 7p>7s:1 7m>1m:1 7s>4m:1 7s>7p:1 b2M>1s:1 "
    "b2M>3M:1 b2m>b2M:1";

// Library 1 adds these, from real house, disco and R&B progressions (see latestLibrary).
const char* const majorTransitionsLibrary1 =
    "6m>7d:2 b5m>3m:1 1M>b5m:1 7d>6m:1 b3M>b5M:1 b5M>6M:1 6M>1M:1 4M>b7M:1 4m>4M:1 5d>b6p:1 b6p>5m:1 5m>5d:1";

const char* const minorTransitionsLibrary1 =
    "7m>3M:1 3M>1p:1 1p>4m:1 6m>4m:1 1m>6m:1 1m>3m:1 3m>7m:1 2m>b7m:1 b7m>1m:1 6M>2m:1 2m>5d:1 3M>2p:1 2p>5m:1";

// Library 2 adds only moves the tables don't have yet, so what Variation prefers stays as it was.
const char* const majorTransitionsLibrary2 =
    "1M>2s:2 5p>1M:2 5p>4M:2 1M>5p:1 2m>5p:1 2s>2m:1 2s>4M:1 4M>5p:1 5p>6m:1 6m>5p:1";

const char* const minorTransitionsLibrary2 =
    "3M>7s:1 4m>5s:1";

struct TransitionTable
{
    struct Transition { juce::String from, to; int count; };
    std::vector<Transition> transitions;
    juce::StringArray chords;

    explicit TransitionTable (std::initializer_list<const char*> texts)
    {
        for (const auto* text : texts)
        {
            for (const auto& entry : juce::StringArray::fromTokens (text, " ", ""))
            {
                const auto from = entry.upToFirstOccurrenceOf (">", false, false);
                transitions.push_back ({ from, entry.fromFirstOccurrenceOf (">", false, false).upToFirstOccurrenceOf (":", false, false),
                                         entry.fromFirstOccurrenceOf (":", false, false).getIntValue() });
                chords.addIfNotAlreadyThere (from);
            }
        }
    }

    int count (const juce::String& from, const juce::String& to) const
    {
        for (const auto& t : transitions)
            if (t.from == from && t.to == to)
                return t.count;
        return 0;
    }
};

const TransitionTable& transitionTable (bool minor, int library)
{
    static const TransitionTable major { majorTransitions }, minorTable { minorTransitions };
    static const TransitionTable major1 { majorTransitions, majorTransitionsLibrary1 };
    static const TransitionTable minor1 { minorTransitions, minorTransitionsLibrary1 };
    static const TransitionTable major2 { majorTransitions, majorTransitionsLibrary1, majorTransitionsLibrary2 };
    static const TransitionTable minor2 { minorTransitions, minorTransitionsLibrary1, minorTransitionsLibrary2 };
    if (library >= 2)
        return minor ? minor2 : major2;
    if (library >= 1)
        return minor ? minor1 : major1;
    return minor ? minorTable : major;
}

// Variation, learned from real progressions: a chord may become one that they play after the
// chord before it and before the chord after it, picked by how often both happen. A chord from
// outside the scale counts a third, so the loop keeps its key. The first chord and the tonic
// stay: they are home. A chord keeps its length. In minor only one chord is a V with the
// leading tone.
void substitute (juce::StringArray& tokens, Dice& dice, float amount, const Scale& scale, int library)
{
    const auto minor = hasMinorTonic (scale);
    const auto& table = transitionTable (minor, library);
    const auto hasLeadingTone = [minor] (const juce::String& token) { return minor && (token == "5d" || token == "5a"); };
    const auto size = tokens.size();

    for (int i = 0; i < maxProgression; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        if (i == 0 || i >= size || u0 >= amount || tokens[i].startsWithChar ('1'))
            continue;

        const auto current = baseToken (tokens[i]);
        const auto previous = baseToken (tokens[i - 1]);
        const auto next = baseToken (tokens[(i + 1) % size]);

        auto leadingToneElsewhere = false;
        for (int k = 0; k < size; ++k)
            leadingToneElsewhere = leadingToneElsewhere || (k != i && hasLeadingTone (baseToken (tokens[k])));

        std::array<int, 64> weights {};
        auto total = 0;
        for (int c = 0; c < juce::jmin (table.chords.size(), (int) weights.size()); ++c)
        {
            const auto& candidate = table.chords[c];
            if (candidate == current || candidate == previous || candidate == next
                || (leadingToneElsewhere && hasLeadingTone (candidate)))
                continue;

            ChordShape shape;
            const auto borrowed = parseChordToken (candidate, scale, shape) && shape.borrowed;
            weights[(size_t) c] = table.count (previous, candidate) * table.count (candidate, next) * (borrowed ? 1 : 3);
            total += weights[(size_t) c];
        }

        if (total == 0)
            continue;

        auto target = u1 * (float) total;
        for (int c = 0; c < (int) weights.size(); ++c)
        {
            target -= (float) weights[(size_t) c];
            if (weights[(size_t) c] > 0 && target < 0.0f)
            {
                tokens.set (i, table.chords[c] + tokens[i].fromFirstOccurrenceOf ("/", true, false));
                break;
            }
        }
    }
}

// --- Voicings ------------------------------------------------------------------------

constexpr int bit (Tone t) noexcept { return 1 << (int) t; }

// The tones that sound, by richness: the triad, then the 7th, the 9th, and an 11th (on minor
// chords) or a 13th on top.
int chooseTones (const ChordShape& c, int richness)
{
    auto has = [&c] (Tone t) { return c.tones[(size_t) t] >= 0; };

    auto mask = bit (rootTone) | bit (third) | bit (fifth);
    if (richness >= 1 && has (seventh))
        mask |= bit (seventh);
    if (richness >= 2 && has (ninth))
        mask |= bit (ninth);

    if (richness >= 3)
    {
        if (c.tones[third] == 3 && has (eleventh))
            mask |= bit (eleventh);
        else if (has (thirteenth))
            mask |= bit (thirteenth);
        else if (has (eleventh))
            mask |= bit (eleventh);
    }
    return mask;
}

struct Voiced
{
    int num = 0;
    std::array<int, maxChordNotes> notes {};

    int top() const noexcept    { return num > 0 ? notes[(size_t) num - 1] : 0; }
    int bottom() const noexcept { return num > 0 ? notes[0] : 0; }

    double mean() const noexcept
    {
        auto sum = 0.0;
        for (int i = 0; i < num; ++i)
            sum += notes[(size_t) i];
        return num > 0 ? sum / num : 0.0;
    }
};

// How far the voices move from one chord to the next: each note to the nearest note of the
// other chord, both ways, so chords of different sizes compare.
double movement (const Voiced& from, const Voiced& to) noexcept
{
    auto nearest = [] (int note, const Voiced& others)
    {
        auto best = 128;
        for (int i = 0; i < others.num; ++i)
            best = juce::jmin (best, std::abs (note - others.notes[(size_t) i]));
        return best;
    };

    auto total = 0.0;
    for (int i = 0; i < to.num; ++i)
        total += nearest (to.notes[(size_t) i], from);
    for (int i = 0; i < from.num; ++i)
        total += nearest (from.notes[(size_t) i], to);
    return total * 0.5;
}

/*  Right-hand voicings from real progressions, the most common per quality (m, M, d, s, a, h as
    in the progressions): semitones above the chord's root, lowest first. "m:3,7,10,14" is a
    rootless m9 (b3 5 b7 9), "s:10,14,17,21" the 9sus4 that sounds like IV over V.
*/
const char* const voicingShapes =
    "m:0,3,7,10,14 m:0,3,7,10 m:3,7,10,14 m:10,14,15,19 m:2,3,7,10 m:7,10,15 M:0,4,7,11 M:7,11,16 "
    "M:4,7,11,14 M:0,4,7,11,14 M:2,4,7,11 M:4,7,11 d:7,10,16 d:10,14,16,19 d:4,10,14,19 d:10,14,16,21 "
    "d:0,4,7,10 d:9,10,14,16 s:10,14,17 s:10,14,17,21 s:0,7,10,17 s:0,7,10,14,17 s:10,14,17,21,24 s:0,5,7,10 "
    "a:0,4,8,10,15 a:4,8,10,15 a:0,8,10,16 a:8,10,13,16 h:0,3,6,10 h:6,10,15";

// Library 2 adds open soul voicings: the root under a seventh and a third, the top of the chord spread.
const char* const voicingShapesLibrary2 =
    "m:0,7,10,15 m:0,10,15,19 m:0,10,14,15,19 M:0,7,11,16 M:0,11,16,19 M:0,11,14,16,19 M:11,14,16,19 d:10,12,16,19";

char qualityOf (const ChordShape& c) noexcept
{
    const auto& t = c.tones;
    if (t[third] == 5) return 's';
    if (t[fifth] == 8) return 'a';
    if (t[third] == 3) return t[fifth] == 6 ? 'h' : 'm';
    if (t[seventh] < 0) return 'p';
    return mod12 (t[seventh]) == 11 ? 'M' : 'd';
}

// The tone of the chord an interval above its root is, or -1 when the chord doesn't have it.
int toneOf (const ChordShape& c, int interval) noexcept
{
    for (int t = 0; t < numTones; ++t)
        if (c.tones[(size_t) t] >= 0 && mod12 (c.tones[(size_t) t]) == mod12 (interval))
            return t;
    return -1;
}

// The right hand: every inversion in close position and, with four notes or more, its drop 2
// (the second voice from the top an octave down, the open sound of a lot of lo-fi keys), and
// the voicings of real progressions that fit the chord and the richness. The one that moves
// least from the chord before and sits around the centre wins, with a little of the seed to
// decide between voicings that fit about as well; a real voicing gets a small head start.
// voicing limits the shapes (see Settings::voicing; 0 = all); avoid is a voicing the result should
// differ from, the same chord in the round before.
Voiced voiceRightHand (const LoopChord& chord, bool withRoot, int centre, int richness, const Voiced* previous, juce::Random& jitter, int library,
                       int voicing = 0, const Voiced* avoid = nullptr)
{
    std::array<int, numTones> pcs {};
    auto numPcs = 0;
    auto playedTones = 0;

    for (int t = 0; t < numTones; ++t)
        playedTones += ((chord.toneMask >> t) & 1) != 0 ? 1 : 0;

    for (int t = 0; t < numTones; ++t)
    {
        if (((chord.toneMask >> t) & 1) == 0)
            continue;
        if (t == rootTone && ! withRoot)
            continue;
        // Five tones are too many for one hand: the fifth goes first.
        if (t == fifth && playedTones - (withRoot ? 0 : 1) > (chord.pin >= 0 ? maxChordNotes : 4))
            continue;

        pcs[(size_t) numPcs++] = mod12 (chord.root + chord.shape.tones[(size_t) t]);
    }

    std::sort (pcs.begin(), pcs.begin() + numPcs);
    numPcs = juce::jmin (numPcs, maxChordNotes);

    Voiced best;
    auto bestCost = std::numeric_limits<double>::max();

    auto consider = [&] (Voiced v, double headStart)
    {
        // Into the octave whose middle is nearest the centre.
        const auto shift = 12 * (int) std::round ((centre - v.mean()) / 12.0);
        for (int i = 0; i < v.num; ++i)
            v.notes[(size_t) i] += shift;

        for (const auto octave : { -12, 0, 12 })
        {
            auto candidate = v;
            for (int i = 0; i < candidate.num; ++i)
                candidate.notes[(size_t) i] += octave;

            if (candidate.bottom() < 24 || candidate.top() > 120)
                continue;

            auto cost = 0.09 * std::abs (candidate.mean() - centre) + jitter.nextFloat() * 0.9 - headStart;
            cost += 0.3 * juce::jmax (0, (centre - 7) - candidate.bottom()); // close thirds low down are mud
            cost += 0.3 * juce::jmax (0, candidate.top() - (centre + 10));   // leave room for the melody

            for (int i = 1; i < candidate.num; ++i)
                if (candidate.notes[(size_t) i] - candidate.notes[(size_t) i - 1] == 1)
                    cost += i == candidate.num - 1 ? 1.2 : 0.3; // a semitone at the top sounds wrong, inside it is colour

            if (previous != nullptr && previous->num > 0)
                cost += 0.18 * movement (*previous, candidate);

            if (avoid != nullptr && avoid->num == candidate.num
                && std::equal (candidate.notes.begin(), candidate.notes.begin() + candidate.num, avoid->notes.begin()))
                cost += 2.5;

            if (cost < bestCost)
            {
                bestCost = cost;
                best = candidate;
            }
        }
    };

    for (int inversion = 0; inversion < numPcs; ++inversion)
    {
        Voiced close;
        close.num = numPcs;
        auto note = 48 + pcs[(size_t) inversion];
        for (int i = 0; i < numPcs; ++i)
        {
            if (i > 0)
            {
                const auto pc = pcs[(size_t) ((inversion + i) % numPcs)];
                auto step = mod12 (pc - note);
                note += step == 0 ? 12 : step;
            }
            close.notes[(size_t) i] = note;
        }
        if (voicing == 0 || voicing == 1)
            consider (close, 0.0);

        if (numPcs >= 4 && (voicing == 0 || voicing == 2))
        {
            auto drop = close;
            drop.notes[(size_t) numPcs - 2] -= 12;
            std::sort (drop.notes.begin(), drop.notes.begin() + numPcs);
            consider (drop, 0.0);
        }

        // Open: the second voice from the top an octave down, and with four notes the second from the
        // bottom as well, so the hand spreads over more than an octave.
        if (numPcs >= 3 && voicing == 3)
        {
            auto open = close;
            open.notes[(size_t) numPcs - 2] -= 12;
            if (numPcs >= 4)
                open.notes[(size_t) numPcs - 4] -= 12;
            std::sort (open.notes.begin(), open.notes.begin() + numPcs);
            consider (open, 0.0);
        }
    }

    // Real voicings: every note a tone of the chord, the third (or the 4th of a sus) and the 7th
    // in it, the root when there is no left hand, and no more tensions than the richness allows.
    if (chord.pin < 0 && richness >= 1 && (voicing == 0 || voicing == 4))
    {
        const auto quality = juce::String::charToString ((juce::juce_wchar) qualityOf (chord.shape));
        auto shapes = juce::StringArray::fromTokens (voicingShapes, " ", "");
        if (library >= 2)
            shapes.addTokens (voicingShapesLibrary2, " ", "");

        for (const auto& entry : shapes)
        {
            if (entry.upToFirstOccurrenceOf (":", false, false) != quality)
                continue;

            Voiced v;
            auto tensions = 0, tones = 0;
            auto fits = true;
            for (const auto& interval : juce::StringArray::fromTokens (entry.fromFirstOccurrenceOf (":", false, false), ",", ""))
            {
                const auto tone = toneOf (chord.shape, interval.getIntValue());
                fits = fits && tone >= 0 && v.num < maxChordNotes;
                if (! fits)
                    break;

                tones |= 1 << tone;
                tensions += tone >= ninth ? 1 : 0;
                v.notes[(size_t) v.num++] = 48 + mod12 (chord.root) + interval.getIntValue();
            }

            fits = fits && (tones & bit (third)) != 0 && (tones & bit (seventh)) != 0 && tensions <= richness - 1
                   && (! withRoot || (tones & bit (rootTone)) != 0);
            if (fits)
                consider (v, 0.6);
        }
    }

    // Nothing of the wanted shape fits this chord: the best of everything plays.
    if (best.num == 0 && voicing != 0)
        return voiceRightHand (chord, withRoot, centre, richness, previous, jitter, library, 0, avoid);

    return best;
}

// The left hand, an octave or two under the centre and always below the right hand.
void voiceBass (LoopChord& chord, BassMode mode, int centre)
{
    chord.numBass = 0;
    if (mode == BassMode::off)
        return;

    const auto rightHandBottom = chord.numNotes > 0 ? chord.notes[0] : 128;
    const auto low = juce::jmax (12, centre - 24);
    auto root = low + mod12 (chord.root - low);

    // Two octaves down the keyboard runs out: the bass goes lower still, or leaves it to the chord.
    if (root >= rightHandBottom)
        root -= 12;
    if (root < 0 || root >= rightHandBottom)
        return;

    chord.bass[0] = root;
    chord.numBass = 1;

    const auto& t = chord.shape.tones;
    auto second = -1;
    if (mode == BassMode::rootFifth)
        second = root + t[fifth];
    else if (mode == BassMode::octaves)
        second = root + 12;
    else if (mode == BassMode::shell)
        second = root + (((chord.toneMask >> (int) seventh) & 1) != 0 ? t[seventh] : t[third] + 12); // root and 7th, or a tenth

    if (second > root && second < rightHandBottom)
        chord.bass[(size_t) chord.numBass++] = second;
}

// --- Rhythm --------------------------------------------------------------------------

// How well a new hit at step i fits the groove of the bar, 0..1. A fill keeps a 16th of air
// around every hit and lands where the bar already invites one: the same place in its other
// half, then the off-beat 8ths, then the beats.
template <typename IsHit>
float fillWeight (const Bar& bar, int i, IsHit isHit)
{
    const auto at = [&] (int step) { return isHit (bar[(size_t) ((step + stepsPerBar) % stepsPerBar)]); };

    if (at (i - 1) || at (i + 1))
        return 0.0f;
    if (at (i + stepsPerBar / 2))
        return 0.8f;
    if (i % 4 == 2)
        return 0.6f;
    if (i % 4 == 0)
        return 0.35f;
    return 0.0f;
}

bool hasDigits (const Bar& bar) noexcept
{
    return std::any_of (bar.begin(), bar.end(), isDigit);
}

// A removed hit takes its held steps with it.
void removeHit (Bar& bar, int i) noexcept
{
    bar[(size_t) i] = '.';
    for (int k = i + 1; k < stepsPerBar && bar[(size_t) k] == '-'; ++k)
        bar[(size_t) k] = '.';
}

// Variation of the comping: trades hits for ghosts and back, moves an arpeggio note to its
// neighbour, drops the odd off-beat or adds one where the groove has room. The one stays.
void mutateChords (Bar& bar, Dice& dice, float amount)
{
    const auto arpeggio = hasDigits (bar);

    for (int i = 0; i < stepsPerBar; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        auto& c = bar[(size_t) i];

        if (i == 0)
            continue;

        if (isDigit (c) && u0 < amount * 0.6f)
            c = (char) juce::jlimit ((int) '1', (int) '6', c + (u1 < 0.5f ? -1 : 1));
        else if ((c == 'x' || c == 'g') && u0 < amount * 0.5f)
            c = c == 'x' ? 'g' : 'x';
        else if (c == 'x' && i % 4 != 0 && u0 < amount * 0.7f && u1 < 0.3f)
            removeHit (bar, i);
        else if (c == '.' && u0 < amount * 0.5f * fillWeight (bar, i, isChordHit))
            c = arpeggio ? (char) ('1' + (int) (u1 * 4.0f)) : (u1 < 0.5f ? 'g' : 'x');
    }
}

// Density: removes chord hits below 50 % (the bar's first one stays) and adds some above, where
// the groove has room: into the rests, and softer re-strikes of a held chord.
void shapeChords (Bar& bar, Dice& dice, float density)
{
    const auto d = density - 0.5f;
    const auto arpeggio = hasDigits (bar);
    auto first = true;

    for (int i = 0; i < stepsPerBar; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        auto& c = bar[(size_t) i];

        if (isChordHit (c))
        {
            const auto keep = first;
            first = false;
            if (! keep && u0 < -d * 2.0f)
                removeHit (bar, i);
        }
        else if ((c == '.' || c == '-') && d > 0.0f
                 && u0 < d * 2.0f * fillWeight (bar, i, isChordHit) * (c == '-' ? 0.7f : 1.0f))
        {
            c = arpeggio ? (char) ('1' + (int) (u1 * 4.0f)) : (u1 < 0.6f || c == '-' ? 'g' : 'x');
        }
    }
}

// Variation of a melody rhythm: a note moves to a neighbouring rest or turns into a passing
// note, a rest gets a note. The first note stays.
void mutateMelody (Bar& bar, Dice& dice, float amount)
{
    auto first = -1;
    for (int i = 0; i < stepsPerBar && first < 0; ++i)
        if (isMelodyHit (bar[(size_t) i]))
            first = i;

    for (int i = 0; i < stepsPerBar; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        auto& c = bar[(size_t) i];

        if (i == first)
            continue;

        if (c == 'x' && u0 < amount * 0.4f)
            c = 'g';
        else if (c == 'x' && u0 < amount * 0.7f && i + 1 < stepsPerBar && bar[(size_t) i + 1] == '.' && u1 < 0.5f)
        {
            // The moved note is not moved again; its dice are rolled anyway.
            c = '.';
            bar[(size_t) i + 1] = 'x';
            dice.roll();
            dice.roll();
            ++i;
        }
        else if (c == '.' && u0 < amount * 0.6f * fillWeight (bar, i, isMelodyHit))
            c = 'x';
    }
}

// The Melody knob: below 50 % notes go (the first one last), above it rests fill.
void shapeMelody (Bar& bar, Dice& dice, float melody)
{
    const auto d = melody - 0.5f;
    auto first = true;

    for (int i = 0; i < stepsPerBar; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        auto& c = bar[(size_t) i];

        if (isMelodyHit (c))
        {
            const auto keep = first && melody > 0.15f;
            first = false;
            if (! keep && u0 < -d * 2.0f)
                removeHit (bar, i);
        }
        else if (c == '.' && d > 0.0f && u0 < d * 1.6f * fillWeight (bar, i, isMelodyHit))
        {
            c = u1 < 0.7f ? 'x' : 'g';
        }
    }
}

// The Energy knob changes how fast the melody moves, not how much it plays. Below 50 % the
// off-beat notes are tied into the note before and the passing notes go, so the tune slows into
// longer notes. Above 50 % rests and held tails fill with 8th notes and then soft 16ths, but
// the tail of an accented note (X) stays long. Both ends are exact: at 100 % every step is a
// note, at 0 % each chord (slotSteps long, or the bar when a chord lasts longer) has one held
// note, on its first step.
void applyEnergy (Bar& bar, Dice& dice, float energy, int barSteps, int slotSteps)
{
    const auto amount = juce::jlimit (0.0f, 1.0f, std::abs (energy - 0.5f) * 2.0f);
    if (amount <= 0.0f)
        return;

    const auto extreme = amount >= 0.98f;
    const auto slow = energy < 0.5f;

    // A bar the Melody knob left empty stays empty.
    if (extreme && slow && std::any_of (bar.begin(), bar.begin() + barSteps, isMelodyHit))
    {
        const auto window = juce::jlimit (1, barSteps, slotSteps);
        for (int i = 0; i < barSteps; ++i)
            bar[(size_t) i] = i % window == 0 ? 'X' : '-';
        return;
    }

    auto first = -1;
    for (int i = 0; i < barSteps && first < 0; ++i)
        if (isMelodyHit (bar[(size_t) i]))
            first = i;

    auto longNote = false; // inside the hold of an accented note
    for (int i = 0; i < barSteps; ++i)
    {
        const auto u = dice.roll();
        auto& c = bar[(size_t) i];
        const auto previous = i > 0 ? bar[(size_t) i - 1] : '.';
        longNote = c == 'X' || (longNote && c == '-');

        if (slow)
        {
            if (i == first || ! isMelodyHit (c) || c == 'X')
                continue;

            const auto weak = i % 4 != 0;
            const auto chance = c == 'g' ? juce::jmin (1.0f, amount * 1.5f)
                                         : (weak ? juce::jmin (1.0f, amount * 1.3f) : juce::jmax (0.0f, amount - 0.4f) * 1.7f);
            if (u < chance)
                c = previous == '.' ? '.' : '-';
        }
        else if (extreme)
        {
            if (! isMelodyHit (c))
                c = i % 2 == 0 ? 'x' : 'g';
        }
        else if (! longNote && (c == '.' || c == '-') && first >= 0 && i > first)
        {
            if (i % 2 == 0 && u < juce::jmin (1.0f, amount * 1.1f))
                c = 'x';
            else if (i % 2 == 1 && amount > 0.3f && u < (amount - 0.3f) / 0.7f && isMelodyHit (previous))
                c = 'g';
        }
    }
}

// Energy on the comping, as on the melody: how often the chord is struck, not which chord.
// Below 50 % the off-beat hits are tied into the chord before (never across a chord change), so
// the hand holds longer chords. Above 50 % rests and held tails fill with re-strikes on the 8ths,
// then soft ones on the 16ths; an arpeggio goes on with its next note instead. The tail of an
// accented chord (X) and a push into the next chord (n) stay. Both ends are exact: at 0 % each
// chord is one held hit where it starts, at 100 % every step is a hit. barStart is the bar's
// first step in the loop, so the chord changes are found where they are.
void applyChordEnergy (Bar& bar, Dice& dice, float energy, int barSteps, int slotSteps, int barStart)
{
    const auto amount = juce::jlimit (0.0f, 1.0f, std::abs (energy - 0.5f) * 2.0f);
    if (amount <= 0.0f)
        return;

    const auto extreme = amount >= 0.98f;
    const auto slow = energy < 0.5f;
    const auto window = juce::jmax (1, slotSteps);
    const auto isChangeAt = [&] (int i) { return (barStart + i) % window == 0; };

    if (extreme && slow)
    {
        for (int i = 0; i < barSteps; ++i)
            bar[(size_t) i] = i == 0 || isChangeAt (i) ? 'x' : '-';
        return;
    }

    const auto arpeggio = hasDigits (bar);
    auto first = -1;
    for (int i = 0; i < barSteps && first < 0; ++i)
        if (isChordHit (bar[(size_t) i]))
            first = i;

    auto lastHit = -1;     // the hit the step belongs to, in this bar
    auto lastDigit = '1';  // where the arpeggio is
    auto longChord = false; // inside the hold of an accented chord
    for (int i = 0; i < barSteps; ++i)
    {
        const auto u = dice.roll();
        auto& c = bar[(size_t) i];
        const auto previous = i > 0 ? bar[(size_t) i - 1] : '.';
        longChord = c == 'X' || (longChord && c == '-');

        if (slow)
        {
            if (isChordHit (c) && i != first && c != 'X' && c != 'n' && ! isChangeAt (i))
            {
                const auto weak = i % 4 != 0;
                const auto chance = c == 'g' || isDigit (c) ? juce::jmin (1.0f, amount * 1.5f)
                                                            : (weak ? juce::jmin (1.0f, amount * 1.3f) : juce::jmax (0.0f, amount - 0.4f) * 1.7f);
                if (u < chance)
                {
                    // The chord before rings on through the rest between them, unless a change lies between.
                    const auto tie = lastHit >= 0 && bar[(size_t) lastHit] != 'n';
                    c = tie ? '-' : '.';
                    for (int k = i - 1; tie && k > lastHit; --k)
                        bar[(size_t) k] = '-';
                    continue;
                }
            }
        }
        else if (extreme)
        {
            if (! isChordHit (c))
                c = arpeggio ? (char) ('1' + (lastDigit - '1' + 1) % 4) : (i % 2 == 0 ? 'x' : 'g');
        }
        else if (! longChord && (c == '.' || c == '-') && first >= 0 && i > first && previous != 'n')
        {
            const auto next = arpeggio ? (char) ('1' + (lastDigit - '1' + 1) % 4) : 'g';
            if (i % 2 == 0 && u < juce::jmin (1.0f, amount * 1.1f))
                c = arpeggio ? next : (amount > 0.5f ? 'x' : 'g');
            else if (i % 2 == 1 && amount > 0.3f && u < (amount - 0.3f) / 0.7f && isChordHit (previous))
                c = next;
        }

        if (isChordHit (c))
        {
            lastHit = i;
            if (isDigit (c))
                lastDigit = c;
        }
        if (isChangeAt (i))
            lastHit = isChordHit (c) ? i : -1; // a held chord never rings into the next one
    }
}

// Energy on the left hand, so it moves with the rest instead of dropping out. Below 50 % the hits
// between chord changes are tied into the note before, so the bass holds longer roots; at 0 % it
// plays one held root per chord and bar. Above 50 % the rests fill with 8ths, the off-beats an
// octave up, until every 8th is played at 100 %. Runs before every change gets its root.
void applyBassEnergy (Bar& bar, Dice& dice, float energy, int barSteps, int slotSteps, int barStart)
{
    const auto amount = juce::jlimit (0.0f, 1.0f, std::abs (energy - 0.5f) * 2.0f);
    if (amount <= 0.0f)
        return;

    const auto slow = energy < 0.5f;
    const auto window = juce::jmax (1, slotSteps);
    const auto isChangeAt = [&] (int i) { return i == 0 || (barStart + i) % window == 0; };

    if (slow && amount >= 0.98f)
    {
        for (int i = 0; i < barSteps; ++i)
            bar[(size_t) i] = isChangeAt (i) ? 'x' : '-';
        return;
    }

    for (int i = 0; i < barSteps; ++i)
    {
        const auto u = dice.roll();
        auto& c = bar[(size_t) i];
        const auto previous = i > 0 ? bar[(size_t) i - 1] : '.';

        if (slow)
        {
            // A push into the next chord goes last.
            if (! isBassHit (c) || isChangeAt (i) || (c == 'n' && amount < 0.8f))
                continue;

            const auto weak = i % 4 != 0;
            const auto chance = weak ? juce::jmin (1.0f, amount * 1.3f) : juce::jmax (0.0f, amount - 0.3f) * 1.5f;
            if (u < chance)
                c = previous == '.' ? '.' : '-';
        }
        else if ((c == '.' || c == '-') && i % 2 == 0 && previous != 'n' && u < amount)
        {
            c = i % 4 == 2 ? 'o' : 'x';
        }
    }
}

// --- Melody --------------------------------------------------------------------------

// The shape of a motif, in scale steps. Before library 2, one random move per step of the bar:
// mostly steps, some thirds, the odd leap, rising in the first half and falling in the second. A
// bar only heard the moves on the steps that had a note, so a shape couldn't survive a new rhythm.
// From library 2 on, one move per note of the bar, from a figure real melodies share (see
// Sketches.cpp), so the same figure plays over any rhythm.
using Contour = std::array<int, stepsPerBar>;

int moveIndex (const Settings& s, int step, int noteInBar) noexcept
{
    return s.library >= 2 ? noteInBar : step;
}

Contour contourFromFigure (const juce::String& figure)
{
    Contour moves {};
    const auto notes = figure.length();
    for (int k = 1; k < stepsPerBar; ++k)
        moves[(size_t) k] = (figure[k % notes] - '0') - (figure[(k - 1) % notes] - '0');
    return moves;
}

Contour makeContour (Dice& dice, const Settings& s)
{
    const auto& figures = styleFor (s).contours;
    if (s.library >= 2 && ! figures.empty())
        return contourFromFigure (figures[(size_t) dice.pick (figures.size())]);

    Contour moves {};
    for (int i = 0; i < stepsPerBar; ++i)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        const auto size = u0 < 0.12f ? 0 : (u0 < 0.62f ? 1 : (u0 < 0.87f ? 2 : (u0 < 0.95f ? 3 : 4)));
        const auto up = u1 < (i < stepsPerBar / 2 ? 0.62f : 0.36f);
        moves[(size_t) i] = up ? size : -size;
    }
    return moves;
}

// The motif's answer to itself: the same shape with a few moves turned around.
Contour varyContour (Contour moves, Dice& dice, float amount)
{
    for (auto& m : moves)
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        if (u0 < amount)
            m = u1 < 0.5f ? -m : m + (u1 < 0.75f ? 1 : -1);
    }
    return moves;
}

// Pitches by scale degree: degree 0 is the key's root in the octave of the centre, 7 one
// octave up. Works with negative degrees too.
struct MelodyScale
{
    const Scale& scale;
    int base; // MIDI note of degree 0

    int midiOf (int degree) const noexcept
    {
        const auto octave = degree >= 0 ? degree / numDegrees : -((numDegrees - 1 - degree) / numDegrees);
        const auto index = degree - octave * numDegrees;
        return base + scale.steps[(size_t) index] + 12 * octave;
    }

    bool allowed (int degree) const noexcept
    {
        const auto index = ((degree % numDegrees) + numDegrees) % numDegrees;
        return ((scale.melodyDegrees >> index) & 1) != 0;
    }
};

// How well a pitch fits a chord as a melody note: 0 for the root, third and fifth, a little
// more for a 7th or a 9th, a lot for anything else.
float chordToneCost (const LoopChord& chord, int pitch, bool ending)
{
    const auto interval = mod12 (pitch - chord.root);
    const auto& t = chord.shape.tones;

    if (interval == 0)
        return ending ? -0.6f : 0.0f;
    if (interval == mod12 (t[third]))
        return ending ? -0.3f : 0.0f;
    if (interval == mod12 (t[fifth]))
        return 0.1f;

    for (const auto tone : { seventh, ninth })
        if (t[(size_t) tone] >= 0 && interval == mod12 (t[(size_t) tone]))
            return ending ? 1.0f : 0.4f;

    return 10.0f;
}

bool inChord (const LoopChord& chord, int pitch)
{
    return chordToneCost (chord, pitch, false) < 5.0f;
}

// A melody note a semitone over a note of the chord (or a minor 9th over it) rubs against it for
// as long as both sound. That is the avoid note of a mode: the leading tone of harmonic minor over
// the i chord, whose 7th is a semitone under it.
bool rubsAgainst (const LoopChord& chord, int pitch)
{
    for (int n = 0; n < chord.numNotes; ++n)
    {
        const auto d = pitch - chord.notes[(size_t) n];
        if (d == 1 || d == 13 || d == -1)
            return true;
    }

    for (int n = 0; n < chord.numBass; ++n)
    {
        const auto d = pitch - chord.bass[(size_t) n];
        if (d == 1 || d == 13)
            return true;
    }
    return false;
}

// How a chord's root is spelled: a lowered or raised degree (bVII, bII) keeps its accidental
// whatever the key, else the key's own.
bool spellsWithFlats (const ChordShape& shape, bool keyUsesFlats) noexcept
{
    return shape.accidental != 0 ? shape.accidental < 0 : keyUsesFlats;
}

struct MelodyBar
{
    Bar rhythm;
    Contour moves;
    bool answer = false; // its last note resolves
};

// Who plays a bar of melody: the melody or a lane, and the seed of its notes' dice. The melody
// and the lanes over it stay above the right hand; a lane in the tenor sits among the chords.
struct Voice
{
    Part part = Part::melody;
    int seed = 1;
    bool aboveChords = true;
};

// How much a lane's note over [from, to) gets in the way of the melody and the lanes written
// before it: the same key, or a semitone, a major 7th or a minor 9th from one that sounds. A lane
// among the chords also keeps off the keys of the chord.
float laneCost (const Loop& loop, const Voice& voice, int pitch, float from, float to, const LoopChord& chord)
{
    auto cost = 0.0f;
    for (int i = 0; i < loop.numNotes; ++i)
    {
        const auto& other = loop.notes[(size_t) i];
        if (laneOf (other.part) < 0 || other.part == voice.part || other.start >= to || other.start + other.length <= from)
            continue;

        const auto d = std::abs (pitch - other.pitch);
        if (d == 0)
            cost += 3.0f;
        else if (d == 1 || d == 11 || d == 13)
            cost += 2.0f;
    }

    if (! voice.aboveChords)
    {
        for (int n = 0; n < chord.numNotes; ++n)
            cost += chord.notes[(size_t) n] == pitch ? 1.5f : 0.0f;
        for (int n = 0; n < chord.numBass; ++n)
            cost += chord.bass[(size_t) n] == pitch ? 1.5f : 0.0f;
    }
    return cost;
}

// One bar of melody. A motif starts on the chord tone nearest its anchor, so the same motif
// over the next chord comes back as a sequence; an answer goes on from the note before.
// Strong notes (long ones, accents, the downbeats) land on chord tones, the others walk
// the scale, and the melody never dips into the chord under it.
void makeMelody (Loop& loop, const MelodyBar& bar, int barIndex, const MelodyScale& ms, int lowDegree, int highDegree,
                 int anchor, int& degree, bool lastBar, float graceChance, bool octaves, const Settings& s, const Voice& voice)
{
    const auto barSteps = loop.barSteps;
    auto first = true;
    auto lastNote = -1;
    for (int i = barSteps - 1; i >= 0 && lastNote < 0; --i)
        if (isMelodyHit (bar.rhythm[(size_t) i]))
            lastNote = i;

    const auto humanise = juce::jlimit (0.0f, 1.0f, s.humanise);
    auto previousEnd = -10.0f;
    auto previousDegree = degree;
    auto noteInBar = 0;

    for (int i = 0; i < barSteps; ++i)
    {
        const auto c = bar.rhythm[(size_t) i];
        if (! isMelodyHit (c))
            continue;

        const auto step = barIndex * barSteps + i;
        const auto slot = juce::jmin (step / loop.stepsPerSlot, loop.numSlots - 1);
        const auto& chord = loop.chords[(size_t) slot];
        const auto held = juce::jmin (heldFrom (bar.rhythm, i), barSteps - i);
        const auto ending = bar.answer && i == lastNote;
        const auto strong = c == 'X' || held >= 4 || i % 8 == 0 || ending;

        // Where the motif wants to go.
        auto target = first && ! bar.answer ? anchor : degree + bar.moves[(size_t) moveIndex (s, i, noteInBar)];
        ++noteInBar;
        if (target < lowDegree)  target = lowDegree + (lowDegree - target) % 3;
        if (target > highDegree) target = highDegree - (target - highDegree) % 3;

        // The nearest degree that fits: chord tones on strong notes, the melody's scale on all.
        auto best = target;
        auto bestCost = std::numeric_limits<float>::max();
        const auto keepScale = s.library >= 4 && voice.part == Part::melody && ! chord.shape.borrowed;
        for (int offset = -2; offset <= 2; ++offset)
        {
            const auto d = target + offset;
            if (d < lowDegree - 1 || d > highDegree + 1)
                continue;
            if (keepScale && ! ms.allowed (d))
                continue;

            auto cost = (float) std::abs (offset);
            if (! ms.allowed (d))
                cost += strong ? (hasTouch (s) && held >= 8 ? 2.6f : 0.8f) : 2.5f;
            if (strong)
                cost += chordToneCost (chord, ms.midiOf (d), ending && lastBar);
            else if (chord.shape.borrowed && ! inChord (chord, ms.midiOf (d)))
                cost += 1.5f; // over a borrowed chord the scale's own notes may clash
            if (rubsAgainst (chord, ms.midiOf (d)))
                cost += strong ? 2.5f : 1.6f;
            if (d == previousDegree && ! first)
                cost += 0.6f; // repeated notes only now and then
            if (voice.part != Part::melody)
                cost += laneCost (loop, voice, ms.midiOf (d), (float) step, (float) (step + held), chord);

            if (cost < bestCost)
            {
                bestCost = cost;
                best = d;
            }
        }

        degree = best;
        auto pitch = ms.midiOf (degree);

        // A borrowed chord whose tones the scale doesn't have: a strong note takes the nearest one.
        if (strong && bestCost >= 9.0f && ! keepScale)
        {
            for (int k = 1; k <= 2; ++k)
            {
                if (inChord (chord, pitch - k)) { pitch -= k; break; }
                if (inChord (chord, pitch + k)) { pitch += k; break; }
            }
        }

        // Above the right hand, always (but for a lane in the tenor).
        const auto chordTop = chord.numNotes > 0 ? chord.notes[(size_t) chord.numNotes - 1] : 0;
        while (voice.aboveChords && pitch <= chordTop + 1)
        {
            pitch += 12;
            degree += numDegrees;
        }

        juce::Random pick ((juce::int64) voice.seed * 0x9E3779B1LL + step * 7919 + 101);
        const auto u0 = pick.nextFloat(), u1 = pick.nextFloat(), u2 = pick.nextFloat(), u3 = pick.nextFloat();

        const auto base = c == 'X' ? 0.78f : (c == 'g' ? 0.42f : 0.66f);
        Note note;
        note.start    = (float) step + humanise * (u0 - 0.35f) * 0.3f;
        note.length   = ending ? (float) held * 0.98f : juce::jmax (0.5f, (float) held * (0.8f + 0.2f * s.sustain));
        note.velocity = juce::jlimit (0.08f, 1.0f, base * (1.0f + (u1 - 0.5f) * unevenness (s) * 0.7f));
        note.pitch    = juce::jlimit (0, 127, pitch);
        note.channel  = channelFor (voice.part, s.splitChannels);
        note.slot     = slot;
        note.part     = voice.part;

        if (s.library >= 4 && voice.part == Part::melody)
        {
            const auto& performance = moodPerformance (s.style);
            note.start += humanise * performance.melodyDelay * (strong ? 1.5f : 0.8f);
            if (performance.feel == MoodFeel::clockwork)
                note.length *= 0.75f;
        }

        // A grace note into a strong note: a scale step above or a semitone below.
        if (strong && held >= 3 && u2 < graceChance && note.start - previousEnd > 1.0f && step > 0)
        {
            Note grace = note;
            grace.start    = note.start - 0.35f;
            grace.length   = 0.3f;
            grace.velocity = note.velocity * 0.6f;
            auto above = degree + 1;
            if (s.library >= 4 && voice.part == Part::melody)
                while (! ms.allowed (above))
                    ++above;
            grace.pitch    = (s.library >= 4 && voice.part == Part::melody) || u3 < 0.6f
                           ? juce::jlimit (0, 127, ms.midiOf (above)) : note.pitch - 1;
            if (loop.numNotes < maxNotes)
                loop.notes[(size_t) loop.numNotes++] = grace;
        }

        if (loop.numNotes < maxNotes)
            loop.notes[(size_t) loop.numNotes++] = note;

        // The tune in octaves: the same note an octave up, a little softer.
        if (octaves && note.pitch + 12 <= 108 && loop.numNotes < maxNotes)
        {
            auto upper = note;
            upper.pitch += 12;
            upper.velocity *= 0.85f;
            loop.notes[(size_t) loop.numNotes++] = upper;
        }

        previousEnd = note.start + note.length;
        previousDegree = degree;
        first = false;
    }
}

// --- Touch -------------------------------------------------------------------------------

// Where a mood leans inside the bar.
//   beats:    the one, then the middle of the bar, then the other beats; off-beats lighter.
//   backbeat: the second and fourth beat.
//   offBeats: the 8ths between the beats, as a jazz or house player pushes them.
//   even:     hardly anywhere, like a machine or an organ.
enum class Accents { beats, backbeat, offBeats, even };

// How a mood's hands play.
struct Touch
{
    float range;         // how far a phrase swells and fades, as a share of the level
    float accent;        // depth of the accents, 1 = as accentAt writes them
    float accompaniment; // the level of the chords and the left hand while the tune sounds
    Accents accents;
    float rubato;        // how late the last bars of a phrase run, in 16ths, before they catch up
};

const Touch& touchFor (int style)
{
    // The same order as getStyles(). Wide for the piano pieces, narrow for the dance floor.
    static const std::vector<Touch> touches {
        { 0.22f, 1.0f, 0.9f, Accents::beats, 0.12f },         // Study Session
        { 0.28f, 0.8f, 0.86f, Accents::beats, 0.2f },         // Rainy Window
        { 0.24f, 1.0f, 0.88f, Accents::offBeats, 0.0f },      // Dusty Jazz
        { 0.24f, 1.1f, 0.9f, Accents::backbeat, 0.1f },       // Sunday Morning
        { 0.26f, 0.7f, 0.86f, Accents::beats, 0.15f },        // Late Night
        { 0.16f, 1.1f, 0.95f, Accents::backbeat, 0.0f },      // Tape Bounce
        { 0.28f, 1.0f, 0.84f, Accents::beats, 0.2f },         // Montmartre
        { 0.1f, 1.0f, 1.0f, Accents::offBeats, 0.0f },        // House Piano
        { 0.14f, 0.8f, 0.95f, Accents::offBeats, 0.0f },      // Deep House
        { 0.12f, 1.0f, 1.0f, Accents::offBeats, 0.0f },       // Garage Stabs
        { 0.12f, 1.0f, 0.98f, Accents::beats, 0.0f },         // Piano House
        { 0.14f, 0.6f, 0.92f, Accents::even, 0.0f },          // Melodic Techno
        { 0.08f, 0.8f, 1.0f, Accents::even, 0.0f },           // Chicago Stabs
        { 0.18f, 1.0f, 0.95f, Accents::backbeat, 0.0f },      // Soulful House
        { 0.12f, 1.1f, 1.0f, Accents::backbeat, 0.0f },       // Disco House
        { 0.06f, 0.5f, 1.0f, Accents::even, 0.0f },           // Organ House
        { 0.14f, 1.0f, 0.95f, Accents::offBeats, 0.0f },      // Afro House
        { 0.08f, 0.7f, 1.0f, Accents::even, 0.0f },           // Tech Stabs
        { 0.16f, 0.8f, 0.94f, Accents::beats, 0.0f },         // Amapiano
        { 0.26f, 1.0f, 0.88f, Accents::beats, 0.12f },        // Pop Ballad
        { 0.34f, 0.8f, 0.82f, Accents::beats, 0.25f },        // Cinematic
        { 0.22f, 1.4f, 0.86f, Accents::beats, 0.0f },         // Carousel Waltz
        { 0.26f, 0.8f, 0.82f, Accents::beats, 0.12f },        // Ritournelle
        { 0.32f, 0.7f, 0.86f, Accents::beats, 0.3f },         // Breton Coast
        { 0.08f, 0.8f, 0.92f, Accents::even, 0.0f },          // Toy Piano
        { 0.3f, 0.8f, 0.84f, Accents::beats, 0.22f },         // Late Summer
        { 0.34f, 0.6f, 0.78f, Accents::beats, 0.25f },        // Rolling Tide
        { 0.3f, 0.6f, 0.82f, Accents::beats, 0.25f },         // White Room
        { 0.28f, 0.8f, 0.86f, Accents::beats, 0.22f },        // Open Window
        { 0.28f, 1.2f, 0.84f, Accents::beats, 0.1f },         // Rising Light
        { 0.3f, 0.8f, 0.8f, Accents::beats, 0.15f },          // Long Journey
        { 0.28f, 1.1f, 0.9f, Accents::backbeat, 0.1f },       // Gospel
        { 0.18f, 0.8f, 0.86f, Accents::offBeats, 0.0f },      // Bossa Nova
        { 0.34f, 0.7f, 0.82f, Accents::beats, 0.3f },         // Jazz Ballad
        { 0.14f, 0.7f, 0.88f, Accents::even, 0.0f },          // Dark Keys
        { 0.12f, 1.3f, 1.0f, Accents::backbeat, 0.0f },       // Boom Bap
        { 0.4f, 0.8f, 0.74f, Accents::beats, 0.35f },         // Nocturne
        { 0.26f, 1.2f, 0.92f, Accents::backbeat, 0.0f },      // Soul Blues
        { 0.1f, 0.8f, 1.0f, Accents::even, 0.0f },            // Dub Skank
        { 0.34f, 0.5f, 0.84f, Accents::beats, 0.3f },         // Slow Air
    };
    jassert (touches.size() == getStyles().size());
    return touches[(size_t) juce::jlimit (0, (int) touches.size() - 1, style)];
}

// The accent of a step, added to a level of 1.
float accentAt (Accents accents, int inBar, int barSteps) noexcept
{
    const auto waltz = barSteps != stepsPerBar;
    const auto onBeat = inBar % 4 == 0;
    const auto offBeat = inBar % 4 == 2;
    if (accents == Accents::even)
        return inBar == 0 ? 0.03f : 0.0f;
    if (inBar == 0)
        return accents == Accents::beats ? 0.1f : 0.05f;
    if (waltz || accents == Accents::beats)
        return onBeat ? (! waltz && inBar == 8 ? 0.05f : 0.01f) : (offBeat ? -0.03f : -0.07f);
    if (accents == Accents::backbeat)
        return onBeat ? (inBar == 8 ? 0.0f : 0.08f) : (offBeat ? -0.02f : -0.06f);
    return onBeat ? -0.02f : (offBeat ? 0.07f : -0.05f);
}

// The rise and fall of a phrase of four bars, -1..1. A second phrase lies a little higher than the first.
float phraseArc (int bar, int numBars) noexcept
{
    if (numBars < 4)
        return numBars == 1 ? 0.0f : (bar % 2 == 0 ? 0.15f : -0.15f);
    constexpr std::array<float, 4> arc { -0.3f, 0.0f, 0.5f, -0.2f };
    return arc[(size_t) (bar % 4)] + ((bar / 4) % 2 == 1 ? 0.2f : 0.0f);
}

// What one part does at one step: its chord, its octaves and the grace note into it are one hit.
struct Hit
{
    int step = -1, pitch = 0, notes = 0;
    float length = 0.0f;
};

// A level per step for a line: each bar climbs to its goal (its highest, longest note) and falls away from
// it. Only the bar's own notes count, as distances, so a motif that comes back on another degree comes
// back with its dynamics.
void shapeLine (const std::vector<Hit>& hits, int barSteps, float range, bool fadeLast, std::vector<float>& level)
{
    for (size_t from = 0; from < hits.size(); from += (size_t) barSteps)
    {
        const auto to = juce::jmin (hits.size(), from + (size_t) barSteps);
        auto first = -1, last = -1, goal = -1;
        auto weight = -1.0e9f, sum = 0.0f;
        auto count = 0, low = 127, high = 0;
        for (auto i = from; i < to; ++i)
        {
            const auto& h = hits[i];
            if (h.notes == 0)
                continue;
            first = first < 0 ? h.step : first;
            last = h.step;
            low = juce::jmin (low, h.pitch);
            high = juce::jmax (high, h.pitch);
            sum += (float) h.pitch;
            ++count;
            if (const auto w = (float) h.pitch + 0.75f * juce::jmin (8.0f, h.length); w > weight)
            {
                weight = w;
                goal = h.step;
            }
        }

        if (count == 0)
            continue;

        const auto mean = sum / (float) count;
        const auto span = (float) juce::jmax (5, high - low);
        for (auto i = from; i < to; ++i)
        {
            const auto& h = hits[i];
            if (h.notes == 0)
                continue;

            auto shape = 0.3f; // one note alone
            if (count > 1)
            {
                const auto towards = h.step <= goal ? (goal == first ? 1.0f : (float) (h.step - first) / (float) (goal - first))
                                                    : 1.0f - (float) (h.step - goal) / (float) (last - goal);
                shape = -0.4f + 0.9f * towards + 0.4f * ((float) h.pitch - mean) / span;
            }
            // The last note of a phrase is let go, not struck, unless the phrase ends on its goal.
            if (fadeLast && h.step == last && ((int) from / barSteps) % 4 == 3)
                shape = juce::jmin (shape, 0.0f) - 0.3f;
            level[i] = 1.0f + range * shape;
        }
    }
}

// The dynamics of a loop: phrases swell towards their goal and fade, the accompaniment makes room while
// the tune sounds, the accents sit where the mood has them. What the dice add is small: a player means
// most of what they do. Chords from a MIDI file keep the levels they were played with.
void playTouch (Loop& loop, const Settings& s, bool chordsFromFile)
{
    const auto& touch = touchFor (s.style);
    const auto bs = loop.barSteps, total = loop.totalSteps();
    const auto humanise = juce::jlimit (0.0f, 1.0f, s.humanise);
    // The hands only ever play behind their step (laid back, rolled), a line also ahead of it.
    const auto stepOf = [total] (const Note& n)
    {
        const auto behind = n.part == Part::chords || n.part == Part::bass || n.part == Part::accordion;
        return juce::jlimit (0, total - 1, (int) std::floor (n.start + (behind ? 0.01f : 0.5f)));
    };

    // --- What each part does at each step ---------------------------------------------------
    std::array<std::vector<Hit>, (size_t) numParts> hits;
    std::array<std::vector<float>, (size_t) numParts> level;
    std::vector<bool> tune ((size_t) total, false);
    for (auto& part : hits)
        part.resize ((size_t) total);
    for (int i = 0; i < loop.numNotes; ++i)
    {
        const auto& n = loop.notes[(size_t) i];
        if (n.length <= 0.31f && n.part != Part::chords && n.part != Part::bass)
            continue; // a grace note: it goes with the note it leads to

        const auto step = stepOf (n);
        auto& h = hits[(size_t) n.part][(size_t) step];
        h.step = step;
        h.pitch = h.notes == 0 ? n.pitch : juce::jmin (h.pitch, n.pitch); // a tune in octaves is its lower line
        h.length = juce::jmax (h.length, n.length);
        ++h.notes;
        if (n.part == Part::melody)
            for (int k = step; k < juce::jmin (total, step + juce::jmax (1, (int) std::ceil (n.length))); ++k)
                tune[(size_t) k] = true;
    }

    for (int p = 0; p < numParts; ++p)
    {
        level[(size_t) p].assign ((size_t) total, 1.0f);
        if (p != (int) Part::chords && p != (int) Part::bass && p != (int) Part::accordion)
            shapeLine (hits[(size_t) p], bs, touch.range, true, level[(size_t) p]);
    }

    // A broken chord is a line too, with less to say; a struck chord isn't.
    const auto& chordHits = hits[(size_t) Part::chords];
    const auto struck = std::any_of (chordHits.begin(), chordHits.end(), [] (const Hit& h) { return h.notes > 1; });
    if (! struck)
        shapeLine (chordHits, bs, touch.range * 0.4f, false, level[(size_t) Part::chords]);

    // --- Every note ---------------------------------------------------------------------------
    const auto uneven = 0.02f + 0.075f * humanise;
    for (int i = 0; i < loop.numNotes; ++i)
    {
        auto& n = loop.notes[(size_t) i];
        if (chordsFromFile && n.part == Part::chords)
            continue;

        const auto step = stepOf (n);
        const auto bar = step / bs;
        const auto accompanies = n.part == Part::chords || n.part == Part::bass;
        const auto arc = phraseArc (bar, loop.numBars) * touch.range * (accompanies ? 0.25f : 0.4f);

        // One roll per hit (the notes of a chord move together), one per finger.
        juce::Random hit ((juce::int64) s.seedOf (accompanies ? Layer::rhythm : Layer::melody) * 0x9E3779B1LL
                          + step * 15485863LL + (juce::int64) n.part * 104729 + 17);
        juce::Random finger (hit.getSeed() ^ ((juce::int64) n.pitch * 2654435761LL));
        const auto hitRoll = (hit.nextFloat() + hit.nextFloat() + hit.nextFloat()) / 1.5f - 1.0f; // -1..1, bell shaped
        const auto fingerRoll = finger.nextFloat() - 0.5f;

        auto factor = level[(size_t) n.part][(size_t) step] + arc + touch.accent * accentAt (touch.accents, step % bs, bs)
                      + uneven * hitRoll + (n.part == Part::chords ? 0.1f * uneven * fingerRoll : 0.0f);
        // The hands give way to the tune and come forward in its gaps.
        if (accompanies)
            factor *= tune[(size_t) step] ? touch.accompaniment : juce::jmin (1.0f, touch.accompaniment + 0.1f);
        n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity * juce::jmax (0.4f, factor));
    }

    // --- Rubato -------------------------------------------------------------------------------
    // The last two bars of a phrase take their time and give it back before the next one, so the loop and
    // the bar lines stay where they are; both hands go together, the tune a hair ahead of them.
    const auto rubato = touch.rubato * juce::jmin (1.0f, humanise * 2.5f);
    if (rubato > 0.0f)
        for (int i = 0; i < loop.numNotes; ++i)
        {
            auto& n = loop.notes[(size_t) i];
            const auto phrase = (float) (juce::jmin (4, loop.numBars) * bs);
            const auto held = juce::jmin (2.0f * (float) bs, phrase * 0.5f);
            const auto into = std::fmod (juce::jmax (0.0f, n.start), phrase) - (phrase - held);
            if (into > 0.0f)
                n.start += rubato * std::sin (juce::MathConstants<float>::pi * into / held);
            if (n.part == Part::melody && n.start > 0.5f)
                n.start -= 0.2f * rubato;
        }
}

// --- Notes ---------------------------------------------------------------------------

void addNote (Loop& loop, const Note& note)
{
    if (loop.numNotes < maxNotes)
        loop.notes[(size_t) loop.numNotes++] = note;
}

// The violin and the accordion are instruments apart from the piano's parts: on one channel their
// notes may sound with the piano's on the same key (the players keep the MIDI out from hanging).
int instrumentOf (const Note& note) noexcept
{
    return note.part == Part::violin ? 1 : (note.part == Part::accordion ? 2 : 0);
}

// Notes of the same pitch on the same channel must not overlap, or the MIDI output would end
// the second with the first one's note-off. Nothing rings past the end of the loop either.
void tidyNotes (Loop& loop)
{
    const auto total = (float) loop.totalSteps();
    for (int i = 0; i < loop.numNotes; ++i)
    {
        auto& note = loop.notes[(size_t) i];
        note.start = juce::jlimit (0.0f, total - 0.1f, note.start);
    }

    std::stable_sort (loop.notes.begin(), loop.notes.begin() + loop.numNotes,
                      [] (const Note& a, const Note& b) { return a.start < b.start; });

    // The same key twice at almost the same time (a grace note on a chord note, humanised
    // timing) is one note: the later one goes.
    std::array<bool, maxNotes> dropped {};
    for (int i = 0; i < loop.numNotes; ++i)
    {
        if (dropped[(size_t) i])
            continue;

        auto& note = loop.notes[(size_t) i];
        auto end = juce::jmin (note.start + note.length, total);

        for (int j = i + 1; j < loop.numNotes; ++j)
        {
            const auto& later = loop.notes[(size_t) j];
            if (later.start >= end)
                break;
            if (dropped[(size_t) j] || later.pitch != note.pitch || later.channel != note.channel || instrumentOf (later) != instrumentOf (note))
                continue;

            if (later.start - note.start < 0.1f)
            {
                dropped[(size_t) j] = true;
                continue;
            }

            end = later.start - 0.02f;
            break;
        }

        note.length = juce::jmax (0.05f, end - note.start);
    }

    auto kept = 0;
    for (int i = 0; i < loop.numNotes; ++i)
        if (! dropped[(size_t) i])
            loop.notes[(size_t) kept++] = loop.notes[(size_t) i];
    loop.numNotes = kept;
}

// --- Melody lanes ----------------------------------------------------------------------

// The bars of a melody: A the call, A2 its sequence, C a second idea, B and B2 the answers.
struct MelodySet { MelodyBar a, a2, b, b2, c; };

// Bar b of a melody in phrases of four bars: A A2 A B, and every second phrase A A2 C B2. Over
// repeated chords (rounds of roundBars) every round starts its phrases on the other half.
const MelodyBar& phraseBar (const MelodySet& set, int b, int roundBars)
{
    const auto round = b / roundBars, local = b % roundBars;
    const auto inPhrase = local % 4;
    const auto secondPhrase = (local / 4 + round) % 2 == 1;
    if (roundBars == 1)
        return set.a;
    if (roundBars == 2)
        return local == 0 ? set.a : set.b;
    if (inPhrase == 0)
        return set.a;
    if (inPhrase == 1)
        return set.a2;
    if (inPhrase == 2)
        return secondPhrase ? set.c : set.a;
    return secondPhrase ? set.b2 : set.b;
}

// What the lanes take from the loop's melody.
struct LaneContext
{
    const Settings& s;
    const std::vector<const char*>& melodyCells;
    const std::vector<const char*>& answerCells;
    const std::array<MelodyBar, maxBars>& melodyBars; // the melody's rhythms and contours, as it plays them
    const MelodyScale& ms;
    int lowDegree, highDegree;                        // the melody's range
    int centre, bars, roundBars;
};

// The scale degree whose pitch is nearest.
int degreeNear (const MelodyScale& ms, int pitch)
{
    auto best = 0, bestDistance = 1000;
    for (int d = -6 * numDegrees; d <= 7 * numDegrees; ++d)
    {
        if (const auto distance = std::abs (ms.midiOf (d) - pitch); distance < bestDistance)
        {
            best = d;
            bestDistance = distance;
        }
    }
    return best;
}

// Every as steps: half a bar, a bar or two bars.
int everySteps (const LaneSettings& lane, const Loop& loop) noexcept
{
    return lane.every == 0 ? loop.barSteps / 2 : (lane.every == 1 ? loop.barSteps : 2 * loop.barSteps);
}

// A response's turns: the call (the melody) in even windows of this many steps, the answer in odd
// ones. A loop too short for two turns of that length takes shorter ones.
int turnSteps (const LaneSettings& lane, const Loop& loop)
{
    auto steps = everySteps (lane, loop);
    while (steps * 2 > loop.totalSteps() && steps > 1)
        steps /= 2;
    return steps;
}

bool isAnswerTurn (int step, int turn) noexcept { return (step / turn) % 2 == 1; }

// The dice of a lane: from its seed and its place, so two lanes with one seed still differ.
juce::int64 laneBase (const Settings& s, int lane)
{
    return (juce::int64) s.seedOf (layerForLane (lane)) * 31 + lane * 104729;
}

// Space: a response silences the melody in its turns, note by note from the lane's dice, and cuts
// a note of the call that holds into a turn.
void makeRoom (Loop& loop, const Settings& s, int lane)
{
    const auto& ls = s.lanes[(size_t) lane];
    const auto space = juce::jlimit (0.0f, 1.0f, ls.space);
    if (space <= 0.0f)
        return;

    const auto turn = turnSteps (ls, loop);
    auto kept = 0;
    for (int i = 0; i < loop.numNotes; ++i)
    {
        auto note = loop.notes[(size_t) i];
        if (note.part == Part::melody)
        {
            // A grace note belongs to the note it leads into, an octave to its note: they go together.
            const auto step = (int) std::floor (note.start + 0.4f);
            juce::Random pick (laneBase (s, lane) * 0x9E3779B1LL + step * 7919 + 211);
            if (pick.nextFloat() < space)
            {
                if (isAnswerTurn (step, turn))
                    continue;

                const auto next = (float) ((step / turn + 1) * turn);
                if (note.start + note.length > next)
                    note.length = juce::jmax (0.25f, next - note.start - 0.05f);
            }
        }
        loop.notes[(size_t) kept++] = note;
    }
    loop.numNotes = kept;
}

// A melody of the lane's own: cells and contours from its dice, then its variations.
MelodySet makeLaneSet (const LaneContext& c, Dice& dice, juce::int64 base, int passes)
{
    const auto call = dice.pick (c.melodyCells.size());
    auto other = dice.pick (c.melodyCells.size());
    if (other == call && c.melodyCells.size() > 1)
        other = (other + 1) % (int) c.melodyCells.size();
    const auto answer = dice.pick (c.answerCells.size());

    MelodySet set { { parseBar (c.melodyCells[(size_t) call]), makeContour (dice, c.s), false },
                    {}, { parseBar (c.answerCells[(size_t) answer]), makeContour (dice, c.s), true }, {},
                    { parseBar (c.melodyCells[(size_t) other]), makeContour (dice, c.s), false } };
    set.a2 = { set.a.rhythm, varyContour (set.a.moves, dice, 0.3f), false };
    set.b2 = { set.b.rhythm, varyContour (set.b.moves, dice, 0.4f), true };
    mutateMelody (set.a2.rhythm, dice, 0.3f);
    mutateMelody (set.b2.rhythm, dice, 0.3f);

    for (int v = 1; v <= passes; ++v)
    {
        Dice vd (base + (juce::int64) v * 7919);
        for (auto* m : { &set.a, &set.a2, &set.b, &set.b2, &set.c })
        {
            mutateMelody (m->rhythm, vd, 0.15f);
            m->moves = varyContour (m->moves, vd, 0.15f);
        }
    }
    return set;
}

// The melody's notes, without its grace notes, as they are before a lane plays with them.
std::vector<Note> melodyNotes (const Loop& loop)
{
    std::vector<Note> notes;
    for (int i = 0; i < loop.numNotes; ++i)
        if (loop.notes[(size_t) i].part == Part::melody && loop.notes[(size_t) i].length > 0.31f)
            notes.push_back (loop.notes[(size_t) i]);
    return notes;
}

// Whether a lane that follows the melody's notes takes this one: at 50 % Density all of them,
// below that the weak ones go first.
bool takesNote (const Note& note, float density, float u)
{
    if (density <= 0.0f)
        return false;
    const auto strong = note.length >= 2.0f || std::fmod (note.start, 4.0f) < 0.05f;
    return u < density * 2.0f + (strong ? 0.25f : 0.0f);
}

// Echo: the melody again, half of Every later, an octave up (Octave from there) and softer, each
// note moved to the nearest one that fits the chord it now lands on. Above 50 % Density a note
// echoes twice. What goes over the end of the loop comes in at its start.
void writeEcho (Loop& loop, const LaneContext& c, int lane, Dice& dice)
{
    const auto& ls = c.s.lanes[(size_t) lane];
    const Voice voice { partForLane (lane), c.s.seedOf (layerForLane (lane)), true };
    const auto delay = (float) juce::jmax (1, everySteps (ls, loop) / 2);
    const auto total = (float) loop.totalSteps();
    const auto shift = 12 * juce::jlimit (-1, 3, 1 + ls.octave);
    const auto density = juce::jlimit (0.0f, 1.0f, ls.density);

    for (const auto& source : melodyNotes (loop))
    {
        const auto u0 = dice.roll(), u1 = dice.roll();
        const auto repeats = takesNote (source, density, u0) ? (u1 < (density - 0.5f) * 2.0f ? 2 : 1) : 0;

        for (int k = 1; k <= repeats; ++k)
        {
            auto start = source.start + delay * (float) k;
            while (start >= total)
                start -= total;

            const auto slot = juce::jmin ((int) start / loop.stepsPerSlot, loop.numSlots - 1);
            const auto& chord = loop.chords[(size_t) slot];
            const auto strong = source.length >= 2.0f;
            const auto nearest = degreeNear (c.ms, source.pitch + shift);

            auto best = source.pitch + shift;
            auto bestCost = std::numeric_limits<float>::max();
            for (const auto offset : { 0, -1, 1, -2, 2 })
            {
                const auto d = nearest + offset;
                const auto pitch = offset == 0 ? source.pitch + shift : c.ms.midiOf (d);
                auto cost = (float) std::abs (offset);
                if (! c.ms.allowed (d))
                    cost += 2.5f;
                if (strong)
                    cost += juce::jmin (3.0f, chordToneCost (chord, pitch, false));
                if (rubsAgainst (chord, pitch))
                    cost += 2.5f;
                cost += laneCost (loop, voice, pitch, start, start + source.length, chord);

                if (cost < bestCost)
                {
                    bestCost = cost;
                    best = pitch;
                }
            }

            auto note = source;
            note.start    = start;
            note.velocity = source.velocity * (k == 1 ? 0.7f : 0.5f);
            note.pitch    = juce::jlimit (21, 108, best);
            note.channel  = channelFor (voice.part, c.s.splitChannels);
            note.slot     = slot;
            note.part     = voice.part;
            if (loop.numNotes < maxNotes)
                loop.notes[(size_t) loop.numNotes++] = note;
        }
    }
}

// Harmony: each note of the melody a third under it in the scale, or a sixth, a fifth or a
// fourth where the third clashes; strong notes on the tones of the chord. Octave moves it.
void writeHarmony (Loop& loop, const LaneContext& c, int lane, Dice& dice)
{
    const auto& ls = c.s.lanes[(size_t) lane];
    const Voice voice { partForLane (lane), c.s.seedOf (layerForLane (lane)), false };
    const auto shift = 12 * juce::jlimit (-2, 2, ls.octave);
    const auto density = juce::jlimit (0.0f, 1.0f, ls.density);

    // The lane's taste: thirds first, or sixths first.
    const auto sixths = dice.roll() < 0.35f;
    const std::pair<int, float> intervals[] = { { -2, sixths ? 0.3f : 0.0f }, { -5, sixths ? 0.0f : 0.3f }, { -4, 0.8f }, { -3, 1.2f } };

    for (const auto& source : melodyNotes (loop))
    {
        if (! takesNote (source, density, dice.roll()))
            continue;

        const auto slot = juce::jmin ((int) source.start / loop.stepsPerSlot, loop.numSlots - 1);
        const auto& chord = loop.chords[(size_t) slot];
        const auto strong = source.length >= 2.0f || std::fmod (source.start, 8.0f) < 0.05f;
        const auto top = degreeNear (c.ms, source.pitch);

        auto best = source.pitch - 3;
        auto bestCost = std::numeric_limits<float>::max();
        for (const auto& [interval, preference] : intervals)
        {
            const auto d = top + interval;
            const auto pitch = source.pitch - (c.ms.midiOf (top) - c.ms.midiOf (d)) + shift;
            auto cost = preference;
            if (! c.ms.allowed (d))
                cost += 3.0f;
            if (strong)
                cost += juce::jmin (3.0f, chordToneCost (chord, pitch, false));
            if (rubsAgainst (chord, pitch))
                cost += 2.5f;
            cost += laneCost (loop, voice, pitch, source.start, source.start + source.length, chord);

            if (cost < bestCost)
            {
                bestCost = cost;
                best = pitch;
            }
        }

        auto note = source;
        note.velocity = source.velocity * 0.8f;
        note.pitch    = juce::jlimit (21, 108, best);
        note.channel  = channelFor (voice.part, c.s.splitChannels);
        note.part     = voice.part;
        if (loop.numNotes < maxNotes)
            loop.notes[(size_t) loop.numNotes++] = note;
    }
}

// The lanes that write motifs of their own, bar by bar like the melody: Response, Counter, Hook
// and Free.
void writeMotifLane (Loop& loop, const LaneContext& c, int lane, Dice& dice, juce::int64 base, int passes)
{
    const auto& s = c.s;
    const auto& ls = s.lanes[(size_t) lane];
    const auto bs = loop.barSteps;
    const auto role = ls.role;
    const Voice voice { partForLane (lane), s.seedOf (layerForLane (lane)), role != LaneRole::counter };

    // Its register: the melody's for a response, an octave over it for a hook or a free melody,
    // the tenor (between the left hand and the top of the chords) for a counter line.
    auto low = c.lowDegree, high = c.highDegree;
    if (role == LaneRole::counter)
    {
        low = -3 * numDegrees;
        high = 2 * numDegrees;
        while (c.ms.midiOf (low) < c.centre - 15)
            ++low;
        while (c.ms.midiOf (high) > c.centre - 1)
            --high;
    }
    const auto octave = juce::jlimit (-2, 3, ls.octave + (role == LaneRole::hook || role == LaneRole::free ? 1 : 0));
    low += octave * numDegrees;
    high += octave * numDegrees;
    while (high > low + 4 && c.ms.midiOf (high) > 108)
        --high;

    std::array<MelodyBar, maxBars> bars {};
    const auto turn = turnSteps (ls, loop);

    if (role == LaneRole::response)
    {
        // The call's rhythm and contour come back in the answer's turn, a little changed.
        for (int b = 0; b < c.bars; ++b)
        {
            auto& bar = bars[(size_t) b];
            bar.rhythm.fill ('.');
            auto answerNote = 0;
            for (int i = 0; i < bs; ++i)
            {
                const auto step = b * bs + i;
                if (! isAnswerTurn (step, turn))
                    continue;

                const auto from = step - turn;
                const auto& call = c.melodyBars[(size_t) (from / bs)];
                bar.rhythm[(size_t) i] = call.rhythm[(size_t) (from % bs)];

                // A move per note: the answer's next note takes the move of the call's note it copies.
                auto callNote = 0;
                for (int k = 0; k < from % bs; ++k)
                    callNote += isMelodyHit (call.rhythm[(size_t) k]) ? 1 : 0;
                const auto hit = isMelodyHit (bar.rhythm[(size_t) i]);
                if (c.s.library < 2 || hit)
                    bar.moves[(size_t) moveIndex (c.s, i, answerNote)] = call.moves[(size_t) moveIndex (c.s, from % bs, callNote)];
                answerNote += hit ? 1 : 0;

                if (step % turn == 0 && bar.rhythm[(size_t) i] == '-')
                    bar.rhythm[(size_t) i] = '.'; // the call's note held into the turn is not the answer's
            }

            // An answer resolves to the root or the third where its turn ends.
            bar.answer = (b + 1) * bs % turn == 0 || turn < bs;
            bar.moves = varyContour (bar.moves, dice, 0.35f);
            mutateMelody (bar.rhythm, dice, 0.2f);
        }

        for (int v = 1; v <= passes; ++v)
        {
            Dice vd (base + (juce::int64) v * 7919);
            for (int b = 0; b < c.bars; ++b)
            {
                mutateMelody (bars[(size_t) b].rhythm, vd, 0.15f);
                bars[(size_t) b].moves = varyContour (bars[(size_t) b].moves, vd, 0.15f);
            }
        }
    }
    else if (role == LaneRole::hook)
    {
        // One bar, the same on every bar.
        MelodyBar hook { parseBar (c.melodyCells[(size_t) dice.pick (c.melodyCells.size())]), makeContour (dice, c.s), false };
        for (int v = 1; v <= passes; ++v)
        {
            Dice vd (base + (juce::int64) v * 7919);
            mutateMelody (hook.rhythm, vd, 0.15f);
            hook.moves = varyContour (hook.moves, vd, 0.15f);
        }
        shapeMelody (hook.rhythm, dice, ls.density);
        applyEnergy (hook.rhythm, dice, ls.energy, bs, loop.stepsPerSlot);
        bars.fill (hook);
    }
    else
    {
        const auto set = makeLaneSet (c, dice, base, passes);
        for (int b = 0; b < c.bars; ++b)
            bars[(size_t) b] = phraseBar (set, b, c.roundBars);

        // A counter line moves against the melody.
        if (role == LaneRole::counter)
            for (int b = 0; b < c.bars; ++b)
                for (size_t i = 0; i < bars[(size_t) b].moves.size(); ++i)
                    bars[(size_t) b].moves[i] = -c.melodyBars[(size_t) b].moves[i];
    }

    // Density and Energy as on the melody; a counter line is calmer than its Energy.
    const auto energy = role == LaneRole::counter ? juce::jmax (0.0f, ls.energy - 0.25f) : ls.energy;
    for (int b = 0; b < c.bars && role != LaneRole::hook; ++b)
    {
        shapeMelody (bars[(size_t) b].rhythm, dice, ls.density);
        applyEnergy (bars[(size_t) b].rhythm, dice, energy, bs, loop.stepsPerSlot);
    }

    // A response plays only in its turns, whatever the knobs filled in.
    if (role == LaneRole::response)
        for (int b = 0; b < c.bars; ++b)
            for (int i = 0; i < bs; ++i)
                if (! isAnswerTurn (b * bs + i, turn))
                    bars[(size_t) b].rhythm[(size_t) i] = '.';

    Dice anchorDice (base ^ 0x6b43a9b5);
    const auto anchor = low + 2 + anchorDice.pick (role == LaneRole::counter ? 3 : 4);
    const auto graceChance = role == LaneRole::free ? juce::jmax (0.0f, ls.density - 0.5f) * 0.8f : 0.0f;
    const auto firstNote = loop.numNotes;
    auto degree = anchor;

    for (int b = 0; b < c.bars; ++b)
    {
        auto barAnchor = anchor;
        if (role == LaneRole::response)
        {
            // A turn starts where the call ended (moved by Octave); in the middle of a turn the
            // answer goes on.
            barAnchor = degree;
            auto turnStart = -1;
            for (int i = 0; i < bs && turnStart < 0; ++i)
                if (isAnswerTurn (b * bs + i, turn) && (b * bs + i) % turn == 0)
                    turnStart = b * bs + i;

            auto last = -1.0f;
            auto lastPitch = -1;
            for (int i = 0; i < firstNote && turnStart >= 0; ++i)
            {
                const auto& n = loop.notes[(size_t) i];
                if (n.part == Part::melody && n.start < (float) turnStart && n.start > last && n.length > 0.31f)
                {
                    last = n.start;
                    lastPitch = n.pitch;
                }
            }

            if (lastPitch >= 0)
            {
                barAnchor = juce::jlimit (low, high, degreeNear (c.ms, lastPitch) + octave * numDegrees);
                degree = barAnchor;
            }
        }

        makeMelody (loop, bars[(size_t) b], b, c.ms, low, high, barAnchor, degree, b == c.bars - 1, graceChance, false, s, voice);
    }

    // Under the melody, but for a response: that is an equal partner.
    const auto weight = role == LaneRole::response ? 1.0f : (role == LaneRole::counter ? 0.8f : 0.85f);
    for (int i = firstNote; i < loop.numNotes; ++i)
        loop.notes[(size_t) i].velocity *= weight;
}

// --- Violin and accordion ------------------------------------------------------------------

// The chord under a step.
const LoopChord& chordAt (const Loop& loop, int step)
{
    return loop.chords[(size_t) juce::jlimit (0, loop.numSlots - 1, step / loop.stepsPerSlot)];
}

// Where each chord starts and how long it lasts: a chord held over two slots is one change, and
// the last runs to the end of the loop.
struct Change
{
    int from = 0, length = 0, slot = 0;
};

std::vector<Change> chordChanges (const Loop& loop)
{
    std::vector<Change> changes;
    for (int slot = 0; slot < loop.numSlots; ++slot)
    {
        if (slot > 0 && loop.chords[(size_t) slot].sameAs (loop.chords[(size_t) slot - 1]))
            changes.back().length += loop.stepsPerSlot;
        else
            changes.push_back ({ slot * loop.stepsPerSlot, loop.stepsPerSlot, slot });
    }

    if (! changes.empty())
        changes.back().length = loop.totalSteps() - changes.back().from;
    return changes;
}

bool startsChange (const std::vector<Change>& changes, int step)
{
    return std::any_of (changes.begin(), changes.end(), [step] (const Change& c) { return c.from == step; });
}

// How a bowed line likes a tone of the chord: the third and the seventh (the guide tones, which
// say what the chord is) best, then the ninth, the fifth and the root. Anything else is out.
float guideToneCost (const LoopChord& chord, int pitch)
{
    const auto interval = mod12 (pitch - chord.root);
    const auto& t = chord.shape.tones;
    auto is = [&t, interval] (Tone tone) { return t[(size_t) tone] >= 0 && interval == mod12 (t[(size_t) tone]); };

    if (is (third) || is (seventh))
        return 0.0f;
    if (is (ninth))
        return 0.35f;
    if (is (fifth))
        return 0.6f;
    return interval == 0 ? 0.9f : 10.0f;
}

struct Range
{
    int low = 55, high = 84;
};

// The chord tone in the range that a line coming from `from` goes to: a guide tone by a small
// step, where it doesn't rub against the melody and the lanes over [start, end).
int leadTo (const Loop& loop, const Voice& voice, const LoopChord& chord, Range range, int from, float start, float end, Dice& dice)
{
    auto best = juce::jlimit (range.low, range.high, from);
    auto bestCost = 1.0e9f;
    for (int pitch = range.low; pitch <= range.high; ++pitch)
    {
        const auto tone = guideToneCost (chord, pitch);
        const auto u = dice.roll(); // one roll per key, whatever it costs, so a knob changes little
        if (tone > 5.0f)
            continue;

        const auto cost = tone + 0.18f * (float) std::abs (pitch - from) + laneCost (loop, voice, pitch, start, end, chord) + 0.5f * u;
        if (cost < bestCost)
        {
            bestCost = cost;
            best = pitch;
        }
    }
    return best;
}

// The violin: a monophonic, bowed line (see ViolinStyle). Long Tones sit over the melody, a Counter
// line under it on the violin's low strings, an Answer in the melody's own range.
void writeViolin (Loop& loop, const LaneContext& c, Dice& dice)
{
    const auto& s = c.s;
    const auto& ls = s.lanes[(size_t) violinLane];
    const auto style = (ViolinStyle) juce::jlimit (0, 2, ls.style);
    const Voice voice { Part::violin, s.seedOf (Layer::violin), style != ViolinStyle::counter };
    const auto density = juce::jlimit (0.0f, 1.0f, ls.density), energy = juce::jlimit (0.0f, 1.0f, ls.energy);
    const auto humanise = juce::jlimit (0.0f, 1.0f, s.humanise);
    const auto channel = channelFor (Part::violin, s.splitChannels);
    const auto changes = chordChanges (loop);
    const auto total = loop.totalSteps();
    const auto bs = loop.barSteps;

    // The range: from G3, the violin's lowest string, up.
    const auto melodyLow = c.ms.midiOf (c.lowDegree), melodyHigh = c.ms.midiOf (c.highDegree);
    const auto shift = 12 * juce::jlimit (-2, 2, ls.octave);
    Range range;
    if (style == ViolinStyle::longTones)
        range = { melodyLow + 7, melodyHigh + 5 };
    else if (style == ViolinStyle::counter)
        range = { melodyLow - 12, melodyLow + 5 };
    else
        range = { melodyLow, melodyHigh + 2 };
    range.low = juce::jlimit (55, 96, range.low + shift);
    range.high = juce::jlimit (range.low + 9, 105, range.high + shift);

    // Where the line starts in its range is the seed's: low, in the middle or high on the string.
    auto previous = range.low + juce::roundToInt (dice.roll() * (float) (range.high - range.low));
    auto last = -1; // the index of the violin's last note, to tie it on or shorten it

    auto add = [&] (float start, float length, int pitch, float velocity)
    {
        Note note;
        note.start    = juce::jmax (0.0f, start + humanise * 0.08f * dice.roll());
        note.length   = juce::jmax (0.25f, length);
        note.velocity = juce::jlimit (0.08f, 1.0f, velocity * (1.0f + (dice.roll() - 0.5f) * (hasTouch (s) ? 0.0f : 0.15f)));
        note.pitch    = juce::jlimit (0, 127, pitch);
        note.channel  = channel;
        note.slot     = juce::jlimit (0, loop.numSlots - 1, (int) start / loop.stepsPerSlot);
        note.part     = Part::violin;
        if (loop.numNotes < maxNotes)
            last = loop.numNotes;
        addNote (loop, note);
        previous = pitch;
    };

    // The note before ends where the next begins, less a breath of the bow.
    auto endBefore = [&loop, &last] (float at)
    {
        if (last >= 0)
        {
            auto& n = loop.notes[(size_t) last];
            n.length = juce::jmax (0.25f, juce::jmin (n.length, at - n.start - 0.05f));
        }
    };

    if (style == ViolinStyle::longTones)
    {
        for (size_t i = 0; i < changes.size(); ++i)
        {
            const auto& change = changes[i];
            const auto& chord = loop.chords[(size_t) change.slot];
            const auto from = (float) change.from, to = (float) (change.from + change.length);
            const auto pitch = leadTo (loop, voice, chord, range, previous, from, to, dice);
            const auto tieRoll = dice.roll(), approachRoll = dice.roll(), splitRoll = dice.roll(), upRoll = dice.roll();

            // Low Density lets a note the next chord also has ring on through the change.
            if (i > 0 && last >= 0 && pitch == previous && tieRoll < (0.45f - density) * 2.5f)
            {
                loop.notes[(size_t) last].length = to - loop.notes[(size_t) last].start - 0.1f;
                continue;
            }

            // Energy over 50 % leads into a change with a step from above or below, an 8th early.
            if (i > 0 && approachRoll < (energy - 0.5f) * 1.6f)
            {
                const auto degree = degreeNear (c.ms, pitch);
                const auto approach = c.ms.midiOf (degree + (upRoll < 0.5f ? 1 : -1));
                endBefore (from - 2.0f);
                add (from - 2.0f, 1.9f, approach, 0.42f);
            }

            endBefore (from);
            const auto velocity = 0.48f + 0.12f * energy;

            // Density over 60 % moves to another chord tone halfway through a long change.
            if (density > 0.6f && change.length >= 8 && splitRoll < (density - 0.6f) * 2.0f + 0.2f)
            {
                const auto half = (float) (change.length / 2);
                add (from, half - 0.1f, pitch, velocity);
                const auto second = leadTo (loop, voice, chord, range, pitch + (pitch > (range.low + range.high) / 2 ? -4 : 4),
                                            from + half, to, dice);
                if (second != pitch)
                    add (from + half, half - 0.1f, second, velocity * 0.92f);
                else if (last >= 0)
                    loop.notes[(size_t) last].length = to - from - 0.1f;
                continue;
            }

            add (from, to - from - 0.1f, pitch, velocity);
        }
    }
    else if (style == ViolinStyle::counter)
    {
        // Its rhythm, a cell for each phrase of two bars, from calm to busy; Energy picks the window of four.
        static const char* const cells[] = { "x-------x-------", "x-----------x---", "x---x---x-------", "x-------x---x---",
                                             "x-----x---x-----", "x---x---x---x---", "x---x-x-x---x---", "x-x-x---x-x-x-x-" };
        const auto window = juce::jlimit (0, 4, juce::roundToInt (energy * 5.0f) - 1);
        Bar rhythm {};

        for (int b = 0; b < c.bars; ++b)
        {
            if (b % 2 == 0)
            {
                rhythm = parseBar (cells[window + dice.pick (4)]);
                shapeMelody (rhythm, dice, density);
            }

            for (int i = 0; i < bs; ++i)
            {
                if (! isMelodyHit (rhythm[(size_t) i]))
                    continue;

                const auto step = b * bs + i;
                const auto held = (float) juce::jmin (heldFrom (rhythm, i), bs - i);
                const auto& chord = chordAt (loop, step);
                const auto change = startsChange (changes, step);
                const auto skipRoll = dice.roll(), turnRoll = dice.roll();

                // Quiet where the melody is busy: three of its notes against this one are too many.
                auto busy = 0;
                for (int n = 0; n < loop.numNotes; ++n)
                {
                    const auto& m = loop.notes[(size_t) n];
                    busy += m.part == Part::melody && m.start >= (float) step - 0.3f && m.start < (float) step + held ? 1 : 0;
                }
                if (! change && busy >= 3 && skipRoll < 0.6f)
                    continue;

                auto pitch = previous;
                if (change || last < 0)
                {
                    pitch = leadTo (loop, voice, chord, range, previous, (float) step, (float) step + held, dice);
                }
                else
                {
                    // A step of the scale towards the next chord's nearest guide tone.
                    auto next = step + 1;
                    while (next < total && ! startsChange (changes, next))
                        ++next;
                    const auto& target = chordAt (loop, juce::jmin (next, total - 1));
                    auto goal = previous;
                    for (int d = 0; d < 12; ++d)
                    {
                        if (guideToneCost (target, previous + d) < 0.5f)
                        {
                            goal = previous + d;
                            break;
                        }
                        if (guideToneCost (target, previous - d) < 0.5f)
                        {
                            goal = previous - d;
                            break;
                        }
                    }

                    const auto direction = goal > previous ? 1 : (goal < previous ? -1 : (turnRoll < 0.5f ? 1 : -1));
                    const auto degree = degreeNear (c.ms, previous);
                    pitch = c.ms.midiOf (degree + direction);
                    if (pitch < range.low || pitch > range.high
                        || laneCost (loop, voice, pitch, (float) step, (float) step + held, chord) >= 2.0f)
                        pitch = c.ms.midiOf (degree - direction);
                    pitch = juce::jlimit (range.low, range.high, pitch);
                }

                endBefore ((float) step);
                add ((float) step, held - 0.08f, pitch, change ? 0.5f : 0.42f);
            }
        }
    }
    else
    {
        // Where the melody rests: a step is busy while one of its notes sounds.
        std::vector<bool> busy ((size_t) total, false);
        for (int n = 0; n < loop.numNotes; ++n)
        {
            const auto& m = loop.notes[(size_t) n];
            if (m.part != Part::melody)
                continue;
            for (auto st = juce::jmax (0, (int) std::floor (m.start)); st < juce::jmin (total, (int) std::ceil (m.start + m.length)); ++st)
                busy[(size_t) st] = true;
        }

        for (int step = 0; step < total;)
        {
            if (busy[(size_t) step])
            {
                ++step;
                continue;
            }

            auto end = step;
            while (end < total && ! busy[(size_t) end])
                ++end;
            const auto gap = end - step;
            const auto playRoll = dice.roll(), riseRoll = dice.roll();

            if (gap >= 4 && playRoll < 0.35f + 0.6f * density)
            {
                // A phrase of two to four notes in 8ths (16ths with a lot of Energy), falling (or
                // rising) onto a chord tone held to the end of the rest.
                const auto unit = energy > 0.7f ? 1 : 2;
                const auto start = step + (gap >= 6 ? 1 : 0);
                const auto room = end - start;
                const auto count = juce::jlimit (2, 4, juce::jmin (room / unit - 1, 2 + (energy > 0.5f ? 1 : 0) + (gap >= 12 ? 1 : 0)));
                const auto landing = start + (count - 1) * unit;

                // From the melody's last note before the rest.
                auto from = previous;
                auto latest = -1.0f;
                for (int n = 0; n < loop.numNotes; ++n)
                {
                    const auto& m = loop.notes[(size_t) n];
                    if (m.part == Part::melody && m.start < (float) step && m.start > latest)
                    {
                        latest = m.start;
                        from = m.pitch;
                    }
                }

                const auto& chord = chordAt (loop, landing);
                const auto goal = leadTo (loop, voice, chord, range, from, (float) landing, (float) end, dice);
                const auto goalDegree = degreeNear (c.ms, goal);
                auto rising = riseRoll < 0.3f;
                if (! rising && c.ms.midiOf (goalDegree + count - 1) > range.high)
                    rising = true;

                for (int k = 0; k < count; ++k)
                {
                    const auto away = count - 1 - k;
                    const auto pitch = c.ms.midiOf (goalDegree + (rising ? -away : away));
                    const auto at = (float) (start + k * unit);
                    const auto length = k == count - 1 ? juce::jmax (1.0f, (float) end - at - 0.3f) : (float) unit - 0.1f;
                    add (at, length, pitch, k == count - 1 ? 0.5f : 0.4f);
                }
            }

            step = end;
        }
    }
}

// The chord as an accordion's reeds play it: the root, the third, the fifth and, with a seventh,
// the seventh, in close position in the octave around centre.
int voiceReeds (const LoopChord& chord, int centre, bool withSeventh, std::array<int, 4>& notes)
{
    const auto& t = chord.shape.tones;
    std::array<int, 4> classes {};
    auto count = 0;
    classes[(size_t) count++] = chord.root;
    for (const auto tone : { third, fifth, seventh })
        if (t[(size_t) tone] >= 0 && (tone != seventh || withSeventh))
            classes[(size_t) count++] = chord.root + t[(size_t) tone];

    const auto bottom = centre - 6;
    for (int i = 0; i < count; ++i)
        notes[(size_t) i] = bottom + mod12 (classes[(size_t) i] - bottom);
    std::sort (notes.begin(), notes.begin() + count);
    return count;
}

// The accordion: the chord on the right hand's reeds and, in Musette, the left hand's bass buttons
// (see AccordionStyle). Its cells: c the chord, b a bass button (the root, or the fifth on the
// second b over the same chord), . rest. 16 steps in 4/4, 12 in 3/4.
void writeAccordion (Loop& loop, const LaneContext& c, Dice& dice)
{
    const auto& s = c.s;
    const auto& ls = s.lanes[(size_t) accordionLane];
    const auto style = (AccordionStyle) juce::jlimit (0, 2, ls.style);
    const auto density = juce::jlimit (0.0f, 1.0f, ls.density), energy = juce::jlimit (0.0f, 1.0f, ls.energy);
    const auto humanise = juce::jlimit (0.0f, 1.0f, s.humanise);
    const auto channel = channelFor (Part::accordion, s.splitChannels);
    const auto shift = 12 * juce::jlimit (-2, 2, ls.octave);
    const auto changes = chordChanges (loop);
    const auto bs = loop.barSteps;
    const auto waltz = bs != stepsPerBar;

    auto add = [&] (float start, float length, int pitch, float velocity)
    {
        Note note;
        note.start    = juce::jmax (0.0f, start + humanise * 0.06f * dice.roll());
        note.length   = juce::jmax (0.25f, length);
        note.velocity = juce::jlimit (0.08f, 1.0f, velocity * (1.0f + (dice.roll() - 0.5f) * (hasTouch (s) ? 0.0f : 0.12f)));
        note.pitch    = juce::jlimit (0, 127, pitch);
        note.channel  = channel;
        note.slot     = juce::jlimit (0, loop.numSlots - 1, (int) start / loop.stepsPerSlot);
        note.part     = Part::accordion;
        addNote (loop, note);
    };

    auto addChord = [&] (const LoopChord& chord, int centre, bool withSeventh, float start, float length, float velocity)
    {
        std::array<int, 4> notes {};
        const auto count = voiceReeds (chord, centre, withSeventh, notes);
        for (int n = 0; n < count; ++n)
            add (start, length, notes[(size_t) n], velocity * (n == count - 1 ? 1.05f : 0.95f));
    };

    if (style == AccordionStyle::held)
    {
        // Energy over 65 % pushes a chord in an 8th early; the one before ends where it starts.
        std::vector<float> starts;
        for (size_t i = 0; i < changes.size(); ++i)
        {
            const auto pushed = i > 0 && changes[i].length >= 8 && dice.roll() < (energy - 0.65f) * 2.0f;
            starts.push_back ((float) changes[i].from - (pushed ? 2.0f : 0.0f));
        }

        // The bellows change direction on each bar line with Density over 60 %.
        const auto centre = 64 + shift;
        const auto withSeventh = density >= 0.35f;
        for (size_t i = 0; i < changes.size(); ++i)
        {
            const auto& chord = loop.chords[(size_t) changes[i].slot];
            const auto end = i + 1 < changes.size() ? starts[i + 1] - 0.1f : (float) loop.totalSteps() - 0.1f;
            auto from = starts[i];
            while (from < end - 0.5f)
            {
                auto pieceEnd = end;
                if (density > 0.6f)
                    pieceEnd = juce::jmin (end, (float) ((int) (from + 1.0f) / bs + 1) * (float) bs - 0.1f);
                addChord (chord, centre, withSeventh, from, pieceEnd - from, 0.4f + 0.1f * energy);
                from = pieceEnd + 0.1f;
            }
        }
        return;
    }

    static const char* const pulseCells[3][2] = { { "....c.......c...", "....c...c..." },
                                                  { "..c...c...c...c.", "..c...c...c." },
                                                  { "..c.c.c...c.c.c.", "..c.c.c.c.c." } };
    static const char* const musetteCells[3][2] = { { "b...c.......c...", "b...c......." },
                                                    { "b...c...b...c...", "b...c...c..." },
                                                    { "b...c.c.b...c.c.", "b...c.c.c.c." } };
    const auto level = energy < 0.35f ? 0 : (energy > 0.65f ? 2 : 1);
    const auto* cells = (style == AccordionStyle::pulse ? pulseCells : musetteCells)[level][waltz ? 1 : 0];

    // Stradella's chord buttons sound low, under the right hand's reeds.
    const auto centre = (style == AccordionStyle::pulse ? 64 : 57) + shift;
    const LoopChord* lastBassChord = nullptr;
    auto fifthNow = false;

    for (int b = 0; b < c.bars; ++b)
    {
        for (int i = 0; i < bs; ++i)
        {
            const auto cell = cells[i];
            const auto dropRoll = dice.roll();
            if (cell != 'c' && cell != 'b')
                continue;

            // Density under 50 % leaves out hits after the first of the bar.
            if (i > 0 && dropRoll < (0.5f - density) * 1.4f)
                continue;

            const auto step = b * bs + i;
            const auto& chord = chordAt (loop, step);

            // As long as the cell gives it, up to the next hit.
            auto next = i + 1;
            while (next < bs && cells[next] == '.')
                ++next;
            const auto gap = (float) (next - i);

            if (cell == 'c')
            {
                addChord (chord, centre, false, (float) step, juce::jmin (1.6f, gap - 0.2f), style == AccordionStyle::pulse ? 0.4f : 0.36f);
                continue;
            }

            // The bass button: the root, and the fifth on the next b over the same chord.
            fifthNow = lastBassChord != nullptr && lastBassChord->sameAs (chord) && ! fifthNow;
            lastBassChord = &chord;
            const auto root = 40 + shift + mod12 (chord.root - 40 - shift);
            auto pitch = root;
            if (fifthNow && chord.shape.tones[fifth] >= 0)
            {
                pitch = root + chord.shape.tones[fifth];
                if (pitch >= 52 + shift)
                    pitch -= 12;
            }
            add ((float) step, juce::jmin (3.0f, gap - 0.2f), pitch, 0.5f);
        }
    }
}

// The lanes that are on, in order, each keeping out of the way of the melody and the lanes before
// it. The responses first make room in the melody, so the other lanes follow what is left of it.
void writeLanes (Loop& loop, const LaneContext& c)
{
    const auto& s = c.s;
    for (int lane = 1; lane < numMelodyLanes; ++lane)
        if (s.lanes[(size_t) lane].on && s.lanes[(size_t) lane].role == LaneRole::response)
            makeRoom (loop, s, lane);

    for (int lane = 1; lane < numMelodyLanes; ++lane)
    {
        const auto& ls = s.lanes[(size_t) lane];
        if (! ls.on)
            continue;

        const auto base = laneBase (s, lane);
        const auto passes = s.variationOf (layerForLane (lane));
        Dice dice (base + (juce::int64) passes * 7919);

        if (ls.role == LaneRole::echo)
            writeEcho (loop, c, lane, dice);
        else if (ls.role == LaneRole::harmony)
            writeHarmony (loop, c, lane, dice);
        else
            writeMotifLane (loop, c, lane, dice, base, passes);
    }

    // The instruments last, out of the way of everything the lanes wrote.
    for (const auto lane : { violinLane, accordionLane })
    {
        if (! s.lanes[(size_t) lane].on)
            continue;

        const auto passes = s.variationOf (layerForLane (lane));
        Dice dice (laneBase (s, lane) + (juce::int64) passes * 7919);
        if (lane == violinLane)
            writeViolin (loop, c, dice);
        else
            writeAccordion (loop, c, dice);
    }
}

// --- Chords from a MIDI file ----------------------------------------------------------

// The file's key moves to the Key you pick, the shorter way round, and with it the Octave.
int transposeFor (const ImportedProgression& own, const Settings& s) noexcept
{
    auto shift = mod12 (s.key - own.keyRoot);
    if (shift > 6)
        shift -= 12;
    return shift + 12 * juce::jlimit (-2, 2, s.octave);
}

// Each slot's chord is what the file plays over it: the chord its notes make (for the left
// hand and the melody), and those notes as the voicing (the melody stays above them). A slot
// where nothing plays keeps the chord before it.
void placeOwnChords (Loop& loop, const ImportedProgression& own, const Settings& s, const Scale& scale)
{
    const auto shift = transposeFor (own, s);
    const auto flats = usesFlats (scale, s.key);
    auto firstHeard = -1;

    // The file's own bars; a longer loop plays them again.
    const auto inputSteps = own.numBars * own.barSteps;
    const auto inputSlots = juce::jlimit (1, loop.numSlots, inputSteps / loop.stepsPerSlot);

    for (int slot = 0; slot < inputSlots; ++slot)
    {
        const auto from = (float) (slot * loop.stepsPerSlot), to = from + (float) loop.stepsPerSlot;
        std::array<float, 12> weights {};
        std::array<bool, 128> sounding {};
        auto lowest = 128;

        for (const auto& n : own.notes)
        {
            const auto overlap = juce::jmin (n.start + n.length, to) - juce::jmax (n.start, from);
            const auto pitch = juce::jlimit (0, 127, n.pitch + shift);
            if (overlap <= 0.0f)
                continue;

            weights[(size_t) mod12 (pitch)] += overlap;
            if (overlap >= juce::jmin (2.0f, (to - from) * 0.5f))
            {
                sounding[(size_t) pitch] = true;
                lowest = juce::jmin (lowest, pitch);
            }
        }

        auto& chord = loop.chords[(size_t) slot];
        const auto heard = recogniseChord (weights, lowest < 128 ? mod12 (lowest) : -1);
        if (heard.root < 0)
        {
            if (slot > 0)
                chord = loop.chords[(size_t) slot - 1];
            continue;
        }

        if (firstHeard < 0)
            firstHeard = slot;

        chord = {};
        chord.root = heard.root;
        chord.toneMask = heard.toneMask;
        chord.shape.tones = heard.tones;
        chord.shape.root = mod12 (heard.root - s.key);

        // Its degree in the scale: the one on its root, or the one a semitone away, flattened or sharpened.
        for (const auto accidental : { 0, -1, 1 })
        {
            const auto it = std::find (scale.steps.begin(), scale.steps.end(), mod12 (chord.shape.root - accidental));
            if (it != scale.steps.end())
            {
                chord.shape.degree = (int) std::distance (scale.steps.begin(), it);
                chord.shape.accidental = accidental;
                break;
            }
        }

        for (int t = 0; t < numTones; ++t)
            if (((chord.toneMask >> t) & 1) != 0
                && std::find (scale.steps.begin(), scale.steps.end(), mod12 (chord.shape.root + heard.tones[(size_t) t])) == scale.steps.end())
                chord.shape.borrowed = true;

        setName (chord.name, getChordName (chord.root, chord.shape, chord.toneMask, spellsWithFlats (chord.shape, flats)));

        // The voicing: the lowest note and the top ones, as many as a hand holds.
        std::array<int, 128> pitches {};
        auto numPitches = 0;
        for (int pitch = 0; pitch < 128; ++pitch)
            if (sounding[(size_t) pitch])
                pitches[(size_t) numPitches++] = pitch;

        const auto skip = juce::jmax (0, numPitches - maxChordNotes);
        for (int i = 0; i < numPitches; ++i)
            if (i == 0 || i > skip)
                chord.notes[(size_t) chord.numNotes++] = pitches[(size_t) i];
    }

    // Before the first chord the loop is already in it.
    for (int slot = 0; slot < firstHeard; ++slot)
        loop.chords[(size_t) slot] = loop.chords[(size_t) firstHeard];

    for (int slot = inputSlots; slot < loop.numSlots; ++slot)
        loop.chords[(size_t) slot] = loop.chords[(size_t) (slot % inputSlots)];

    for (int round = 0; round * inputSteps < loop.totalSteps(); ++round)
    {
        for (const auto& n : own.notes)
        {
            Note note;
            note.start    = n.start + (float) (round * inputSteps);
            note.length   = n.length;
            note.velocity = juce::jlimit (0.06f, 1.0f, n.velocity);
            note.pitch    = juce::jlimit (0, 127, n.pitch + shift);
            note.channel  = channelFor (Part::chords, s.splitChannels);
            note.slot     = juce::jlimit (0, loop.numSlots - 1, (int) note.start / loop.stepsPerSlot);
            note.part     = Part::chords;
            addNote (loop, note);
        }
    }
}
} // namespace

const std::vector<const char*>& getProgressions (const Style& style, bool minorTonic, int library)
{
    if (library >= 2)
        return minorTonic ? style.minorProgressions : style.majorProgressions;
    if (library == 1)
        return minorTonic ? style.library1Minor : style.library1Major;
    return minorTonic ? style.originalMinor : style.originalMajor;
}

void varyProgression (juce::StringArray& tokens, juce::int64 seed, int variations, const Scale& scale, int library)
{
    for (int v = 1; v <= variations; ++v)
    {
        Dice vd (seed + (juce::int64) v * 7919 + 1);
        substitute (tokens, vd, 0.3f, scale, library);
    }
}

std::vector<ChordShape> generateProgression (const Settings& s, std::vector<int>* halves)
{
    const auto& scale = getScale (s.scale);
    const auto& progressions = getProgressions (styleFor (s), hasMinorTonic (scale), s.library);

    // The third die of the sequence generate() rolls, from the chords' seed.
    const auto seed = s.seedOf (Layer::chords);
    Dice dice (seed);
    dice.pick (1);
    dice.pick (1);
    auto tokens = juce::StringArray::fromTokens (progressions[(size_t) dice.pick (progressions.size())], " ", "");
    varyProgression (tokens, seed, s.variationOf (Layer::chords), scale, s.library);

    std::vector<int> lengths;
    auto chords = parseProgression (tokens.joinIntoString (" "), scale, lengths);
    if (halves != nullptr)
        *halves = lengths;
    return chords;
}

void leaveRoom (Loop& loop, const Accompaniment& room)
{
    if (room.steps <= 0)
        return;

    const auto busyAt = [&] (float time)
    {
        return room.busy[(size_t) (juce::jmax (0, (int) std::floor (time)) % room.steps)];
    };
    auto written = 0, lastSlot = -1;
    auto firstVoicing = -1.0f;
    for (int i = 0; i < loop.numNotes; ++i)
    {
        auto note = loop.notes[(size_t) i];
        if (note.part == Part::chords)
        {
            if (note.slot != lastSlot)
            {
                lastSlot = note.slot;
                firstVoicing = note.start;
            }

            if (note.start - firstVoicing <= 0.6f)
            {
                const auto end = juce::jmin (loop.totalSteps(), (note.slot + 1) * loop.stepsPerSlot);
                note.length = juce::jmax (note.length, end - note.start - 0.12f);
            }
            else
                continue;
        }
        else if (note.part != Part::bass && (busyAt (note.start) || busyAt (note.start + 1.0f)))
            continue;

        loop.notes[(size_t) written++] = note;
    }
    loop.numNotes = written;
}

void generate (Loop& loop, const Settings& settings, const ImportedProgression* own, const analysis::ChordChart* chart)
{
    // The song's energy moves the knobs and takes lanes out; at Groove the settings stay as they are.
    auto interpreted = settings;
    if (interpreted.library >= 4)
    {
        const auto feel = moodPerformance (settings.style).feel;
        const auto rhythmic = feel == MoodFeel::dance || feel == MoodFeel::clockwork;
        if (settings.interpretation == 1)
        {
            interpreted.density *= 0.66f;
            interpreted.melody *= 0.74f;
            interpreted.complexity *= 0.86f;
        }
        else if (settings.interpretation == 2)
        {
            interpreted.sustain = juce::jmin (1.0f, interpreted.sustain + (rhythmic ? 0.08f : 0.19f));
            interpreted.roll = juce::jmin (1.0f, interpreted.roll + (rhythmic ? 0.0f : 0.18f));
        }
        else if (settings.interpretation == 3)
        {
            interpreted.density = juce::jmin (1.0f, interpreted.density * 1.42f);
            interpreted.melody = juce::jmin (1.0f, interpreted.melody * 1.28f);
            interpreted.complexity = juce::jmin (1.0f, interpreted.complexity * 1.25f);
        }
    }
    const auto s = shapeForEnergy (interpreted);
    const auto* performance = s.library >= 4 ? &moodPerformance (s.style) : nullptr;
    const auto& style = styleFor (s);
    const auto& scale = getScale (s.scale);
    if (own != nullptr && own->isEmpty())
        own = nullptr;
    if (chart != nullptr && (chart->isEmpty() || own != nullptr))
        chart = nullptr;

    // Chords from a file or a sample set the length, unless Length is a multiple of it: they then
    // repeat, and the melody writes something new over each round.
    const auto inputBars = own != nullptr ? own->numBars : chart != nullptr ? chart->numBars : 0;
    const auto repeated = inputBars > 0 && s.bars > inputBars && s.bars % inputBars == 0;
    const auto bars = juce::jlimit (1, maxBars, inputBars > 0 ? (repeated ? s.bars : inputBars) : s.bars);
    const auto roundBars = inputBars > 0 ? juce::jmin (bars, inputBars) : bars;

    // Sample charts use 4/4. MIDI files bring their own meter.
    loop.clear();
    loop.numBars = bars;
    loop.barSteps = own != nullptr ? own->barSteps : chart != nullptr ? stepsPerBar : stepsPerMeter (s.meter);
    const auto bs = loop.barSteps;
    const auto changeSteps = own != nullptr ? own->stepsPerChange : chart != nullptr ? chart->stepsPerSlot : stepsPerChange (s.changes, bs);
    loop.stepsPerSlot = juce::jmin (changeSteps, loop.totalSteps());
    loop.numSlots = juce::jlimit (1, maxSlots, loop.totalSteps() / loop.stepsPerSlot);

    // --- Pick the cells ------------------------------------------------------------------
    // The rhythm and the melody draw from one sequence of dice, each from its own seed.
    const auto rhythmSeed = s.seedOf (Layer::rhythm), melodySeed = s.seedOf (Layer::melody);
    const auto& playing = playingFor (s);

    // In 3/4 the mood and the playing style bring their waltz cells.
    const auto waltz = bs != stepsPerBar;
    const auto& waltzCells = getWaltzCells (s.style);
    const auto& playingBars = waltz ? getWaltzPlayingBars (s.playing) : playing.chordBars;
    const auto latestCells = s.library >= 2;
    const auto& moodChords  = latestCells ? style.chordBars : style.earlierChordBars;
    const auto& chordCells  = playingBars.empty() ? (waltz ? waltzCells.chordBars : moodChords) : playingBars;
    const auto& bassCells   = waltz ? waltzCells.bassBars : style.bassBars;
    const auto& melodyCells = waltz ? waltzCells.melodyBars : latestCells ? style.melodyBars : style.earlierMelodyBars;
    const auto& answerCells = waltz ? waltzCells.answerBars : latestCells ? style.answerBars : style.earlierAnswerBars;

    Dice dice (rhythmSeed, melodySeed);
    dice.use (rhythmStream);
    auto chordA = parseBar (chordCells[(size_t) dice.pick (chordCells.size())]);
    auto bassBar = parseBar (bassCells[(size_t) dice.pick (bassCells.size())]);
    dice.pick (1); // the progression's die, see generateProgression

    const auto callIndex = dice.pick (melodyCells.size());
    auto otherIndex = dice.pick (melodyCells.size());
    if (otherIndex == callIndex && melodyCells.size() > 1)
        otherIndex = (otherIndex + 1) % (int) melodyCells.size();
    const auto answerIndex = dice.pick (answerCells.size());

    auto chordA2 = chordA;
    mutateChords (chordA2, dice, 0.25f);

    // The melody's bars: A the call, A2 its sequence, C a second idea, B and B2 the answers.
    dice.use (melodyStream);
    MelodyBar mA  { parseBar (melodyCells[(size_t) callIndex]), makeContour (dice, s), false };
    MelodyBar mC  { parseBar (melodyCells[(size_t) otherIndex]), makeContour (dice, s), false };
    MelodyBar mB  { parseBar (answerCells[(size_t) answerIndex]), makeContour (dice, s), true };
    MelodyBar mA2 { mA.rhythm, varyContour (mA.moves, dice, 0.3f), false };
    MelodyBar mB2 { mB.rhythm, varyContour (mB.moves, dice, 0.4f), true };
    dice.use (rhythmStream);
    mutateMelody (mA2.rhythm, dice, 0.3f);
    mutateMelody (mB2.rhythm, dice, 0.3f);

    // A layer past its own number of variations still rolls its dice, into a copy, so the
    // other layer draws what it would.
    const auto rhythmPasses = s.variationOf (Layer::rhythm), melodyPasses = s.variationOf (Layer::melody);
    for (int v = 1; v <= juce::jmax (rhythmPasses, melodyPasses); ++v)
    {
        Dice vd (rhythmSeed + (juce::int64) v * 7919, melodySeed + (juce::int64) v * 7919);
        const auto varyRhythm = v <= rhythmPasses, varyMelody = v <= melodyPasses;

        auto a = chordA, a2 = chordA2;
        mutateChords (a, vd.use (rhythmStream), 0.15f);
        mutateChords (a2, vd, 0.15f);
        if (varyRhythm)
        {
            chordA = a;
            chordA2 = a2;
        }

        for (auto* m : { &mA, &mA2, &mB, &mB2, &mC })
        {
            auto rhythm = m->rhythm;
            mutateMelody (rhythm, vd.use (rhythmStream), 0.15f);
            const auto moves = varyContour (m->moves, vd.use (melodyStream), 0.15f);
            if (varyRhythm)
                m->rhythm = rhythm;
            if (varyMelody)
                m->moves = moves;
        }
    }

    // The melody's bars of a later round of repeated chords: the same steps as above (cells,
    // contours, sequences, the variation passes) from the seeds moved by the round.
    auto makeMelodySet = [&] (int round)
    {
        const auto shift = (juce::int64) round * 15485863;
        Dice rd (rhythmSeed + shift, melodySeed + shift);
        rd.use (rhythmStream);
        const auto call = rd.pick (melodyCells.size());
        auto other = rd.pick (melodyCells.size());
        if (other == call && melodyCells.size() > 1)
            other = (other + 1) % (int) melodyCells.size();
        const auto answer = rd.pick (answerCells.size());

        rd.use (melodyStream);
        MelodySet set { { parseBar (melodyCells[(size_t) call]), makeContour (rd, s), false },
                        {}, { parseBar (answerCells[(size_t) answer]), makeContour (rd, s), true }, {},
                        { parseBar (melodyCells[(size_t) other]), makeContour (rd, s), false } };
        set.a2 = { set.a.rhythm, varyContour (set.a.moves, rd, 0.3f), false };
        set.b2 = { set.b.rhythm, varyContour (set.b.moves, rd, 0.4f), true };
        rd.use (rhythmStream);
        mutateMelody (set.a2.rhythm, rd, 0.3f);
        mutateMelody (set.b2.rhythm, rd, 0.3f);

        for (int v = 1; v <= juce::jmax (rhythmPasses, melodyPasses); ++v)
        {
            Dice vd (rhythmSeed + shift + (juce::int64) v * 7919, melodySeed + shift + (juce::int64) v * 7919);
            for (auto* m : { &set.a, &set.a2, &set.b, &set.b2, &set.c })
            {
                auto rhythm = m->rhythm;
                mutateMelody (rhythm, vd.use (rhythmStream), 0.15f);
                const auto moves = varyContour (m->moves, vd.use (melodyStream), 0.15f);
                if (v <= rhythmPasses)
                    m->rhythm = rhythm;
                if (v <= melodyPasses)
                    m->moves = moves;
            }
        }

        return set;
    };

    std::array<Bar, maxBars> chordBars;
    std::array<MelodyBar, maxBars> melodyBars;
    std::array<bool, maxBars> resting {};
    std::vector<MelodySet> sets { MelodySet { mA, mA2, mB, mB2, mC } };
    for (int round = 1; round * roundBars < bars; ++round)
        sets.push_back (makeMelodySet (round));

    for (int b = 0; b < bars; ++b)
    {
        chordBars[(size_t) b] = b % 2 == 1 ? chordA2 : chordA;

        // Repeated chords: the first round has the melody above, every later round its own,
        // from seeds of its own, and the phrases start on the other half of the pattern.
        melodyBars[(size_t) b] = phraseBar (sets[(size_t) (b / roundBars)], b, roundBars);
        if (performance != nullptr)
        {
            const auto& set = sets[(size_t) (b / roundBars)];
            const auto inRound = b % roundBars;
            const auto role = performance->phrase[inRound % 8];
            switch (role)
            {
                case 'A': melodyBars[(size_t) b] = set.a; break;
                case 'a': melodyBars[(size_t) b] = set.a2; break;
                case 'B': melodyBars[(size_t) b] = set.b; break;
                case 'b': melodyBars[(size_t) b] = set.b2; break;
                case 'C':
                case 'c': melodyBars[(size_t) b] = set.c; break;
                case '-': resting[(size_t) b] = true; break;
                default: break;
            }

            if (s.interpretation == 1 && inRound % 8 == 5)
                resting[(size_t) b] = true;
            if (s.interpretation == 3 && resting[(size_t) b])
            {
                resting[(size_t) b] = false;
                melodyBars[(size_t) b] = set.b2;
            }
            if (role != '-' && inRound + 1 == roundBars && inRound > 0 && roundBars % 8 != 0)
                melodyBars[(size_t) b] = set.b;

            if (s.playing == 0 && (performance->feel == MoodFeel::ostinato || s.interpretation == 2)
                && inRound % 8 != 7)
                chordBars[(size_t) b] = chordA;
        }
    }

    // Improvised: every bar after the first bends its motif and its rhythm a little.
    if (playing.improvise)
    {
        Dice improviseDice (melodySeed ^ 0x1b873593);
        for (int b = 1; b < bars; ++b)
        {
            auto& m = melodyBars[(size_t) b];
            mutateMelody (m.rhythm, improviseDice, 0.35f);
            m.moves = varyContour (m.moves, improviseDice, 0.35f);
        }
    }

    // The knobs use their own dice, so turning one doesn't change which cells were picked.
    // The playing style moves them; Melody at 0 % stays silent.
    const auto density = juce::jlimit (0.0f, 1.0f, s.density + playing.density);
    const auto melodyAmount = s.melody <= 0.0f ? 0.0f : juce::jlimit (0.0f, 1.0f, s.melody + playing.melody);
    Dice shapeDice (rhythmSeed ^ 0x5f3759df);
    Dice melodyDice (rhythmSeed ^ 0x2545F491);
    for (int b = 0; b < bars; ++b)
    {
        shapeChords (chordBars[(size_t) b], shapeDice, density);
        shapeMelody (melodyBars[(size_t) b].rhythm, melodyDice, melodyAmount);
    }

    // --- The chords -----------------------------------------------------------------------
    // A progression longer than the loop is cut; a shorter one repeats with the same voicings.
    const auto octave = juce::jlimit (-2, 2, s.octave);
    const auto centre = 62 + 12 * octave;
    std::vector<int> halves;
    auto progression = generateProgression (s, &halves);

    // A chart's chords, one per slot; a chord over two slots is one chord, held.
    std::vector<int> slotChord; // the progression's chord in each slot, once through
    if (chart != nullptr)
    {
        progression.clear();
        const auto chartKey = analysis::keyRoot (juce::jmax (0, chart->key));
        for (int i = 0; i < juce::jmin (loop.numSlots, chart->numSlots); ++i) // once through: later rounds copy the voicings
        {
            // The chart's own shape when it heard more than a triad (a dominant 7, a sus4, ...).
            const auto triad = chart->chords[(size_t) i];
            const auto shape = chart->shapes[(size_t) i];
            if (i == 0 || triad != chart->chords[(size_t) (i - 1)] || shape != chart->shapes[(size_t) (i - 1)])
                progression.push_back (chordForShape (analysis::keyRoot (triad) - chartKey,
                                                      shape != 0 ? shape : analysis::triadShape (triad), scale));
            slotChord.push_back ((int) progression.size() - 1);
        }
    }

    // Chords half a change long split the slots in two, as long as a slot stays a beat long and
    // they fit; a whole chord then takes two slots and is held over both.
    const auto generated = own == nullptr && chart == nullptr;
    const auto hasHalves = generated && std::find (halves.begin(), halves.end(), 1) != halves.end();
    const auto halfSlot = loop.stepsPerSlot / 2;
    const auto needsSplit = generated && loop.stepsPerSlot >= 8 && std::any_of (s.chordPins.begin(), s.chordPins.end(),
        [&] (const ChordPin& pin)
        {
            const auto end = juce::jmin (loop.totalSteps(), pin.to);
            return pin.source == ChordSource::generated && pin.barSteps == bs && pin.from < end && pin.from % halfSlot == 0 && end % halfSlot == 0
                && (pin.from % loop.stepsPerSlot != 0 || end % loop.stepsPerSlot != 0);
        });
    const auto split = (hasHalves || needsSplit) && loop.stepsPerSlot >= 8 && loop.totalSteps() / halfSlot <= maxSlots;
    if (split)
    {
        loop.stepsPerSlot /= 2;
        loop.numSlots = juce::jlimit (1, maxSlots, loop.totalSteps() / loop.stepsPerSlot);
    }

    // Energy last, when the length of a chord is known.
    Dice energyDice (rhythmSeed ^ 0x3c6ef372);
    for (int b = 0; b < bars && melodyAmount > 0.0f; ++b)
    {
        applyEnergy (melodyBars[(size_t) b].rhythm, energyDice, s.energy, bs, loop.stepsPerSlot);
        if (resting[(size_t) b] && s.energy > 0.0f && s.energy < 0.95f)
            melodyBars[(size_t) b].rhythm.fill ('.');
    }

    // The comping too, with dice of its own so the melody stays as it was.
    Dice chordEnergyDice (rhythmSeed ^ 0x7f4a7c15);
    for (int b = 0; b < bars; ++b)
        applyChordEnergy (chordBars[(size_t) b], chordEnergyDice, s.energy, bs, loop.stepsPerSlot, b * bs);

    for (size_t i = 0; i < progression.size() && chart == nullptr; ++i)
        for (int k = 0; k < (split ? halves[i] : 1); ++k)
            slotChord.push_back ((int) i);

    std::array<int, maxSlots> pins;
    pins.fill (-1);
    auto hasPins = false;
    const auto source = own != nullptr ? ChordSource::midi : chart != nullptr ? ChordSource::chart : ChordSource::generated;
    for (int i = 0; i < (int) s.chordPins.size(); ++i)
    {
        const auto& pin = s.chordPins[(size_t) i];
        const auto end = juce::jmin (loop.totalSteps(), pin.to);
        if (pin.source != source || pin.barSteps != bs || pin.from < 0 || pin.from >= end
            || pin.from % loop.stepsPerSlot != 0 || end % loop.stepsPerSlot != 0)
            continue;

        std::fill (pins.begin() + pin.from / loop.stepsPerSlot,
                   pins.begin() + end / loop.stepsPerSlot, i);
        hasPins = true;
    }

    auto applyPin = [&] (LoopChord& chord, int pinIndex)
    {
        const auto& pin = s.chordPins[(size_t) pinIndex];
        chord.pin = pinIndex;
        chord.shape = chordForTriad (pin.root, pin.tones[third] == 3, scale);
        chord.shape.tones = pin.tones;
        chord.shape.borrowed = false;
        for (int t = 0; t < numTones; ++t)
            if ((pin.toneMask & (1 << t)) != 0
                && std::find (scale.steps.begin(), scale.steps.end(), mod12 (pin.root + pin.tones[(size_t) t])) == scale.steps.end())
                chord.shape.borrowed = true;

        chord.root = mod12 (s.key + pin.root);
        chord.toneMask = pin.toneMask;
        setName (chord.name, getChordName (chord.root, chord.shape, chord.toneMask,
                                         spellsWithFlats (chord.shape, usesFlats (scale, s.key))));
    };

    const auto distinct = own != nullptr ? 0 : juce::jmin (loop.numSlots, (int) slotChord.size());
    const auto complexity = juce::jlimit (0.0f, 1.0f, s.complexity);
    std::array<Voiced, maxSlots> voiced {};

    if (own != nullptr)
    {
        placeOwnChords (loop, *own, s, scale);

        // A file with its own low notes under a chord plays its own left hand there.
        for (int i = 0; i < loop.numSlots; ++i)
        {
            auto& chord = loop.chords[(size_t) i];
            if (pins[(size_t) i] >= 0)
                applyPin (chord, pins[(size_t) i]);

            voiceBass (chord, s.bass, centre);
            if (chord.numNotes > 0 && chord.notes[0] < centre - 12)
                chord.numBass = 0;
        }
    }

    // With revoice, the rounds after the first are voiced too (the same chords, another shape).
    const auto voicedSlots = (s.revoice || hasPins) && distinct > 0 ? loop.numSlots : distinct;

    for (int i = 0; i < voicedSlots; ++i)
    {
        const auto first = i % distinct; // the slot of this chord in the first round
        const auto round = i / distinct;
        auto& chord = loop.chords[(size_t) i];
        const auto pinIndex = pins[(size_t) i];
        const auto* pin = pinIndex >= 0 ? &s.chordPins[(size_t) pinIndex] : nullptr;
        if (i > 0 && pinIndex == pins[(size_t) (i - 1)]
            && (pin != nullptr || (round == (i - 1) / distinct && slotChord[(size_t) first] == slotChord[(size_t) ((i - 1) % distinct)])))
        {
            chord = loop.chords[(size_t) i - 1];
            voiced[(size_t) i] = voiced[(size_t) i - 1];
            continue;
        }

        if (round > 0 && ! s.revoice && pin == nullptr && pins[(size_t) first] < 0)
        {
            chord = loop.chords[(size_t) first];
            voiced[(size_t) i] = voiced[(size_t) first];
            continue;
        }

        chord.shape = progression[(size_t) slotChord[(size_t) first]];
        if (pin != nullptr)
            applyPin (chord, pinIndex);
        else
            chord.root = mod12 (s.key + chord.shape.root);

        // Its own dice per chord, so the others keep their voicing when one changes. A later round
        // keeps the tones of the first and draws its voicing again.
        const auto jitterSeed = pin != nullptr ? pin->from * 104729LL + 17
                                              : (juce::int64) s.seedOf (Layer::chords) * 0x9E3779B1LL + first * 104729 + 17;
        juce::Random jitter (jitterSeed);
        const auto richness = juce::jlimit (0, 3, (int) std::floor (style.richness + (complexity - 0.5f) * 3.2f
                                                                     + (jitter.nextFloat() - 0.5f) * 0.8f));
        chord.toneMask = pin != nullptr ? pin->toneMask : chooseTones (chord.shape, richness);

        // Without a left hand the right hand keeps the root unless the chord is rich enough to imply it.
        auto playedTones = 0;
        for (int t = 0; t < numTones; ++t)
            playedTones += ((chord.toneMask >> t) & 1) != 0 ? 1 : 0;
        const auto withRoot = s.bass == BassMode::off ? pin != nullptr || playedTones < 5 : playedTones < 4;

        if (round > 0 && pin == nullptr)
            jitter.setSeed (jitterSeed + (juce::int64) round * 7919);

        voiced[(size_t) i] = voiceRightHand (chord, withRoot, centre, richness, i > 0 ? &voiced[(size_t) i - 1] : nullptr, jitter, s.library,
                                             s.voicing, s.revoice && round > 0 && pin == nullptr ? &voiced[(size_t) (i - distinct)] : nullptr);
        chord.numNotes = voiced[(size_t) i].num;
        for (int n = 0; n < chord.numNotes; ++n)
            chord.notes[(size_t) n] = voiced[(size_t) i].notes[(size_t) n];

        // The name says what sounds: the left hand's root and the tones of the voicing.
        chord.toneMask = bit (rootTone);
        for (int n = 0; n < chord.numNotes; ++n)
            if (const auto tone = toneOf (chord.shape, chord.notes[(size_t) n] - chord.root); tone >= 0)
                chord.toneMask |= bit ((Tone) tone);
        setName (chord.name, getChordName (chord.root, chord.shape, chord.toneMask, spellsWithFlats (chord.shape, usesFlats (scale, s.key))));

        voiceBass (chord, s.bass, centre);
    }

    for (int i = voicedSlots; i < loop.numSlots && distinct > 0; ++i)
        loop.chords[(size_t) i] = loop.chords[(size_t) (i % distinct)];

    const auto total = loop.totalSteps();
    const auto sustain = juce::jlimit (0.0f, 1.0f, s.sustain);
    const auto gate = 0.3f + 0.7f * sustain;
    const auto pedal = juce::jlimit (0.0f, 1.0f, (sustain - 0.7f) / 0.3f); // the top of Sustain holds until the change
    const auto roll = juce::jlimit (0.0f, 1.0f, s.roll);
    const auto humanise = juce::jlimit (0.0f, 1.0f, s.humanise);

    auto slotAt = [&loop] (int step) { return juce::jmin (step / loop.stepsPerSlot, loop.numSlots - 1); };

    // A chord held over two slots doesn't change between them.
    auto isChange = [&loop] (int slot) { return slot == 0 || ! loop.chords[(size_t) slot].sameAs (loop.chords[(size_t) slot - 1]); };
    auto stepsToChange = [&loop, total] (int step, int slot)
    {
        auto next = slot + 1;
        while (next < loop.numSlots && loop.chords[(size_t) next].sameAs (loop.chords[(size_t) slot]))
            ++next;
        return (float) (juce::jmin (total, next * loop.stepsPerSlot) - step);
    };

    // A short chord or hand edit gets a hit where it starts when the comping has none in it.
    for (int slot = 0; (split || hasPins) && slot < loop.numSlots; ++slot)
    {
        const auto editedChange = pins[(size_t) slot] >= 0 || (slot > 0 && pins[(size_t) (slot - 1)] >= 0);
        if (! (editedChange || (split && slot > 0)) || ! isChange (slot))
            continue;

        const auto from = slot * loop.stepsPerSlot;
        auto hit = false;
        for (int step = from; step < juce::jmin (total, from + loop.stepsPerSlot) && ! hit; ++step)
            hit = isChordHit (chordBars[(size_t) (step / bs)][(size_t) (step % bs)]);

        auto& bar = chordBars[(size_t) (from / bs)];
        if (! hit)
            bar[(size_t) (from % bs)] = hasDigits (bar) ? '1' : 'x';
    }

    // --- Right hand ----------------------------------------------------------------------
    // A progression from a file has played its own notes already.
    for (int step = 0; step < (own != nullptr ? 0 : total); ++step)
    {
        const auto& bar = chordBars[(size_t) (step / bs)];
        const auto c = bar[(size_t) (step % bs)];
        if (! isChordHit (c))
            continue;

        auto slot = slotAt (step);
        if (c == 'n')
            slot = (slot + 1) % loop.numSlots;

        const auto& chord = loop.chords[(size_t) slot];
        if (chord.numNotes == 0)
            continue;

        const auto held = (float) juce::jmin (heldFrom (bar, step % bs), bs - step % bs);
        const auto untilChange = c == 'n' ? stepsToChange (step, slotAt (step)) + (float) loop.stepsPerSlot
                                          : stepsToChange (step, slot);
        const auto articulation = performance != nullptr && ! isDigit (c)
                                ? 1.0f + (performance->chordGate - 1.0f) * (1.0f - pedal) : 1.0f;
        const auto length = juce::jmax (0.25f, (held * gate * (1.0f - pedal)
                                          + juce::jmax (held * gate, untilChange) * pedal) * articulation);

        // Its own dice per step, so a cell that changes doesn't move the others.
        juce::Random pick ((juce::int64) rhythmSeed * 0x9E3779B1LL + step * 7919 + 3);
        const auto timingRoll = pick.nextFloat();
        const auto tight = performance != nullptr && (performance->feel == MoodFeel::dance || performance->feel == MoodFeel::clockwork);
        const auto laidBack = humanise * ((0.04f + 0.12f * timingRoll) * (tight ? 0.3f : 1.0f)
                                       + (performance != nullptr ? performance->chordDelay : 0.0f));

        // One weight per hit, so a chord is played harder or softer as a whole, plus a little per finger.
        const auto handWeight = 1.0f + (pick.nextFloat() - 0.5f) * unevenness (s) * 0.6f;

        auto addChordNote = [&] (int pitch, float offset, float velocity)
        {
            Note note;
            note.start    = (float) step + offset + laidBack;
            note.length   = juce::jmax (0.2f, length - offset);
            note.velocity = juce::jlimit (0.06f, 1.0f, velocity * handWeight * (1.0f + (pick.nextFloat() - 0.5f) * unevenness (s) * 0.2f));
            note.pitch    = juce::jlimit (0, 127, pitch);
            note.channel  = channelFor (Part::chords, s.splitChannels);
            note.slot     = slot;
            note.part     = Part::chords;
            addNote (loop, note);
        };

        if (isDigit (c))
        {
            const auto index = c - '1';
            const auto pitch = chord.notes[(size_t) (index % chord.numNotes)] + 12 * (index / chord.numNotes);
            addChordNote (pitch, 0.0f, 0.5f);
            continue;
        }

        // Inner voices softer than the top one, the way a hand weighs a chord.
        const auto base = c == 'X' ? 0.72f : (c == 'g' ? 0.36f : (c == 'n' ? 0.6f : 0.56f));
        for (int n = 0; n < chord.numNotes; ++n)
        {
            const auto top = n == chord.numNotes - 1;
            addChordNote (chord.notes[(size_t) n], (float) n * roll * 0.22f, base * (top ? 1.08f : 0.94f));
        }
    }

    // --- Left hand -----------------------------------------------------------------------
    if (s.bass != BassMode::off)
    {
        Dice bassEnergyDice (rhythmSeed ^ 0x1f83d9ab);
        for (int b = 0; b < bars; ++b)
        {
            // Energy first, then every chord change gets its root, whatever the cell says.
            auto cells = bassBar;
            applyBassEnergy (cells, bassEnergyDice, s.energy, bs, loop.stepsPerSlot, b * bs);
            for (int i = 0; i < bs; ++i)
            {
                const auto step = b * bs + i;
                const auto pushedInto = i > 0 && cells[(size_t) i - 1] == 'n';
                if (step % loop.stepsPerSlot == 0 && isChange (slotAt (step)) && ! isBassHit (cells[(size_t) i]) && ! pushedInto)
                    cells[(size_t) i] = 'x';
            }

            for (int i = 0; i < bs; ++i)
            {
                const auto c = cells[(size_t) i];
                if (! isBassHit (c))
                    continue;

                const auto step = b * bs + i;
                auto slot = slotAt (step);
                if (c == 'n')
                    slot = (slot + 1) % loop.numSlots;

                const auto& chord = loop.chords[(size_t) slot];
                if (chord.numBass == 0)
                    continue;

                const auto held = (float) juce::jmin (heldFrom (cells, i), bs - i);
                auto length = juce::jmax (held * juce::jmax (gate, 0.85f), stepsToChange (step, slotAt (step)) * pedal);

                // A bass note never rings into the next one.
                auto next = i + 1;
                while (next < bs && ! isBassHit (cells[(size_t) next]))
                    ++next;
                length = juce::jmin (length, (float) (next - i) - 0.05f + (next == bs ? 1.0f : 0.0f));

                juce::Random pick ((juce::int64) rhythmSeed * 0x9E3779B1LL + step * 7919 + 57);
                const auto velocity = (step % bs == 0 ? 0.66f : 0.6f) * (1.0f + (pick.nextFloat() - 0.5f) * unevenness (s) * 0.5f);

                auto addBassNote = [&] (int pitch)
                {
                    Note note;
                    note.start    = (float) step + humanise * pick.nextFloat() * 0.05f;
                    note.length   = juce::jmax (0.25f, length);
                    note.velocity = juce::jlimit (0.06f, 1.0f, velocity);
                    note.pitch    = juce::jlimit (0, 127, pitch);
                    note.channel  = channelFor (Part::bass, s.splitChannels);
                    note.slot     = slot;
                    note.part     = Part::bass;
                    addNote (loop, note);
                };

                // The fifth and the octave stay under the right hand: the fifth goes below the root then.
                const auto rightHandBottom = chord.numNotes > 0 ? chord.notes[0] : 128;
                const auto fifthAbove = chord.bass[0] + chord.shape.tones[fifth];
                if (c == 'f')
                    addBassNote (fifthAbove < rightHandBottom ? fifthAbove : fifthAbove - 12);
                else if (c == 'o')
                    addBassNote (chord.bass[0] + 12 < rightHandBottom ? chord.bass[0] + 12 : chord.bass[0]);
                else if (c == 'n')
                    addBassNote (chord.bass[0]);
                else
                    for (int n = 0; n < chord.numBass; ++n)
                        addBassNote (chord.bass[(size_t) n]);
            }
        }
    }

    // --- Melody ----------------------------------------------------------------------------
    {
        // Degree 0 is the key's root an octave above middle C's neighbourhood; the melody sits
        // above the chords, from about a fourth over the centre to two octaves up.
        const MelodyScale ms { scale, 60 + 12 * octave + s.key };
        auto lowDegree = -numDegrees, highDegree = 3 * numDegrees;
        while (ms.midiOf (lowDegree) < centre + 5)
            ++lowDegree;
        while (ms.midiOf (highDegree) > centre + 26)
            --highDegree;

        Dice anchorDice (melodySeed ^ 0x6b43a9b5);
        const auto anchor = lowDegree + 2 + anchorDice.pick (4);
        auto degree = anchor;

        const auto graceChance = juce::jmax (0.0f, melodyAmount - 0.5f) * 0.8f + (playing.improvise ? 0.2f : 0.0f);
        const Voice voice { Part::melody, melodySeed, true };
        for (int b = 0; b < bars; ++b)
        {
            juce::Random gestureDice ((juce::int64) (melodySeed ^ 0x625e9) + b * 7919);
            const auto gesture = performance != nullptr && s.energy > 0.1f && s.energy < 0.95f
                               && b % 4 == 2 && gestureDice.nextFloat() < 0.7f
                               ? performance->gesture : Gesture::none;
            const auto firstNote = loop.numNotes;
            const auto extraGrace = performance != nullptr && s.energy > 0.1f
                                  ? performance->grace + (gesture == Gesture::pickup ? 0.25f : 0.0f) : 0.0f;
            makeMelody (loop, melodyBars[(size_t) b], b, ms, lowDegree, highDegree, anchor, degree, b == bars - 1, graceChance + extraGrace,
                        style.octaveMelody || s.doubleTune || gesture == Gesture::octave, s, voice);
            if (gesture == Gesture::openFifth && s.bass != BassMode::off)
            {
                const auto start = b * bs;
                const auto slot = slotAt (start);
                const auto& chord = loop.chords[(size_t) slot];
                const auto pitch = chord.bass[0] + 7;
                if (chord.numBass > 0 && inChord (chord, pitch)
                    && (chord.numNotes == 0 || pitch < chord.notes[0]))
                {
                    Note fifthNote;
                    fifthNote.start = (float) start + 0.1f;
                    fifthNote.length = juce::jmin ((float) bs, stepsToChange (start, slot)) - 0.2f;
                    fifthNote.pitch = pitch;
                    fifthNote.velocity = 0.42f;
                    fifthNote.channel = channelFor (Part::bass, s.splitChannels);
                    fifthNote.slot = slot;
                    fifthNote.part = Part::bass;
                    addNote (loop, fifthNote);
                }
            }
            if (gesture == Gesture::commonTone && loop.numNotes > firstNote && b + 1 < bars)
            {
                auto& note = loop.notes[(size_t) (loop.numNotes - 1)];
                const auto edge = (b + 1) * bs;
                const auto next = slotAt (edge);
                if (inChord (loop.chords[(size_t) note.slot], note.pitch)
                    && inChord (loop.chords[(size_t) next], note.pitch))
                    note.length = (float) edge + 1.5f - note.start;
            }
        }

        // --- Melody lanes ------------------------------------------------------------------
        writeLanes (loop, { s, melodyCells, answerCells, melodyBars, ms, lowDegree, highDegree, centre, bars, roundBars });
    }

    // From library 3 on the levels follow the music, and the mood's touch says how much.
    if (hasTouch (s))
        playTouch (loop, s, own != nullptr);

    // Before: a player never hits twice at the same strength: a beat accent, a slow drift (the hand tires
    // and recovers), a different weight per hit (a chord moves as a whole, each finger a little
    // apart) and a soft rise and fall across each bar. A floor of the spread stays when Humanise
    // is down, more comes with it. Seeded by position, so the same loop always plays the same.
    else
    {
        const auto spread = 0.2f + 0.2f * humanise;
        const auto phaseA = (float) (rhythmSeed & 1023) * 0.0061f, phaseB = (float) (melodySeed & 1023) * 0.0043f;
        for (int i = 0; i < loop.numNotes; ++i)
        {
            auto& n = loop.notes[(size_t) i];
            const auto step = (int) std::floor (n.start + 0.5f);
            const auto inBar = ((step % bs) + bs) % bs;
            const auto partSalt = (juce::int64) n.part * 104729;

            // One roll per hit (shared by the notes of a chord), one per finger.
            juce::Random hit ((juce::int64) rhythmSeed * 0x9E3779B1LL + step * 15485863LL + partSalt + 17);
            juce::Random finger (hit.getSeed() ^ ((juce::int64) n.pitch * 2654435761LL));
            const auto hitRoll = (hit.nextFloat() + hit.nextFloat() + hit.nextFloat()) / 1.5f - 1.0f; // -1..1, bell shaped
            const auto fingerRoll = finger.nextFloat() - 0.5f;

            const auto accent = inBar == 0 ? 0.07f : (inBar % 4 == 0 ? 0.035f : (inBar % 2 == 0 ? 0.0f : -0.04f));
            const auto drift = 0.06f * std::sin ((float) step * 0.11f + phaseA) + 0.04f * std::sin ((float) step * 0.043f + phaseB);
            const auto contour = 0.04f * std::sin (juce::MathConstants<float>::pi * (float) inBar / (float) bs);

            const auto isChord = n.part == Part::chords;
            const auto factor = 1.0f + accent + drift + contour + hitRoll * spread + fingerRoll * (isChord ? 0.08f : 0.0f);
            n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity * juce::jmax (0.5f, factor));
        }
    }

    // Energy also plays harder or softer: 50 % leaves the velocities as written, 0 % takes
    // 30 % off, 100 % adds 30 %. Above 0.75 the velocity bends towards a ceiling of 0.95, so
    // full energy is driven, not harsh: only the rare accent gets near the top.
    // The song's energy plays a little harder or softer still.
    // From library 3 on everything sits 12 % lower: the touched levels played too hard. Older
    // libraries keep their velocities (DustyKeysTest fingerprints them).
    const auto touch = (1.0f + (juce::jlimit (0.0f, 1.0f, s.energy) - 0.5f) * 0.6f)
                       * (1.0f + (juce::jlimit (0.0f, 1.0f, s.songEnergy) - 0.5f) * 0.2f)
                       * (hasTouch (s) ? 0.88f : 1.0f);
    for (int i = 0; i < loop.numNotes; ++i)
    {
        auto& v = loop.notes[(size_t) i].velocity;
        v *= touch;
        if (hasTouch (s))
            v = softCeiling (v);
        else if (v > 0.75f)
            v = 0.95f - 0.2f * std::exp (-(v - 0.75f) * 3.0f);
        v = juce::jlimit (0.05f, hasTouch (s) ? touchCeiling : 0.95f, v);
    }

    if (s.loudness != 1.0f)
        for (int i = 0; i < loop.numNotes; ++i)
        {
            auto& v = loop.notes[(size_t) i].velocity;
            v = hasTouch (s) ? softCeiling (v * s.loudness) : v * s.loudness;
            v = juce::jlimit (0.05f, hasTouch (s) ? touchCeiling : 0.95f, v);
        }

    if (s.ringOut)
    {
        auto kept = 0;
        for (int i = 0; i < loop.numNotes; ++i)
            if (auto n = loop.notes[(size_t) i]; n.start < (float) loop.barSteps - 0.5f)
            {
                n.length = (float) loop.totalSteps() - n.start - 0.02f;
                loop.notes[(size_t) kept++] = n;
            }
        loop.numNotes = kept;
    }

    if (s.tuneOctave != 0)
        for (int i = 0; i < loop.numNotes; ++i)
            if (auto& n = loop.notes[(size_t) i]; n.part == Part::melody)
                if (const auto moved = n.pitch + 12 * s.tuneOctave; moved >= 36 && moved <= 103)
                    n.pitch = moved;

    tidyNotes (loop);
}

Loop generate (const Settings& settings, const ImportedProgression* own, const analysis::ChordChart* chart)
{
    Loop loop;
    generate (loop, settings, own, chart);
    return loop;
}
}
