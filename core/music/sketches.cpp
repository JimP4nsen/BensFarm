// Copied from DustyKeys (Source/Sketches.cpp, VstExperiments 88b3f12), changed only where marked "GAME:". Keep it close to the
// original so that changes there can be carried over (a diff against DustyKeys shows nothing else): the same
// settings and seeds then make the same loop as in the plugin.
#include "loop_generator.h"
#include <algorithm>

namespace lk
{
/*  Progressions and melody rhythms taken from a library of MIDI sketches, one set for each mood.
    The progressions are written like the moods' own (see LoopGenerator.cpp), the melody cells are
    the rhythm of a bar of the tune: 16 characters in 4/4, 12 in 3/4. The sketches add to the
    moods' lists, they don't replace them.
*/
namespace
{
struct Sketch
{
    std::vector<const char*> majorProgressions, minorProgressions, melodyBars, answerBars, waltzMelodyBars, waltzAnswerBars;
};

const std::vector<Sketch>& getSketches()
{
    // The same order as getStyles().
    static const std::vector<Sketch> sketches {
        // Study Session
        { { "1M/2 3p/2 2p/2 5d/2", "1M 1M 6m 4M", "4M/2 6m/2 6m/2 1M/2 1M/2 3m/2 1M/2 3m/2", "1M/2 5d/2 2p",
            "1M 3p 6m 4M", "1M/2 5d/2 3m/2 2p/2", "2m/2 6m/2 1M/2 5m/2 2m/2 4M/2 1M/2 5m/2", "1M 5m/2 5d/2 b7p 4M" },
          { "1m 3M 4m 6M", "1m 3M 7M 4p", "1m 3M 4m 6M 1m 3M 4m 6M", "1m 5m 7M 4m", "1m/2 6M/2 3M/2 7M/2",
            "1m/2 6M/2 4m/2 7M/2", "1m 7m 6M 6M", "1m 2m 3M 2m" },
          { "x---------x-x-x-", "..x---x---x---x-", "........x-x-x-x-", "x-x---x-----x---", "x---x---x---x---",
            "x-------x-x---x-" },
          { "..x---x-x-x-----", "x-x-x---X-------", "x-x---x-----x---" },
          { "x---x---x---", "x-----x---x-", "x-----x-x---", "x-------x-x-" },
          { "x---x---x---", "x-----x-x---" } },
        // Rainy Window
        { { "5d 2p 1M 1M", "1M 5m 4M 1M", "6m 6m 5d 5d 4M 2m 6m 6m", "6m 1M 6m 1M 6m 1M 6m 1M", "1M/2 5m/2 2m",
            "5d 2m 6m 1M", "1M 2p 3m 2p", "4M 6m 1M 1M" },
          { "1m 3M 5m 4p", "6M 7M 1m 5m", "7M/2 5m/2 2m/2 4p/2", "1m 6M 3M 5m", "1p 1p 6M 5m", "7M 5m 2m 4p",
            "1m/2 6M/2 4m/2 5m/2", "1m 1m 4m 5m" },
          { "x-----------x-x-", "x---------x---x-", "x---------x-x---", "x-------x-x-----", "x-x-X-----------",
            "..x-x-x---------" },
          { "x---------x-x---", "x-----x-----x---", "x-x-----X-------" },
          {  },
          {  } },
        // Dusty Jazz
        { { "1M/2 5d/2 2p/2 3m/2 5d/2 2p/2 1M", "6m 6m/2 4M/2 1d/2 5m/2 5m", "1M b3p 4M 5d",
            "1M/2 5d/2 2m 1M/2 5d/2 2m/2 4M/2", "5d 7m/2 2p/2 6m/2 1M/2 1M", "1M b3p b6p 5d",
            "1M/2 5d/2 2p/2 5M/2 2d/2 5M/2 2p/2 5M/2", "1M 2s 2m/2 2s/2 4M", "1M/2 5d/2 2m" },
          { "4m 6M/2 1m/2", "4m 7M/2 1s/2", "1m b2M 1m 7m", "1m/2 6M/2 3M/2 5d/2 1m/2 6M/2 3M/2 7M/2",
            "1p 6M/2 5m/2", "6M 2m/2 4M/2 1p 3M", "1m 3M/2 5m/2 7M 4m/2 b2M/2", "1m 3M 5m 6M/2 7M/2",
            "1m/2 7d/2 4m/2 6M/2 1m/2 7M/2 4m/2 6M/2" },
          { "x-x---x-x-x---x-", "..x-x-x-x-x---x-", "x-----x-x-x-x-x-", "x-x---x-x-x-x---", "..x-x-x-x-x-x---",
            "..x-x---x-x-x-x-" },
          { "x-x-x---x-x-x---", "x-x---x-x-x-x---", "x-x-x-x---x-x---" },
          {  },
          {  } },
        // Sunday Morning
        { { "1M 5m 2m 4M 1M 5m 2m 4M", "6m 3m 5d 2p 6m 3m 5d 2p", "1M/2 2m/2 4M", "2m 4M 6m 5m",
            "1M 3m/2 1M/2 2m/2 4M/2 4M", "1M 6m 4M 4m 1M 5d 1M 1M", "5m 2m/2 1M/2", "1M 3m 2p 5d 1M 3m 2p 5d" },
          { "1m 3M 5m 7M", "1m 6M 4m 7M", "1p 7M 4p 4p", "1p 3M 7M 4p", "1p 3M 4p 4p", "1m 7M 6M 6M",
            "1m/2 6M/2 3M 4m 6M", "1m/2 3M/2 4p" },
          { "..x---x-x-x---x-", "....x-x-x-x-x---", "x---x-x-x-x-----", "..x---x---x-x-x-", "x-x-x-x-X-------",
            "....x-x-x---x-x-" },
          { "....x-x-x-x-x---", "x---x-x-x---x---", "x-x-x-x-X-------" },
          {  },
          {  } },
        // Late Night
        { { "1M b3M", "1M 5d", "1M 3m" },
          { "1m 5d", "4m/2 1m/2", "6M 3M", "1m 1p", "1m 7M" },
          { "x-------------x-", "x---------x-----", "x-----------x---", "x-------X-------", "............x-x-",
            "....x-x---------" },
          { "x---------x-----", "x-----------x---", "..x-X-----------" },
          { "x-----x-----", "x---------x-", "x-------x---", "..x-------x-" },
          { "x---X-------", "x-----x-----" } },
        // Tape Bounce
        { { "1M/2 5d/2 6p/2 5d/2", "1M 5M 1M 2p/2 5M/2", "1M 6m b6p 5d", "1M 5d/2 4M/2", "1M 4M 4m 1M",
            "1M 5d 3m 7m/2 2p/2", "1s 1m 2m/2 b7M/2 5s", "1M 3h/2 5m/2 4M 4M" },
          { "1m 6M 3M 4p", "4m 4m 6M 1m", "6M/2 3M/2 b2M/2 4m/2", "1m/2 3M/2 7M/2 4p/2", "1m/2 3M/2 4m/2 6M/2",
            "1m 5d 1m 7M", "1p 1p 6M 7M 1p 1p 6M 7M", "1m 6M 7M 5d" },
          {  },
          {  },
          { "x-----x-x-x-", "x-x-x-----x-", "x---x-x---x-", "x-x-----x-x-" },
          {  } },
        // Montmartre
        { { "4M 6m 5d 2m 4M 5d 6m 3m", "4M 1M 5d 1M 4M 1M 5d 1M", "4M 1M 5m 5m", "1M 5d 2m 2m",
            "1M 4M 1M 4M 1M 4M 5d 5d", "1M 1M 3m 3m 4M 4M 1M 5d", "1M 1M 6m 4M 1M 5d 4M 6m" },
          { "1m 6M 3M 7M", "6M 7M 4p 1p", "1m 3M 4m 1m", "5m 4p 3M 7M", "3M 7M 1m 1m", "1m 6M 3M 5d 1m 6M 3M 7M",
            "1m 7M 6M 7M" },
          { "x-x-x-x-x-x-x-x-", "x-x-x-x-..x-x-x-", "..x-x-x-x-x-x-x-", "x-x-x-x-x---x-x-", "x-x-x---x-x-x-x-",
            "x-x-x-x---x-x-x-" },
          { "x-x-x-x-x-x-x---" },
          { "x-x---x-x-x-", "x-x-..x-x-x-", "x-x-x-x-x-x-", "x-x-x-x-..x-" },
          {  } },
    };
    return sketches;
}

struct LibraryProgressions
{
    std::vector<const char*> major = {}, minor = {};
    std::vector<const char*> retiredMajor = {}, retiredMinor = {};
    std::vector<const char*> chordBars = {}, melodyBars = {}, answerBars = {};
};

/*  Library 1: real house, disco and R&B progressions, heard only by sessions from this library on
    (see latestLibrary). They keep to the harmony the moods live by: no diminished chords, no
    secondary dominants in minor, one V with the leading tone at most. It also retires the two older
    progressions that broke those rules; library 0 still plays them, old sessions are built on them.
*/
const std::vector<LibraryProgressions>& getLibrary1()
{
    // The same order as getStyles().
    static const std::vector<LibraryProgressions> library {
        { { "1M 7d 6m 7d/2 3m/2" }, { "4m 7p 3M 1p" } },                     // Study Session
        {},                                                                  // Rainy Window
        { { "b5m 3m 2m/2 1M 1M/2" }, { "1m/2 6M/2 4m 6M 7p/2 5d/2" },        // Dusty Jazz
          {}, { "1m/2 7d/2 4m/2 6M/2 1m/2 7M/2 4m/2 6M/2" } },
        {},                                                                  // Sunday Morning
        { {}, { "4m/2 5d/2 1m" } },                                          // Late Night
        { {}, {}, { "1M 3h/2 5m/2 4M 4M" } },                                // Tape Bounce
        {},                                                                  // Montmartre
        { { "1M 2d 4M 5d", "1M 4M 4m 1M 2m 3m 4M 4m" }, {} },                // House Piano
        { { "1M b3M 5m 4M", "1M b6M b7M 4M", "4M b3M b2M 1M" },              // Deep House
          { "1m b2M 4m b2M", "1m 5m 4m 5m", "4m 1m 3m 7m" } },
        {},                                                                  // Garage Stabs
        { { "1M 1d 4M 4m 5d b6p 5m 5d" }, { "1m 4m 7p 3M 6M 2m 5s 5d" } },   // Piano House
        {},                                                                  // Melodic Techno
    };
    return library;
}

/*  Library 2: progressions from real lo-fi, R&B, soul, house and pop tracks, read from the notes and
    picked by the chord moves real progressions play, and the rhythms that come back within those
    tracks: comping bars, melody bars and the bars that close a phrase. Each entry is the mood it
    suits, in the same harmony as library 1. These cells are the first that a library adds to what
    the dice draw from, so a session from before library 2 keeps the cells it had (see
    Style::earlierChordBars).
*/
const std::vector<LibraryProgressions>& getLibrary2()
{
    // The same order as getStyles().
    static const std::vector<LibraryProgressions> library {
        // Study Session
        { { "2m/2 3m/2 4M/2 5d/2 1M 1M", "1M 2m 3m/2 1M/2 4M", "1M 6m 1M 4M" },
          { "1m 5m 6M 6M", "6M 5m 1m 1m", "6M 4m 1m 1m", "1m 1m 5m 1m 6M 6M 6M 6M", "1m 6M 1m 4m" },
          {}, {},
          { "x-x-x-----------", "x-------x-----x-", "x-x-----x---x---" },
          { "........x-x-x---", "..........x-x-x-", "....x-x-x-------", "......x---x---x-" },
          { "......x-X-------", "..x-....X-......" } },
        // Rainy Window
        { { "1M 2m 4M 4M", "1M 4M 1M 4M 1M 4M 3m 4M" },
          { "1m 1m 6M 5m", "6M 1m 4m 1m", "1m 1m 6M 7p 1m 1m 6M 5m", "1m/2 6M 6M/2 1m/2 6M 4m/2" },
          {}, {},
          { "x-------x-----x-", "x-x-x-------x---" },
          { "....x-------x-x-", "....x-x-....x-x-", "x-----x-----x-x-", "x-x-----x-x-----" },
          { "....x---X-------", "x---X-----------" } },
        // Dusty Jazz
        { { "1M 4M 2m 3m", "1M 2m/2 3m/2 4M 4M/2 3m/2" },
          { "1m 4m/2 1m/2 5m 6M/2 4m/2", "1m 6M/2 4m/2 1m 6M/2 7p/2", "4m/2 5m 5m/2 6M 1m" },
          {}, {},
          { "x---x---------x-", "....x-x-----x---" },
          { "..x-x---x-x-x---", "x--x--x--x--x-xx", ".x-xx---x-------", "........x---xx-x" },
          { "x-x-x---X---....", "...x--X---------" } },
        // Sunday Morning
        { { "2m 2m/2 3m/2 4M 4M", "4M/2 1M/2 2m/2 4M/2", "4M 4M 6m/2 1M/2 6m/2 1M/2" },
          { "1m 6M 4m 5m", "4m 1m 7p 6M", "1m 5m 6M 6M/2 7p/2" },
          {}, {},
          { "x-------x-----x-", "x---x---x-x-x---" },
          { "......x---x-x-x-", "....x-x---x-----", "....x-x-x---x---" },
          { "x-x-x---X---....", "x--X--.........." } },
        // Late Night
        { { "1M/2 6m/2 1M" },
          { "6M/2 1m 1m/2", "1m 5m/2 6M/2", "1m/2 7p/2 6M", "1m/2 4m 4m/2" },
          {}, {},
          { "x-------x-----x-" },
          { "....x-------x-x-", "......x---x---x-" },
          { "....x---X-------", "x---x---X-------" } },
        // Tape Bounce
        { { "1M 2m 1M 4M/2 2m/2", "1M/2 3m/2 4M 1M 4M" },
          { "1m/2 6M 6M/2 1m/2 6M 4m/2", "1m 4m/2 1m/2 5m 6M/2 4m/2", "6M 6M 1m 7p", "4m 4m/2 5m/2 6M 6M/2 1m/2" },
          {}, {},
          { "x---x-x---------", "x---x---------x-" },
          { "......x---x-x-x-", "..x-x-......x-x-", "......x-x-x-----", "..x-x-----x-x---" },
          { "......x-X-------", "x-....X-........" } },
        // Montmartre
        { { "4M 4M 4M 3m 5d 2m 3m 4M" },
          { "6M 4m 1m 7p", "1m 6M 4m 6M", "1m 1m 5m 5m 6M 6M 1m 4m", "1m/2 7p/2 4m/2 1m/2", "4m 1m 5m 1m",
            "1m/2 5m/2 6M/2 4m/2 1m/2 5m/2 6M/2 7p/2" },
          {}, {},
          { "x-x---x---x-----", "x-x-----x-x-----" },
          { "...x--x--x--x-x-", "......x-x-x-x-x-", "..x-..x-x-x-x-x-", "....x---x---x-x-" },
          { "x-X-............", "x-------..X-----" } },
        // House Piano
        { { "2m/2 4M/2 3m/2 4M/2" },
          { "1m 6M 6M 5m", "1m 5m 6M 7p 1m 4m 6M 7p", "1m 6M/2 7p/2 1m 4m/2 1m/2" },
          {}, {},
          { "x---x-x-----x---", "....x-----x---x-" },
          { "..x-x-..x-x-..x-", "..x-x-x-x-x-..x-", "x-x-..x-x-x-x-x-", "x-x-..x-x-..x-x-" },
          { "x-x-X---........", "x---x-X-........" } },
        // Deep House
        { { "4M 2m 3m 3m", "4M 1M 6m 6m", "2m 3m/2 6m/2 2m 6m/2 1M/2" },
          { "1m/2 6M 5m/2 1m/2 6M 7p/2", "1m 7p 6M 5m", "1m 5m 6M/2 1m/2 5m" },
          {}, {},
          { "x-----x-x---x---", "x---x---......x-" },
          { "..x-x-x-..x-x-x-", "..x-x-..x-x-..x-", "....x-x-x-x-x-x-" },
          { "x---x-X-........", "x-x-X-----------" } },
        // Garage Stabs
        { { "2m/2 3m/2 4M/2 3m/2 2m/2 3m/2 4M/2 5d/2", "4M 4M 1M 1M/2 3m/2" },
          { "4m/2 5m/2 6M/2 1m/2", "1m 4m 6M 5m", "4m 1m 7p 6M", "6M 7p 1m 1m", "1m 1m 1m 6M/2 5m/2" },
          {}, {},
          { "x..x..x.........", "x-------x-x--x--", "x--x--------x-x-" },
          { "x-.x-.x-...xx-x-", ".x-x--x-x-x---x-", "....x-x-....x---", "x---x-x-----x---" },
          { "x..x....x..X....", "x-....x-..X-...." } },
        // Piano House
        { { "1M 1M 6m 3m", "1M 6m 1M 5s/2 2m/2", "1M 1M 2m 2m 1M 1M 2m 5s" },
          { "1m 4m 6M 5m", "6M 4m 1m 7p", "1m 5m 6M 6M/2 7p/2", "1m 1m 6M 4m" },
          {}, {},
          { "x--x--x--x--x--x", "x-x-x-x---x-----", "..x--x--x--x--x-" },
          { "...x--x-x--x--x-", "....x---x-x-x-x-", "x--.x--.x--.x--x", "..x-x---x---x-x-" },
          { "....x---X-------", "x--.x-..X-......" } },
        // Melodic Techno
        { { "4M 2m 3m 3m", "4M 1M 6m 6m" },
          { "1m 7p 6M 4m", "1m 4m 1m 6M", "1m/2 6M/2 4m/2 6M/2", "1m/2 4m/2 1m 1m/2 4m/2 1m/2 5m/2" },
          {}, {},
          { "x--x--x--x--x--x", "x-x-x---x---x---" },
          { "..x-x-x-..x-x-x-", "...x--x-x--x--x-", "......x-....x-x-", "x-x---x-x-x-x-x-" },
          { "x-x-X-----------", "x-..X-.........." } },
        // The house moods that came with library 2 have their progressions in their own lists; here
        // are the grooves a session from an earlier library doesn't draw.
        // Chicago Stabs
        { {}, {}, {}, {},
          { "x..x..x...x.x.x.", ".x.x..x..x.x..n.", "x..x...x..x..x.." },
          { "..x..x..x.x.....", "x..x....x..x..x.", "...x..x...x.x..." },
          { "x.x..x..X-------", "..x..x..X---...." } },
        // Soulful House
        { {}, {}, {}, {},
          { "x-----x--x-x--n-", "x---x--x-----xn-", "..x-----x--x--n-" },
          { "x-x---x---x-x-x-", "....x---x-x---x-", "..x-x-x-..x-x---" },
          { "x---x-x-X-------", "....x-x-X-------" } },
        // Disco House
        { {}, {}, {}, {},
          { "x.x.xx.x.x.xx.x.", "xx.x.xx.xx.x.xx.", "x..xx..xx..xx.x." },
          { "..x.x.x.x...x.x.", "x.x...x.x.x.x...", "....x.x.x.x.x.x." },
          { "x.x.x...X-------", "..x.x.x.X---...." } },
        // Organ House
        { {}, {}, {}, {},
          { "..x...x..x...x..", "..x.x...x.x...x.", ".x..x..x..x..x.." },
          { "x-..x-x-..x-....", "..x-x-..x-..x-x-", "x-x-x-..x-......" },
          { "x-x-..x-X-------", "..x-..x-X-------" } },
        // Afro House
        { {}, {}, {}, {},
          { "x--x--x--x--x-x-", "x--x-x--x--x-x--", "..x--x--x-x--xn-" },
          { "x--x--x-x-x-----", "...x--x--x--x---", "x-x--x--x--x--x-" },
          { "x--x-x--X-------", "...x--x-X-------" } },
        // Tech Stabs
        { {}, {}, {}, {},
          { "......x..x....x.", "x..x........x..x", "...x.....x..x..." },
          { "......x..x..x...", "x..x.......x....", ".x....x.....x..x" },
          { "x.....x.X---....", "......x.X---...." } },
        // Amapiano: a mood of this library, so its libraries 0 and 1 play the same chords
        { {}, {}, {}, {},
          { "x--x-----x--x-n-", "X--g--x-x--x--x-" },
          { "....x-x-x--x----" },
          { "..x-x-x-X-------" } },
        // Pop Ballad and Cinematic: moods of this library, so its libraries 0 and 1 play the same chords
        { {}, {}, {}, {},
          { "x------x--------", "x---x---x-----x-", "......x---------", "x---...x--------", "...x----x-------" },
          { "....x-x-x-x-x---" },
          { "..x-x-x-X-------" } },
        { {}, {}, {}, {},
          { "x-------x-------" },
          { "x.x.x.x.x.x.x--." },
          { ".xx---x---......" } },
        // Carousel Waltz, Ritournelle, Breton Coast, Toy Piano and Late Summer: moods of this library too
        { {}, {}, {}, {},
          { "....x-..x-x-x-.." },
          { "x-x-x---x-x-x---" },
          { "x-x-x-x-X-------" } },
        { {}, {}, {}, {},
          { "1-3-2-3-4-3-2-3-" },
          { "x---x-x-xxxxx---" },
          { "x---xxxxX-------" } },
        { {}, {}, {}, {},
          { "x-----------3---" },
          { "....x-x-x-------" },
          { "x---X-----------" } },
        { {}, {}, {}, {},
          { "x...x.x.x...x.x." },
          { "x.x...x.x.x.x..." },
          { "x.x.x...X......." } },
        { {}, {}, {}, {},
          { "1--2--3-4--3--2-" },
          { "x---x-x-x-------" },
          { "....x---X-------" } },
        // Rolling Tide, White Room, Open Window, Rising Light and Long Journey: moods of this library too
        { {}, {}, {}, {},
          { "1234543-1234543-" },
          { "x---x-------x---" },
          { "x---X-----------" } },
        { {}, {}, {}, {},
          { "1-3-2-3-1-3-2-3-" },
          { "x-x-x---x-x-x---" },
          { "x-----x-X-------" } },
        { {}, {}, {}, {},
          { "x-----------2-3-" },
          { "x---x-----x-x---" },
          { "....x---X-------" } },
        { {}, {}, {}, {},
          { "X-x-X-x-x-X-x-x-" },
          { "x-----x-x-----x-" },
          { "x-----X---------" } },
        { {}, {}, {}, {},
          { "1--2--3-1--2--3-" },
          { "....x---x---x---" },
          { "X---------------" } },
        // Gospel to Slow Air: moods of library 3, so the earlier ones play the same chords
        { {}, {}, {}, {},
          { "x---x-x---x-x-n-" },
          { "x-x-x-x---x-----" },
          { "x-x-X-----------" } },
        { {}, {}, {}, {},
          { "..x---x-x---x---" },
          { "x---x---..x-x---" },
          { "x-----x-X-------" } },
        { {}, {}, {}, {},
          { "x-------..x-----" },
          { "..x-x-x-----x---" },
          { "x-----x-X-------" } },
        { {}, {}, {}, {},
          { "1-----2-3-------" },
          { "x-x---x---------" },
          { "x-------X-------" } },
        { {}, {}, {}, {},
          { "x-..x-......x-.." },
          { "....x.x-....x-.." },
          { "..x.x...X---...." } },
        { {}, {}, {}, {},
          { "..1-2-3-..3-2-1-" },
          { "x---------x-x-x-" },
          { "x-----x-X-------" } },
        { {}, {}, {}, {},
          { "x--xx--x..x-x---" },
          { "x-xxx-x---------" },
          { "..xxx---X-------" } },
        { {}, {}, {}, {},
          { "..x...x...x..xx." },
          { "....x-x-x-------" },
          { "x---x---X-------" } },
        { {}, {}, {}, {},
          { "1---2---3-------" },
          { "....x-----------" },
          { "........X-------" } },
    };
    return library;
}

// More of library 2: progressions played on Rhodes and pianos, and in house chord loops. Dusty Jazz
// gets its iii-VI-ii-V and its backdoor moves here. The last of each list are ones many unrelated
// tracks agree on.
const std::vector<LibraryProgressions>& getLibrary2Loops()
{
    // The same order as getStyles().
    static const std::vector<LibraryProgressions> library {
        { { "1M 2m 6m 4M", "4M/2 3m/2 2m/2 3m/2", "1M 4M 2m 5p" }, { "1m 6M 7p 5m", "4m 5m 6M 5m 4m 5m 1m 7p", "6M 7p 4m 4m/2 5m/2", "1m 5m 6M 4m" } },              // Study Session
        { { "4M 2m 1M 1M", "4M 3d 1M 3m" }, { "1m 7p 4m 4m", "6M/2 5m/2 4m/2 3M/2", "1m 1m 4m 6M" } },                                                // Rainy Window
        { { "3m 6d 2m 2m/2 5s/2", "1M/2 3d/2 6m 1M/2 b7d/2 6m", "2m/2 5s/2 2m/2 b7M/2 1M 1M/2 b3M/2", "3m 2m 3m/2 1M/2 2m/2 5s/2" },
          { "7s 7p 1m 4m", "4m 6M 2m/2 1m 1m/2" } },                                                                                   // Dusty Jazz
        { { "6m 4M 2m 5p", "1M 6m 2m 5p", "4M 3m 4M 1M" }, { "1m/2 6M/2 7p/2 5m/2", "1m/2 4d/2 3M/2 6M/2", "1m 3M 2m 5s" } },                                        // Sunday Morning
        { { "4M 2m", "1M 2m" }, { "5m 4m", "1m 5m/2 7p/2" } },                                                                         // Late Night
        { { "1M/2 3m/2 5s/2 5d/2", "1M 1d 4M 5p" }, { "1m 5m/2 3M/2 4m 4m/2 3M/2", "6M/2 1m/2 5m/2 7p/2" } },                          // Tape Bounce
        { { "1M 1M 4M 5d 6m 6m 6m 6m", "4M 2m/2 5d/2 6m 5p" }, { "1m 4m 5m 5m", "1m 1m 4m 4m/2 2h/2" } },                              // Montmartre
        { { "6m/2 5p/2 1M/2 4M/2 6m/2 5p/2 1M/2 2m/2", "6m/2 3m/2 1M/2 2d/2 1M/2 3m/2 1M" },
          { "1m/2 7p/2 3M/2 4m/2 1m/2 7p/2 3M/2 6M/2", "6M 6M 1m 5m", "7p 3M 6M 1m" } },                                               // House Piano
        { { "b7M b7M 1M 1M 6m 6m 4M 1M", "1M 6m 4M 1M" }, { "1m 4m 2m 5m", "1m 3M 6M 5m", "4m 6M 5m 3M", "6M 1m 4m 1m", "b2M/2 4m/2 1m" } },            // Deep House
        { { "1M 2m 5p 4M" }, { "1m 1m 3M 3M 1m 1m 3M 6M", "1m 3M/2 5m/2", "7p 1m 3M 3M" } },                                           // Garage Stabs
        { { "4M 4M 1M 2m", "6m 5p 1M 4M", "4M 4M 6m 5p" }, { "1m 7p 6M 5m", "4m 6M 1m 7p", "1m 3M 6M 5m" } },                                                        // Piano House
        { { "1M 6m 4M 1M" }, { "1m 1m 7p 6M", "1m 2m 3M 7p", "6M 5m 4m 4m", "1m 5m 6M/2 4m 4m/2" } },                                                        // Melodic Techno
    };
    return library;
}

// More figures, by the character of each mood: steps for the quiet ones, leaps for jazz, turns for the
// dance floor. The same order as getStyles().
const std::vector<std::vector<const char*>>& getMoreContours()
{
    static const std::vector<std::vector<const char*>> contours {
        { "32101", "23210", "13210", "01210", "3101", "1013", "2310", "0234" },            // Study Session
        { "32101", "23210", "01210", "12101", "2120", "2310", "5210" },                    // Rainy Window
        { "0234", "0321", "1021", "3102", "4012", "4023", "0135", "0247", "2012", "3101" }, // Dusty Jazz
        { "3101", "54320", "32101", "1013", "5320", "0321", "2120", "12101" },             // Sunday Morning
        { "54320", "23210", "13210", "5210", "2001" },                                     // Late Night
        { "0234", "3101", "1013", "2310", "0320", "1021", "5320", "2120" },                // Tape Bounce
        { "32101", "23210", "0321", "5320", "2012", "3101", "1021" },                      // Montmartre
        { "223210", "11210", "23210", "01210", "1013", "5320", "2001", "13210" },          // House Piano
        { "23210", "11210", "1013", "11013", "2001", "0234", "5210" },                     // Deep House
        { "1013", "11013", "2001", "5320", "3010", "0320", "2012" },                       // Garage Stabs
        { "32101", "6420", "2024", "012101", "2120", "0213", "11013", "12101" },           // Piano House
        { "34302", "12012", "0213", "2310", "0234", "4012", "5210" },                      // Melodic Techno
        { "1013", "2001", "0320", "11210", "2012", "3010" },                               // Chicago Stabs
        { "32101", "23210", "12101", "0234", "5320", "11013" },                            // Soulful House
        { "2024", "0213", "6420", "1013", "2120", "012101" },                              // Disco House
        { "1013", "2001", "0320", "3010", "2012" },                                        // Organ House
        { "12012", "0213", "2310", "34302", "1021" },                                      // Afro House
        { "1013", "2001", "3010", "0320" },                                                // Tech Stabs
        { "2012", "1021", "3101", "0213" },                                                // Amapiano
    };
    return contours;
}

/*  Library 2's melodic figures: the shape of a motif, one digit per note, the note's height in scale
    steps above the figure's lowest note. "3210" walks down, "5420" falls in thirds, "0121" turns
    around a note. No rhythm and no key: the bar's rhythm cell says when the notes come, and a bar
    with more notes than its figure goes round it again. They are the common figures that many real
    melodies share, each mood with the ones the music it suits plays most.
*/
const std::vector<std::vector<const char*>>& getContours()
{
    // The same order as getStyles().
    static const std::vector<std::vector<const char*>> contours {
        { "3210", "5420", "43210", "0124", "3201", "5310", "0120", "0121", "2210", "0123", "4320", "2320" },                    // Study Session
        { "3210", "5420", "5310", "43210", "0124", "3201", "4320", "01230123", "0121", "2210" },                                // Rainy Window
        { "0123", "0121", "2101", "3210", "5420", "4310", "1012", "4320", "0345", "0124", "1210" },                             // Dusty Jazz
        { "3210", "5420", "0120", "1210", "0123", "5310", "4320", "2320", "0121", "1012", "3201" },                             // Sunday Morning
        { "3210", "5420", "4320", "5310", "0120", "01230123", "0123", "2320" },                                                 // Late Night
        { "3210", "5420", "0123", "0124", "0121", "3201", "43210", "2101", "1012", "2210", "5310", "4310", "4320", "0345" },    // Tape Bounce
        { "0421", "0121", "0432", "5420", "4301", "4310", "1210", "3210", "0123" },                                             // Montmartre
        { "3210", "5420", "0123", "0345", "1210", "1230123", "01230123", "43210", "1301", "2023", "2320", "4301", "4210", "2210" }, // House Piano
        { "3210", "0123", "1230123", "5420", "01230123", "0345", "1210", "4320", "1012", "43210", "1301", "2023", "2320", "4301" }, // Deep House
        { "0120", "0124", "4210", "4320", "0421", "3201", "2023", "0210", "0123", "3210" },                                     // Garage Stabs
        { "3210", "5420", "1012", "0210", "2210", "0432", "1301", "0124", "43210", "0123", "2101", "2023", "0120", "4210" },    // Piano House
        { "3210", "0120", "1012", "5430", "5310", "1230123", "1210", "0210", "0124", "2101", "2320", "4320", "01230123", "2210" }, // Melodic Techno
        { "3210", "0120", "0210", "1210", "2023", "0123", "4210", "1301", "2320" },                                             // Chicago Stabs
        { "3210", "5420", "0123", "1012", "43210", "0345", "1210", "4320", "2101", "0124" },                                    // Soulful House
        { "3210", "5420", "0124", "0432", "1301", "2023", "4210", "0123", "0210" },                                             // Disco House
        { "0120", "0210", "1210", "3210", "2023", "0123", "2210", "1012" },                                                     // Organ House
        { "0120", "1012", "0210", "3210", "2101", "0124", "2320", "5310", "1210" },                                             // Afro House
        { "0120", "0210", "1210", "2210", "0121", "2320", "1012" },                                                             // Tech Stabs
        { "0120", "1012", "3210", "0124", "2101", "4320", "1210", "0210" },                                                     // Amapiano
        { "3210", "5420", "0123", "0124", "1210", "2320", "0121", "4320" },                                                     // Pop Ballad
        { "0123", "3210", "1210", "2320", "02302", "24203" },                                                                   // Cinematic
        { "0421", "4301", "0123", "43210", "1210", "0432", "5420" },                                                             // Carousel Waltz
        { "0121", "01210", "0102", "3210", "0123", "21012", "4321012" },                                                         // Ritournelle
        { "0121", "3210", "1012", "0210", "4320" },                                                                             // Breton Coast
        { "0123", "3210", "0120", "0242", "2101", "1210" },                                                                     // Toy Piano
        { "3210", "43210", "0121", "2310", "5420", "0432" },                                                                    // Late Summer
        { "3210", "0121", "2101", "0123", "43210" },                                                                             // Rolling Tide
        { "2210", "1101", "22110", "33210", "0010", "2101" },                                                                 // White Room
        { "0123", "3210", "0242", "2101", "4210" },                                                                             // Open Window
        { "0121", "0012", "2310", "3210", "0123", "1101" },                                                                     // Rising Light
        { "3210", "0121", "43210", "2101", "0234" },                                                                            // Long Journey
        { "3210", "5420", "0123", "2320", "1012", "43210" },                                                                    // Gospel
        { "0121", "3210", "0120", "2101", "1210", "2320" },                                                                     // Bossa Nova
        { "0345", "5420", "0124", "4310", "3210", "1012" },                                                                     // Jazz Ballad
        { "0121", "1012", "2101", "0010", "3210" },                                                                             // Dark Keys
        { "0120", "3201", "2210", "1012", "0210", "3210" },                                                                     // Boom Bap
        { "0421", "4310", "0123", "5420", "3210", "43210" },                                                                    // Nocturne
        { "3210", "0120", "0210", "2320", "1012", "4320" },                                                                     // Soul Blues
        { "0120", "0210", "2210", "3210", "0121" },                                                                             // Dub Skank
        { "0123", "3210", "0210", "2101" },                                                                                     // Slow Air
    };
    return contours;
}
} // namespace

void addSketches (std::vector<Style>& styles)
{
    const auto& sketches = getSketches();
    for (size_t i = 0; i < styles.size() && i < sketches.size(); ++i)
    {
        auto& style = styles[i];
        const auto& sketch = sketches[i];
        style.majorProgressions.insert (style.majorProgressions.end(), sketch.majorProgressions.begin(), sketch.majorProgressions.end());
        style.minorProgressions.insert (style.minorProgressions.end(), sketch.minorProgressions.begin(), sketch.minorProgressions.end());
        style.melodyBars.insert (style.melodyBars.end(), sketch.melodyBars.begin(), sketch.melodyBars.end());
        style.answerBars.insert (style.answerBars.end(), sketch.answerBars.begin(), sketch.answerBars.end());
    }

    const auto retire = [] (std::vector<const char*>& list, const std::vector<const char*>& retired)
    {
        for (const auto* text : retired)
            list.erase (std::remove_if (list.begin(), list.end(), [text] (const char* entry) { return juce::String (entry) == text; }), list.end());
    };

    const auto& library = getLibrary1();
    for (size_t i = 0; i < styles.size(); ++i)
    {
        auto& style = styles[i];
        style.originalMajor = style.majorProgressions;
        style.originalMinor = style.minorProgressions;
        if (i < library.size())
        {
            retire (style.majorProgressions, library[i].retiredMajor);
            retire (style.minorProgressions, library[i].retiredMinor);
            style.majorProgressions.insert (style.majorProgressions.end(), library[i].major.begin(), library[i].major.end());
            style.minorProgressions.insert (style.minorProgressions.end(), library[i].minor.begin(), library[i].minor.end());
        }

        style.library1Major = style.majorProgressions;
        style.library1Minor = style.minorProgressions;
        style.earlierChordBars = style.chordBars;
        style.earlierMelodyBars = style.melodyBars;
        style.earlierAnswerBars = style.answerBars;

        if (i < getLibrary2().size())
        {
            const auto& added = getLibrary2()[i];
            style.majorProgressions.insert (style.majorProgressions.end(), added.major.begin(), added.major.end());
            style.minorProgressions.insert (style.minorProgressions.end(), added.minor.begin(), added.minor.end());
            style.chordBars.insert (style.chordBars.end(), added.chordBars.begin(), added.chordBars.end());
            style.melodyBars.insert (style.melodyBars.end(), added.melodyBars.begin(), added.melodyBars.end());
            style.answerBars.insert (style.answerBars.end(), added.answerBars.begin(), added.answerBars.end());
        }

        if (i < getLibrary2Loops().size())
        {
            const auto& loops = getLibrary2Loops()[i];
            style.majorProgressions.insert (style.majorProgressions.end(), loops.major.begin(), loops.major.end());
            style.minorProgressions.insert (style.minorProgressions.end(), loops.minor.begin(), loops.minor.end());
        }

        if (i < getContours().size())
            style.contours = getContours()[i];
        if (i < getMoreContours().size())
            style.contours.insert (style.contours.end(), getMoreContours()[i].begin(), getMoreContours()[i].end());
    }
}

void addSketches (std::vector<WaltzCells>& waltzes)
{
    const auto& sketches = getSketches();
    for (size_t i = 0; i < waltzes.size() && i < sketches.size(); ++i)
    {
        auto& cells = waltzes[i];
        const auto& sketch = sketches[i];
        cells.melodyBars.insert (cells.melodyBars.end(), sketch.waltzMelodyBars.begin(), sketch.waltzMelodyBars.end());
        cells.answerBars.insert (cells.answerBars.end(), sketch.waltzAnswerBars.begin(), sketch.waltzAnswerBars.end());
    }
}
}
