#include "theory.h"

namespace lk
{
int mod12 (int value) noexcept
{
    return (value % 12 + 12) % 12;
}

// --- Scales -----------------------------------------------------------------------

const std::vector<Scale>& getScales()
{
    // Colours: "from>to" token pairs, in the harmony scale's degrees. A progression chord that
    // is `from` plays as `to`: the chord that makes the mode sound like itself. Everything else
    // stays major or minor, so no mode turns a progression into diminished or augmented chords.
    constexpr int all = 0x7f;
    static const std::vector<Scale> scales {
        { "Major",            { 0, 2, 4, 5, 7, 9, 11 }, all,  0,  "" },
        { "Minor",            { 0, 2, 3, 5, 7, 8, 10 }, all,  3,  "" },
        { "Dorian",           { 0, 2, 3, 5, 7, 9, 10 }, all,  10, "4m>4d 2h>2m" },       // IV7, ii7
        { "Mixolydian",       { 0, 2, 4, 5, 7, 9, 10 }, all,  5,  "1M>1d 5d>5m" },       // I7, v7
        { "Lydian",           { 0, 2, 4, 6, 7, 9, 11 }, all,  7,  "2m>2d" },             // II7
        { "Phrygian",         { 0, 1, 3, 5, 7, 8, 10 }, all,  8,  "2h>b2M 5d>5m" },      // bIImaj7, v7
        { "Harmonic Minor",   { 0, 2, 3, 5, 7, 8, 11 }, all,  3,  "5m>5d" },             // V7
        { "Melodic Minor",    { 0, 2, 3, 5, 7, 9, 11 }, all,  3,  "4m>4d 2h>2m 5m>5d" }, // IV7, ii7, V7
        { "Major Pentatonic", { 0, 2, 4, 5, 7, 9, 11 }, 0x37, 0,  "" },                  // 1 2 3 5 6
        { "Minor Pentatonic", { 0, 2, 3, 5, 7, 8, 10 }, 0x5d, 3,  "" },                  // 1 b3 4 5 b7
    };
    return scales;
}

juce::StringArray getScaleNames()
{
    juce::StringArray names;
    for (const auto& s : getScales())
        names.add (s.name);
    return names;
}

const Scale& getScale (int index)
{
    const auto& scales = getScales();
    return scales[(size_t) juce::jlimit (0, (int) scales.size() - 1, index)];
}

bool hasMinorTonic (const Scale& scale) noexcept
{
    return scale.steps[2] == 3;
}

const Scale& harmonyScale (const Scale& scale) noexcept
{
    return getScales()[hasMinorTonic (scale) ? 1 : 0];
}

bool usesFlats (const Scale& scale, int key) noexcept
{
    // The major keys with flats in their signature: F, Bb, Eb, Ab, Db, Gb.
    const auto parent = mod12 (key + scale.parentMajor);
    return parent == 5 || parent == 10 || parent == 3 || parent == 8 || parent == 1 || parent == 6;
}

juce::String getPitchName (int pitchClass, bool flats)
{
    static const char* sharpNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flatNames[]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    return (flats ? flatNames : sharpNames)[mod12 (pitchClass)];
}

// --- Chords -----------------------------------------------------------------------

namespace
{
// Leaves out the tensions that rub against the chord: a 9th that is not a whole tone above
// the root, a natural 11 over a major third, a b13.
void removeAvoidNotes (ChordShape& c)
{
    auto& t = c.tones;
    if (t[ninth] >= 0 && mod12 (t[ninth]) != 2)
        t[ninth] = -1;

    if (t[eleventh] >= 0)
    {
        const auto eleven = mod12 (t[eleventh]);
        const auto fits = (t[third] == 3 && eleven == 5) || (t[third] == 4 && eleven == 6);
        if (! fits)
            t[eleventh] = -1;
    }

    if (t[thirteenth] >= 0 && (mod12 (t[thirteenth]) != 9 || t[fifth] != 7 || t[seventh] == 9))
        t[thirteenth] = -1;
}

bool inScale (int pitchClass, const Scale& scale)
{
    return std::find (scale.steps.begin(), scale.steps.end(), mod12 (pitchClass)) != scale.steps.end();
}

// The tensions a player takes from the scale over this chord. Natural ones where the scale has
// them; a dominant may take the scale's b9, #9 or b13 instead (the V7 in minor is a V7b9b13,
// not a V9 with notes from major), a major 7 the #11 of Lydian. Others are left out.
void fitTensions (ChordShape& c, const Scale& scale)
{
    auto& t = c.tones;
    const auto dominant = t[third] >= 4 && t[seventh] == 10;
    const auto majorSeventh = t[third] == 4 && t[seventh] == 11;
    const auto fits = [&] (int interval) { return inScale (c.root + interval, scale); };

    auto pick = [&] (std::initializer_list<int> choices)
    {
        for (const auto interval : choices)
            if (fits (interval))
                return interval;
        return -1;
    };

    if (t[fifth] == 6 && t[seventh] == 9)
    {
        t[ninth] = t[eleventh] = t[thirteenth] = -1; // a diminished 7 has no room
        return;
    }

    t[ninth] = dominant ? pick ({ 14, 13, 15 }) : pick ({ 14 });

    if (t[third] == 3 || t[third] == 5)
        t[eleventh] = t[third] == 3 ? pick ({ 17 }) : -1;
    else
        t[eleventh] = (dominant || majorSeventh) ? pick ({ 18 }) : -1;

    if (t[fifth] != 7)
        t[thirteenth] = -1; // a #5 or b5 takes the 13th's place
    else if (dominant)
        t[thirteenth] = pick ({ 21, 20 });
    else
        t[thirteenth] = t[seventh] == 9 ? -1 : pick ({ 21 });
}

bool outsideScale (const ChordShape& c, const Scale& scale)
{
    for (const auto tone : { rootTone, third, fifth, seventh })
    {
        if (c.tones[(size_t) tone] < 0)
            continue;

        const auto pc = mod12 (c.root + c.tones[(size_t) tone]);
        if (std::find (scale.steps.begin(), scale.steps.end(), pc) == scale.steps.end())
            return true;
    }
    return false;
}
} // namespace

ChordShape diatonicChord (const Scale& scale, int degree)
{
    degree = ((degree % numDegrees) + numDegrees) % numDegrees;

    ChordShape c;
    c.degree = degree;
    c.root = scale.steps[(size_t) degree];

    // Every second scale note above the root, octaves counted: 1 3 5 7 9 11 13.
    for (int k = 0; k < numTones; ++k)
    {
        const auto index = degree + 2 * k;
        c.tones[(size_t) k] = scale.steps[(size_t) (index % numDegrees)] + 12 * (index / numDegrees) - c.root;
    }

    removeAvoidNotes (c);
    return c;
}

bool parseChordToken (const juce::String& token, const Scale& scale, ChordShape& result)
{
    auto text = token.trim();
    auto accidental = 0;

    for (const auto& pair : juce::StringArray::fromTokens (scale.colours, " ", ""))
        if (pair.upToFirstOccurrenceOf (">", false, false) == text)
            text = pair.fromFirstOccurrenceOf (">", false, false);

    const auto& harmony = harmonyScale (scale);

    if (text.startsWithChar ('b'))      { accidental = -1; text = text.substring (1); }
    else if (text.startsWithChar ('#')) { accidental = 1;  text = text.substring (1); }

    if (text.isEmpty() || text[0] < '1' || text[0] > '7')
        return false;

    const auto degree = text[0] - '1';
    const auto quality = text.substring (1);

    auto c = diatonicChord (harmony, degree);
    c.accidental = accidental;
    c.root = mod12 (c.root + accidental);

    if (quality.isNotEmpty())
    {
        // 1 3 5 7 9 11 13 above the root, -1 = left out.
        static constexpr std::array<int, numTones> major    { 0, 4, 7, 11, 14, -1, 21 };
        static constexpr std::array<int, numTones> minor    { 0, 3, 7, 10, 14, 17, -1 };
        static constexpr std::array<int, numTones> dominant { 0, 4, 7, 10, 14, -1, 21 };
        static constexpr std::array<int, numTones> triad    { 0, 4, 7, -1, 14, -1, -1 };
        static constexpr std::array<int, numTones> sus      { 0, 5, 7, 10, 14, -1, 21 };
        static constexpr std::array<int, numTones> sharp5   { 0, 4, 8, 10, 14, -1, -1 };
        static constexpr std::array<int, numTones> halfDim  { 0, 3, 6, 10, -1, 17, -1 };
        static constexpr std::array<int, numTones> dim      { 0, 3, 6, 9, -1, -1, -1 };

        if (quality == "M")      c.tones = major;
        else if (quality == "m") c.tones = minor;
        else if (quality == "d") c.tones = dominant;
        else if (quality == "p") c.tones = triad;
        else if (quality == "s") c.tones = sus;
        else if (quality == "a") c.tones = sharp5;
        else if (quality == "h") c.tones = halfDim;
        else if (quality == "o") c.tones = dim;
        else return false;
    }
    else if (accidental != 0)
    {
        // A moved root without a quality keeps the shape of the scale's chord on that degree.
        c.tones = diatonicChord (harmony, degree).tones;
    }

    fitTensions (c, scale);
    c.borrowed = outsideScale (c, scale);
    result = c;
    return true;
}

ChordShape chordForTriad (int rootAboveKey, bool minor, const Scale& scale)
{
    const auto& harmony = harmonyScale (scale);
    const auto root = mod12 (rootAboveKey);

    // Its degree: the one on its root, or the one a semitone above it, flattened (bVI), or below, sharpened.
    auto degree = 0, accidental = 0;
    for (const auto a : { 0, -1, 1 })
    {
        const auto it = std::find (harmony.steps.begin(), harmony.steps.end(), mod12 (root - a));
        if (it != harmony.steps.end())
        {
            degree = (int) std::distance (harmony.steps.begin(), it);
            accidental = a;
            break;
        }
    }

    auto c = diatonicChord (harmony, degree);
    const auto fits = accidental == 0 && c.tones[third] == (minor ? 3 : 4) && c.tones[fifth] == 7;

    if (! fits || (hasMinorTonic (harmony) && degree == 6 && ! minor))
    {
        static constexpr std::array<int, numTones> major    { 0, 4, 7, 11, 14, -1, 21 };
        static constexpr std::array<int, numTones> minorSeventh { 0, 3, 7, 10, 14, 17, -1 };
        static constexpr std::array<int, numTones> dominant { 0, 4, 7, 10, 14, -1, 21 };
        static constexpr std::array<int, numTones> triad    { 0, 4, 7, -1, 14, -1, -1 };

        if (minor)
            c.tones = minorSeventh;
        else if (hasMinorTonic (harmony) && degree == 6 && accidental == 0)
            c.tones = triad;
        else
            c.tones = degree == 4 && accidental == 0 ? dominant : major;
    }

    c.degree = degree;
    c.accidental = accidental;
    c.root = root;
    fitTensions (c, scale);
    c.borrowed = outsideScale (c, scale);
    return c;
}

ChordShape chordForShape (int rootAboveKey, int shape, const Scale& scale)
{
    auto has = [shape] (int semitones) { return (shape & (1 << semitones)) != 0; };
    const auto minor = has (3) && ! has (4);
    auto c = chordForTriad (rootAboveKey, minor, scale);

    // A plain triad (or nothing heard) keeps the chord the triad always made.
    const auto plainTriad = (1 << 0) | (1 << (minor ? 3 : 4)) | (1 << 7);
    if (shape == 0 || shape == plainTriad)
        return c;

    auto& t = c.tones;
    t[third] = has (4) ? 4 : has (3) ? 3 : has (5) ? 5 : has (2) ? 2 : t[third];
    t[fifth] = ! has (7) && has (6) ? 6 : 7;

    // The seventh as heard; else a diminished triad takes the scale's (half or fully diminished),
    // and a suspended one the dominant's.
    if (has (10))
        t[seventh] = 10;
    else if (has (11))
        t[seventh] = 11;
    else if (t[fifth] == 6)
        t[seventh] = inScale (c.root + 10, scale) ? 10 : 9;
    else if (t[third] == 5 || t[third] == 2)
        t[seventh] = 10;

    fitTensions (c, scale);
    if (t[third] == 2)
        t[ninth] = -1; // a sus2 already has its 9th as the third
    c.borrowed = outsideScale (c, scale);
    return c;
}

juce::String getChordName (int rootPitchClass, const ChordShape& c, int toneMask, bool flats)
{
    auto has = [&] (Tone t) { return ((toneMask >> (int) t) & 1) != 0 && c.tones[(size_t) t] >= 0; };

    const auto minor = c.tones[third] == 3;
    const auto fifthInterval = c.tones[fifth];
    const auto seventhInterval = has (seventh) ? mod12 (c.tones[seventh]) : -1;

    juce::String quality;
    if (c.tones[third] == 5 || c.tones[third] == 2)
        quality = (seventhInterval == 10 ? "7" : (seventhInterval == 11 ? "maj7" : "")) + juce::String (c.tones[third] == 5 ? "sus4" : "sus2");
    else if (minor && fifthInterval == 6)
        quality = seventhInterval == 10 ? "m7b5" : (seventhInterval == 9 ? "dim7" : "dim");
    else if (! minor && fifthInterval == 8)
        quality = seventhInterval == 11 ? "maj7#5" : (seventhInterval == 10 ? "7#5" : "+");
    else if (minor)
        quality = seventhInterval == 10 ? "m7" : (seventhInterval == 11 ? "m(maj7)" : "m");
    else
        quality = seventhInterval == 11 ? "maj7" : (seventhInterval == 10 ? "7" : "");

    // Natural tensions stack up the name (m9, 13); altered ones are added on (7b9b13).
    const auto nine = has (ninth) && mod12 (c.tones[ninth]) == 2;
    const auto eleven = has (eleventh);
    const auto sharpEleven = eleven && mod12 (c.tones[eleventh]) == 6;
    const auto thirteen = has (thirteenth) && mod12 (c.tones[thirteenth]) == 9;

    juce::String altered;
    if (has (ninth) && ! nine)
        altered << (mod12 (c.tones[ninth]) == 1 ? "b9" : "#9");
    if (has (thirteenth) && ! thirteen)
        altered << "b13";

    if (seventhInterval >= 0 && seventhInterval != 9)
    {
        // The highest stacked tone names the chord: m7 + 9 + 11 is an m11. A tension without
        // the ones below it is added on.
        if (thirteen && nine)
            quality = quality.replaceFirstOccurrenceOf ("7", "13");
        else if (eleven && ! sharpEleven && nine)
            quality = quality.replaceFirstOccurrenceOf ("7", "11");
        else if (nine)
            quality = quality.replaceFirstOccurrenceOf ("7", "9");
        else if (thirteen)
            quality << "(13)";

        if (sharpEleven)
            quality << "#11";
        else if (eleven && ! nine)
            quality << "(11)";

        quality << altered;
    }
    else if (seventhInterval < 0)
    {
        if (thirteen)
            quality << (nine ? "6/9" : "6");
        else if (nine)
            quality << "add9";
    }

    return getPitchName (rootPitchClass, flats) + quality;
}

juce::String getDegreeName (const ChordShape& c)
{
    static const char* numerals[] = { "I", "II", "III", "IV", "V", "VI", "VII" };

    juce::String name (c.accidental < 0 ? "b" : (c.accidental > 0 ? "#" : ""));
    juce::String numeral (numerals[(size_t) juce::jlimit (0, 6, c.degree)]);
    const auto minor = c.tones[third] == 3;
    name << (minor ? numeral.toLowerCase() : numeral);

    const auto sev = c.tones[seventh] >= 0 ? mod12 (c.tones[seventh]) : -1;
    if (minor && c.tones[fifth] == 6)
        name << juce::String (juce::CharPointer_UTF8 (sev == 10 ? "\xc3\xb8" : "\xc2\xb0")); // ø or °
    else if (! minor && c.tones[fifth] == 8)
        name << "+";
    else if (! minor && sev == 10)
        name << "7";
    return name;
}

void setName (ShortName& name, const juce::String& text)
{
    name.fill (0);
    text.copyToUTF8 (name.data(), name.size());
}

juce::String toString (const ShortName& name)
{
    return juce::String::fromUTF8 (name.data(), (int) strnlen (name.data(), name.size()));
}
}
