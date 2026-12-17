#include <cstring>

#include "check.h"

// Usage: core_tests [name-filter]
int main(int argc, char **argv) {
    const char *filter = argc > 1 ? argv[1] : nullptr;
    int run = 0;
    for (const auto &test : bf_test::registry()) {
        if (filter && !std::strstr(test.name, filter)) {
            continue;
        }
        const int before = bf_test::failures();
        test.fn();
        ++run;
        if (bf_test::failures() != before) {
            std::printf("  in test %s\n", test.name);
        }
    }
    const int failed = bf_test::failures();
    if (failed) {
        std::printf("%d check(s) failed in %d test(s)\n", failed, run);
    } else {
        std::printf("all %d tests passed\n", run);
    }
    return failed ? 1 : 0;
}
