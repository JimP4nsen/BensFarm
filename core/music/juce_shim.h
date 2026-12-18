#pragma once

// The few pieces of JUCE the music generator copied from DustyKeys uses, so its code can stay as
// it is there. Same behaviour where it matters: Random is JUCE's generator bit for bit, so the
// same seed makes the same loop as in the plugin, and fromTokens splits the way JUCE does.
// Strings are ASCII here (chord tokens, cells, names).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

#define jassert(expression) ((void) sizeof (expression))

namespace juce
{
using int64 = std::int64_t;
using uint64 = std::uint64_t;
using uint32 = std::uint32_t;
using juce_wchar = int;

template <typename Type>
constexpr Type jmin (Type a, Type b) { return b < a ? b : a; }

template <typename Type>
constexpr Type jmax (Type a, Type b) { return a < b ? b : a; }

template <typename Type>
constexpr Type jlimit (Type lowest, Type highest, Type value) { return value < lowest ? lowest : (highest < value ? highest : value); }

inline int roundToInt (double value) noexcept { return (int) std::lrint (value); }

template <typename Type>
struct MathConstants
{
    static constexpr Type pi = static_cast<Type> (3.141592653589793238L);
};

// JUCE's Random: a 48-bit linear congruential generator.
class Random
{
public:
    explicit Random (int64 seedValue) noexcept : seed (seedValue) {}

    void setSeed (int64 newSeed) noexcept { seed = newSeed; }
    int64 getSeed() const noexcept { return seed; }

    int nextInt() noexcept
    {
        seed = (int64) ((((uint64) seed) * 0x5deece66dULL + 11) & 0xffffffffffffULL);
        return (int) (seed >> 16);
    }

    float nextFloat() noexcept
    {
        const auto result = static_cast<float> (static_cast<uint32> (nextInt()))
                            / (static_cast<float> (std::numeric_limits<uint32>::max()) + 1.0f);
        return jmin (result, 1.0f - std::numeric_limits<float>::epsilon());
    }

private:
    int64 seed;
};

struct CharPointer_UTF8
{
    explicit CharPointer_UTF8 (const char* t) noexcept : text (t) {}
    const char* text;
};

class String
{
public:
    String() = default;
    String (const char* t) : s (t != nullptr ? t : "") {}
    String (std::string t) : s (std::move (t)) {}
    String (CharPointer_UTF8 t) : s (t.text) {}
    explicit String (int number) : s (std::to_string (number)) {}

    static String charToString (juce_wchar c) { return String (std::string (1, (char) c)); }
    static String fromUTF8 (const char* t, int bytes) { return String (std::string (t, (size_t) bytes)); }

    bool isEmpty() const noexcept { return s.empty(); }
    bool isNotEmpty() const noexcept { return ! s.empty(); }
    int length() const noexcept { return (int) s.size(); }
    juce_wchar operator[] (int index) const noexcept { return index >= 0 && index < length() ? (unsigned char) s[(size_t) index] : 0; }

    bool startsWithChar (juce_wchar c) const noexcept { return ! s.empty() && (unsigned char) s.front() == c; }
    bool endsWith (const String& end) const noexcept
    {
        return end.s.size() <= s.size() && s.compare (s.size() - end.s.size(), end.s.size(), end.s) == 0;
    }

    String substring (int start) const { return substring (start, length()); }
    String substring (int start, int end) const
    {
        start = jlimit (0, length(), start);
        end = jlimit (start, length(), end);
        return s.substr ((size_t) start, (size_t) (end - start));
    }

    String trim() const
    {
        const auto first = s.find_first_not_of (" \t\r\n");
        if (first == std::string::npos)
            return {};
        return s.substr (first, s.find_last_not_of (" \t\r\n") - first + 1);
    }

    String upToFirstOccurrenceOf (const String& sub, bool includeSub, bool /*ignoreCase*/) const
    {
        const auto at = s.find (sub.s);
        if (at == std::string::npos)
            return *this;
        return s.substr (0, at + (includeSub ? sub.s.size() : 0));
    }

    String fromFirstOccurrenceOf (const String& sub, bool includeSub, bool /*ignoreCase*/) const
    {
        const auto at = s.find (sub.s);
        if (at == std::string::npos)
            return {};
        return s.substr (at + (includeSub ? 0 : sub.s.size()));
    }

    String replaceFirstOccurrenceOf (const String& what, const String& with) const
    {
        auto result = s;
        if (const auto at = result.find (what.s); at != std::string::npos)
            result.replace (at, what.s.size(), with.s);
        return result;
    }

    String toLowerCase() const
    {
        auto result = s;
        for (auto& c : result)
            c = (char) std::tolower ((unsigned char) c);
        return result;
    }

    int getIntValue() const { return std::atoi (s.c_str()); }

    void copyToUTF8 (char* destination, size_t maxBytes) const
    {
        if (maxBytes == 0)
            return;
        const auto n = jmin (s.size(), maxBytes - 1);
        std::memcpy (destination, s.data(), n);
        destination[n] = 0;
    }

    const std::string& toStdString() const noexcept { return s; }

    String& operator<< (const String& other) { s += other.s; return *this; }
    String& operator<< (const char* other) { s += other; return *this; }
    String& operator<< (int number) { s += std::to_string (number); return *this; }
    String& operator<< (float number) { s += std::to_string (number); return *this; }

    friend bool operator== (const String& a, const String& b) noexcept { return a.s == b.s; }
    friend bool operator== (const String& a, const char* b) noexcept { return a.s == b; }
    friend bool operator!= (const String& a, const String& b) noexcept { return a.s != b.s; }
    friend bool operator!= (const String& a, const char* b) noexcept { return a.s != b; }
    friend String operator+ (const String& a, const String& b) { return a.s + b.s; }
    friend String operator+ (const char* a, const String& b) { return a + b.s; }
    friend String operator+ (const String& a, const char* b) { return a.s + b; }

private:
    std::string s;
};

class StringArray
{
public:
    StringArray() = default;
    StringArray (std::initializer_list<const char*> items)
    {
        for (const auto* item : items)
            strings.emplace_back (item);
    }

    // As JUCE: every break character ends a token, so two in a row make an empty one; no quotes here.
    static StringArray fromTokens (const String& text, const String& breakCharacters, const String& /*quoteCharacters*/)
    {
        StringArray result;
        result.addTokens (text, breakCharacters, "");
        return result;
    }

    int addTokens (const String& text, const String& breakCharacters, const String& /*quoteCharacters*/)
    {
        const auto& t = text.toStdString();
        const auto& breaks = breakCharacters.toStdString();
        if (t.empty())
            return 0;

        auto count = 0;
        size_t start = 0;
        for (;;)
        {
            const auto end = t.find_first_of (breaks, start);
            strings.emplace_back (t.substr (start, end == std::string::npos ? std::string::npos : end - start));
            ++count;
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
        return count;
    }

    int size() const noexcept { return (int) strings.size(); }
    String operator[] (int index) const { return index >= 0 && index < size() ? strings[(size_t) index] : String(); }
    void add (const String& s) { strings.push_back (s); }
    void set (int index, const String& s)
    {
        if (index >= 0 && index < size())
            strings[(size_t) index] = s;
    }
    bool contains (const String& s) const { return std::find (strings.begin(), strings.end(), s) != strings.end(); }
    bool addIfNotAlreadyThere (const String& s)
    {
        if (contains (s))
            return false;
        add (s);
        return true;
    }

    String joinIntoString (const String& separator) const
    {
        String result;
        for (size_t i = 0; i < strings.size(); ++i)
        {
            if (i > 0)
                result << separator;
            result << strings[i];
        }
        return result;
    }

    auto begin() const noexcept { return strings.begin(); }
    auto end() const noexcept { return strings.end(); }

private:
    std::vector<String> strings;
};
} // namespace juce
