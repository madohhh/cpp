#pragma once

#include <iostream>
#include <string>
#include <vector>

namespace train_test {

struct TestCase {
    std::string name;
    void (*function)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline void reportFailure(
    const char* file,
    int line,
    const std::string& expression
) {
    std::cerr << "[FAIL] " << file << ':' << line << "  " << expression << '\n';
    ++failureCount();
}

struct Registrar {
    Registrar(const char* name, void (*function)()) {
        registry().push_back({name, function});
    }
};

template <typename Left, typename Right>
void checkEqual(
    const Left& actual,
    const Right& expected,
    const char* actualExpression,
    const char* expectedExpression,
    const char* file,
    int line
) {
    if (!(actual == expected)) {
        reportFailure(
            file,
            line,
            std::string(actualExpression) + " == " + expectedExpression
        );
    }
}

}  // namespace train_test

#define TEST_CASE(name)                                                   \
    static void name();                                                   \
    static const train_test::Registrar registrar_##name(#name, name);     \
    static void name()

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            train_test::reportFailure(__FILE__, __LINE__, #condition);    \
        }                                                                 \
    } while (false)

#define CHECK_EQ(actual, expected)                                        \
    do {                                                                  \
        train_test::checkEqual(                                           \
            (actual), (expected), #actual, #expected, __FILE__, __LINE__  \
        );                                                                \
    } while (false)
