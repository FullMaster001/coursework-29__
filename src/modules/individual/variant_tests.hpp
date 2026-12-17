#pragma once
#include "variant_mine.hpp"
#include <utility>
#include <vector>

namespace TaskVariant {
inline std::vector<std::pair<std::string, bool>> run_tests() {
    using namespace std;
    auto valid = [](const string& body) { return validate(parse(body)).empty(); };
    auto result = [](long long n, long long k) {
        return calculate(Input{n, k, ""});
    };
    auto a = result(12345, 10);
    auto b = result(1221, 10);
    auto c = result(0, 1);
    auto d = result(1000000000, 1);
    auto e = result(56, 1);
    auto f = result(89, 1000);
    auto g = result(196, 1000);
    return {
        {"29: control 12345", a.reversed == 54321 && a.difference == -41976 && !a.palindrome && a.found && a.last == "66666" && a.steps.size() == 1},
        {"29: control 1221", b.reversed == 1221 && b.difference == 0 && b.palindrome && b.found && b.steps.empty()},
        {"29: lower number bound", c.reversed == 0 && c.palindrome && c.last == "0"},
        {"29: upper number bound", d.reversed == 1 && d.difference == 999999999 && d.last == "1000000001"},
        {"29: trailing zeros", reverse_number("1200") == "21"},
        {"29: one iteration", e.steps.size() == 1 && e.last == "121" && e.found},
        {"29: 24 iterations", f.steps.size() == 24 && f.last == "8813200023188" && f.found},
        {"29: limit 1000, no overflow", g.steps.size() == 1000 && !g.found && g.last.size() > 19},
        {"29: addition carry", add_numbers("99999999999999999999", "1") == "100000000000000000000"},
        {"29: integer fields, reverse order", valid(R"({ "iterations":1000, "number":0 })")},
        {"29: negative number", !valid(R"({"number":-1,"iterations":10})")},
        {"29: number above bound", !valid(R"({"number":1000000001,"iterations":1})")},
        {"29: zero iterations", !valid(R"({"number":10,"iterations":0})")},
        {"29: iterations above bound", !valid(R"({"number":10,"iterations":1001})")},
        {"29: missing number", !valid(R"({"iterations":1})")},
        {"29: missing iterations", !valid(R"({"number":0})")},
        {"29: string instead of number", !valid(R"({"number":"56","iterations":1})")},
        {"29: fractional iterations", !valid(R"({"number":10,"iterations":1.5})")},
        {"29: malformed JSON", !valid(R"({"number":1,"iterations":2} extra)")},
        {"29: duplicate field", !valid(R"({"number":1,"number":2})")}
    };
}
} // namespace TaskVariant
