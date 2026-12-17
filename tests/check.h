#pragma once

// Minimal test framework: TEST(name) { CHECK(...); }

#include <cstdio>
#include <vector>

namespace bf_test {

struct TestCase {
    const char *name;
    void (*fn)();
};

inline std::vector<TestCase> &registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int &failures() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(const char *name, void (*fn)()) { registry().push_back({name, fn}); }
};

} // namespace bf_test

#define TEST(name)                                                        \
    static void test_##name();                                            \
    static bf_test::Registrar registrar_##name(#name, &test_##name);    \
    static void test_##name()

#define CHECK(expr)                                                         \
    do {                                                                    \
        if (!(expr)) {                                                      \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr);     \
            ++bf_test::failures();                                         \
        }                                                                   \
    } while (0)

#define CHECK_EQ(a, b)                                                                  \
    do {                                                                                \
        const auto va_ = (a);                                                           \
        const auto vb_ = (b);                                                           \
        if (!(va_ == vb_)) {                                                            \
            std::printf("FAIL %s:%d  %s == %s  (%lld vs %lld)\n", __FILE__, __LINE__,   \
                    #a, #b, static_cast<long long>(va_), static_cast<long long>(vb_));  \
            ++bf_test::failures();                                                     \
        }                                                                               \
    } while (0)
