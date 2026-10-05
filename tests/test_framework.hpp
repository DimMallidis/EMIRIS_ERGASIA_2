#pragma once

#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// minimal unit test framework, every test registers itself and run_tests calls them all

struct TestCase {
    std::string name;            // printed name of the test
    std::function<void()> body;  // the test code
};

// global list of registered tests
inline std::vector<TestCase>& testRegistry() {
    static std::vector<TestCase> tests;
    return tests;
}

// number of failed checks in the current run
inline int& failedChecks() {
    static int failed = 0;
    return failed;
}

// adds a test to the registry at static initialization time
struct TestRegistrar {
    TestRegistrar(const std::string& name, std::function<void()> body) {
        testRegistry().push_back({name, body});
    }
};

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)

// declares and registers a test function
#define TEST(name)                                                         \
    static void name();                                                    \
    static TestRegistrar TEST_CONCAT(registrar_, name)(#name, name);       \
    static void name()

// fails the check if the condition is false, keeps running the test
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "  FAILED " << __FILE__ << ":" << __LINE__        \
                      << ": " << #cond << "\n";                            \
            ++failedChecks();                                              \
        }                                                                  \
    } while (0)

// compares two floating point values with a tolerance
#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

// checks that the expression throws the given exception type
#define CHECK_THROWS(expr, exception_type)                                 \
    do {                                                                   \
        bool thrown = false;                                               \
        try { expr; } catch (const exception_type&) { thrown = true; }     \
        CHECK(thrown);                                                     \
    } while (0)
