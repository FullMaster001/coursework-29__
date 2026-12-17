#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <cstddef>
#include "../../json.hpp"

namespace TaskVariant {

// Вход: два целых числа, переданные в JSON.
struct Input {
    long long number = -1;
    long long iterations = -1;
    std::string error;
};

struct Step {
    std::string number, reversed, sum;
    bool palindrome;
};

struct Output {
    long long reversed = 0, difference = 0;
    bool palindrome = false, found = false;
    std::string last;
    std::vector<Step> steps;
};

// Разбор плоского JSON с двумя обязательными целочисленными полями.
// Принимаем поля в любом порядке; дроби, строки, дубликаты запрещаем.
inline Input parse(const std::string& body) {
    Input in;
    size_t i = 0;
    auto space = [&]() {
        while (i < body.size() && (body[i] == ' ' || body[i] == '\t' ||
               body[i] == '\r' || body[i] == '\n')) ++i;
    };
    auto take = [&](char ch) {
        space();
        if (i == body.size() || body[i] != ch) return false;
        ++i;
        return true;
    };
    auto fail = [&](const std::string& msg) {
        in.error = msg;
        return in;
    };
    auto digit = [](char c) { return c >= '0' && c <= '9'; };

    if (!take('{')) return fail("Expected JSON object");
    bool has_number = false, has_iterations = false;
    for (int field = 0; field < 2; ++field) {
        if (field && !take(',')) return fail("Expected two fields");
        if (!take('"')) return fail("Expected field name");
        size_t end = body.find('"', i);
        if (end == std::string::npos) return fail("Invalid field name");
        std::string key = body.substr(i, end - i);
        i = end + 1;
        if (!take(':')) return fail("Expected colon");
        space();

        bool negative = i < body.size() && body[i] == '-';
        if (negative) ++i;
        size_t start = i;
        if (i == body.size() || !digit(body[i])) return fail("Expected integer");
        long long value = 0;
        while (i < body.size() && digit(body[i])) {
            // Отсекаем слишком длинное число до переполнения.
            if (value > 1000000000LL) return fail("Integer out of range");
            value = value * 10 + (body[i++] - '0');
        }
        if (i - start > 1 && body[start] == '0') return fail("Invalid integer");
        if (negative) value = -value;
        if (key == "number" && !has_number) {
            in.number = value;
            has_number = true;
        } else if (key == "iterations" && !has_iterations) {
            in.iterations = value;
            has_iterations = true;
        } else return fail("Unknown or duplicate field");
    }
    if (!take('}')) return fail("Expected end of object");
    space();
    if (i != body.size()) return fail("Unexpected extra data");
    if (!has_number || !has_iterations) return fail("Missing field");
    return in;
}

inline std::string validate(const Input& in) {
    if (!in.error.empty()) return in.error;
    if (in.number < 0 || in.number > 1000000000LL)
        return "number must be in [0, 1000000000]";
    if (in.iterations < 1 || in.iterations > 1000)
        return "iterations must be in [1, 1000]";
    return "";
}

// Обращение десятичного представления; ведущие нули удаляем.
inline std::string reverse_number(std::string text) {
    std::reverse(text.begin(), text.end());
    size_t first = text.find_first_not_of('0');
    return first == std::string::npos ? "0" : text.substr(first);
}

// Сложение по разрядам. Строки позволяют складывать числа любой
// длины, возникающие в ходе максимум 1000 итераций.
inline std::string add_numbers(const std::string& a, const std::string& b) {
    int i = static_cast<int>(a.size()) - 1;
    int j = static_cast<int>(b.size()) - 1;
    int carry = 0;
    std::string result;
    while (i >= 0 || j >= 0 || carry != 0) {
        int sum = carry;
        if (i >= 0) sum += a[i--] - '0';
        if (j >= 0) sum += b[j--] - '0';
        result += char('0' + sum % 10);
        carry = sum / 10;
    }
    std::reverse(result.begin(), result.end());
    return result;
}

inline Output calculate(const Input& in) {
    Output out;
    std::string current = std::to_string(in.number);
    std::string reversed = reverse_number(current);
    out.reversed = std::stoll(reversed); // исходное число <= 10^9
    out.difference = in.number - out.reversed;
    out.palindrome = current == reversed;
    out.found = out.palindrome;

    for (int i = 0; i < in.iterations && !out.found; ++i) {
        reversed = reverse_number(current);
        std::string next = add_numbers(current, reversed);
        bool match = next == reverse_number(next);
        out.steps.push_back({current, reversed, next, match});
        current = next;
        out.found = match;
    }
    out.last = current;
    return out;
}

inline std::string to_json(const Output& out) {
    JObj o;
    o.str("reverse_number", "Обратное число: " + std::to_string(out.reversed));
    o.str("palindrome", std::string("Палиндром: ") + (out.palindrome ? "true" : "false"));
    o.str("difference", "Разность: " + std::to_string(out.difference));
    o.int_("reversed_value", out.reversed);
    o.raw("is_palindrome", out.palindrome ? "true" : "false");
    o.int_("difference_value", out.difference);
    o.raw("palindrome_found", out.found ? "true" : "false");
    o.str("last_number", out.last);
    o.int_("iterations_used", static_cast<long long>(out.steps.size()));
    JArr steps;
    for (size_t i = 0; i < out.steps.size(); ++i) {
        const auto& s = out.steps[i];
        JObj row;
        row.int_("iteration", static_cast<long long>(i + 1));
        row.str("number", s.number);
        row.str("reversed", s.reversed);
        row.str("sum", s.sum);
        row.raw("palindrome", s.palindrome ? "true" : "false");
        steps.add(row.str());
    }
    o.raw("steps", steps.str());
    return o.str();
}
} // namespace TaskVariant
