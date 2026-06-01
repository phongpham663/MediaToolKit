/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * This file is part of MediaToolKit(https://github.com/cvedix/MediaToolKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef UNITTEST_COMMON_H
#define UNITTEST_COMMON_H

#include <atomic>
#include <functional>
#include <string>
#include <vector>
#include "Util/logger.h"

using namespace toolkit;

// ---------------------------------------------------------------------------
// Global counters
// ---------------------------------------------------------------------------
static std::atomic<int> g_passed { 0 };
static std::atomic<int> g_failed { 0 };

// ---------------------------------------------------------------------------
// Assertion macros
// ---------------------------------------------------------------------------
#define CHECK(condition, msg)                                                        \
    do {                                                                             \
        if (!(condition)) {                                                          \
            ErrorL << "[FAIL] " << (msg) << "  (line " << __LINE__ << ")";          \
            ++g_failed;                                                              \
        } else {                                                                     \
            InfoL  << "[PASS] " << (msg);                                            \
            ++g_passed;                                                              \
        }                                                                            \
    } while (0)

#define CHECK_EQ(a, b, msg)                                                          \
    do {                                                                             \
        if ((a) != (b)) {                                                            \
            ErrorL << "[FAIL] " << (msg)                                             \
                   << "  expected=" << (b) << " got=" << (a)                        \
                   << "  (line " << __LINE__ << ")";                                \
            ++g_failed;                                                              \
        } else {                                                                     \
            InfoL  << "[PASS] " << (msg);                                            \
            ++g_passed;                                                              \
        }                                                                            \
    } while (0)

#define CHECK_NE(a, b, msg)                                                          \
    do {                                                                             \
        if ((a) == (b)) {                                                            \
            ErrorL << "[FAIL] " << (msg)                                             \
                   << "  values should differ but both=" << (a)                     \
                   << "  (line " << __LINE__ << ")";                                \
            ++g_failed;                                                              \
        } else {                                                                     \
            InfoL  << "[PASS] " << (msg);                                            \
            ++g_passed;                                                              \
        }                                                                            \
    } while (0)

#define CHECK_THROW(expr, ExcType, msg)                                              \
    do {                                                                             \
        bool _threw = false;                                                         \
        try { (expr); } catch (const ExcType &) { _threw = true; }                  \
        catch (...) {}                                                               \
        if (!_threw) {                                                               \
            ErrorL << "[FAIL] " << (msg) << " — expected " #ExcType " not thrown"   \
                   << "  (line " << __LINE__ << ")";                                \
            ++g_failed;                                                              \
        } else {                                                                     \
            InfoL  << "[PASS] " << (msg);                                            \
            ++g_passed;                                                              \
        }                                                                            \
    } while (0)

// ---------------------------------------------------------------------------
// Test suite runner
// ---------------------------------------------------------------------------
using TestFn = std::function<void()>;

struct TestCase {
    std::string name;
    TestFn      fn;
};

static std::vector<TestCase> g_test_cases;

static void register_test(const char *name, TestFn fn) {
    g_test_cases.push_back({ name, std::move(fn) });
}

// Run all registered tests and return exit code (0 = all passed)
static int run_all_tests(const char *suite_name) {
    InfoL << "======================================================";
    InfoL << "  Running test suite: " << suite_name;
    InfoL << "======================================================";

    for (auto &tc : g_test_cases) {
        InfoL << "--- " << tc.name << " ---";
        try {
            tc.fn();
        } catch (const std::exception &ex) {
            ErrorL << "[FAIL] uncaught exception: " << ex.what();
            ++g_failed;
        } catch (...) {
            ErrorL << "[FAIL] uncaught unknown exception";
            ++g_failed;
        }
    }

    InfoL << "======================================================";
    InfoL << "  Results: " << g_passed.load() << " passed, "
          << g_failed.load() << " failed";
    InfoL << "======================================================";

    return g_failed.load() > 0 ? 1 : 0;
}

// Convenience macro to register a test
#define TEST(name) \
    static void _test_##name(); \
    static int _reg_##name = (register_test(#name, _test_##name), 0); \
    static void _test_##name()

// ---------------------------------------------------------------------------
// Logger setup helper
// ---------------------------------------------------------------------------
static void setup_logger() {
    Logger::Instance().add(std::make_shared<ConsoleChannel>());
    Logger::Instance().setWriter(std::make_shared<AsyncLogWriter>());
}

#endif // UNITTEST_COMMON_H
