// What a test of the engine is written with: a TEST(Name) { ... } in the file of
// its part of the engine, which test_main.cpp runs with all others, and a CHECK
// for each thing that must be so.
#pragma once

#include <filesystem>
#include <iostream>
#include <vector>

// How many things were not as they must be.
inline int failures = 0;

inline void expect(bool condition, const char *what) {
    if (condition) return;
    std::cerr << "FAILED: " << what << "\n";
    failures++;
}

#define TEXT_OF(value)    #value
#define PLACE(file, line) file ":" TEXT_OF(line)
#define CHECK(condition)  expect(static_cast<bool>(condition), PLACE(__FILE__, __LINE__) ": " #condition)

// The folder of the script tests, where models lie too.
inline std::filesystem::path scripts;

// All the tests there are: each is put here before main begins.
inline std::vector<void (*)()> &tests() {
    static std::vector<void (*)()> all;
    return all;
}

#define TEST(name)                                                                           \
    static void test##name();                                                                \
    [[maybe_unused]] static const bool listed##name = (tests().push_back(test##name), true); \
    static void test##name()
