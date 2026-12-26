#pragma once

// tiny test helper, no external deps

#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

inline int& failures() {
    static int f = 0;
    return f;
}

struct Registrar {
    Registrar(const std::string& n, std::function<void()> f) { registry().push_back({n, f}); }
};

#define TEST(name)                                  \
    static void test_##name();                      \
    static Registrar reg_##name(#name, test_##name); \
    static void test_##name()

#define CHECK(cond)                                                                \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << " " #cond "\n"; \
            ++failures();                                                          \
        }                                                                          \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

inline int runAll() {
    for (auto& t : registry()) {
        int before = failures();
        t.fn();
        std::cout << (failures() == before ? "ok   " : "FAIL ") << t.name << "\n";
    }
    std::cout << registry().size() << " tests, " << failures() << " failed checks\n";
    return failures() ? 1 : 0;
}
