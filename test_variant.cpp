#include "src/modules/individual/variant_tests.hpp"
#include <iostream>

int main() {
    auto tests = TaskVariant::run_tests();
    size_t passed = 0;
    for (const auto& test : tests) {
        std::cout << (test.second ? "PASS " : "FAIL ") << test.first << '\n';
        if (test.second) ++passed;
    }
    std::cout << passed << "/" << tests.size() << " passed\n";
    return passed != tests.size();
}
