/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * Unit tests for NoticeCenter:
 *   - addListener / emitEvent basic flow
 *   - Return value (count of listeners called)
 *   - Multiple listeners on same event
 *   - Multiple independent events
 *   - delListener by (tag, event)
 *   - delListener by tag only (all events)
 *   - clearAll
 *   - emitEventSafe (type-safe variant)
 *   - No listeners: returns 0
 */

#include <atomic>
#include <string>
#include "Util/NoticeCenter.h"
#include "unittest_common.h"

using namespace toolkit;

// We use a fresh NoticeCenter instance per test (not the global singleton)
// to avoid cross-test interference.

// ===========================================================================
// Basic emit / addListener
// ===========================================================================

TEST(NoticeCenter_emit_no_listeners_returns_0) {
    NoticeCenter nc;
    int ret = nc.emitEvent("event.test");
    CHECK_EQ(ret, 0, "emitEvent with no listeners returns 0");
}

TEST(NoticeCenter_add_one_listener_emit_calls_it) {
    NoticeCenter nc;
    int called = 0;
    int tag = 0;
    nc.addListener(&tag, "my.event", [&]() { ++called; });
    int ret = nc.emitEvent("my.event");
    CHECK_EQ(ret, 1, "emitEvent returns 1 when one listener present");
    CHECK_EQ(called, 1, "listener was called exactly once");
}

TEST(NoticeCenter_listener_receives_args) {
    NoticeCenter nc;
    int tag = 0;
    int received_a = 0;
    std::string received_b;
    nc.addListener(&tag, "data.event", [&](int a, const std::string &b) {
        received_a = a;
        received_b = b;
    });
    nc.emitEvent("data.event", 42, std::string("hello"));
    CHECK_EQ(received_a, 42, "listener receives int arg");
    CHECK_EQ(received_b, "hello", "listener receives string arg");
}

TEST(NoticeCenter_emit_wrong_event_does_not_call_listener) {
    NoticeCenter nc;
    int tag = 0;
    int called = 0;
    nc.addListener(&tag, "event.A", [&]() { ++called; });
    nc.emitEvent("event.B");
    CHECK_EQ(called, 0, "listener for event.A not called on event.B");
}

// ===========================================================================
// Multiple listeners
// ===========================================================================

TEST(NoticeCenter_multiple_listeners_same_event_all_called) {
    NoticeCenter nc;
    int tag1 = 0, tag2 = 0, tag3 = 0;
    int count = 0;
    nc.addListener(&tag1, "multi", [&]() { ++count; });
    nc.addListener(&tag2, "multi", [&]() { ++count; });
    nc.addListener(&tag3, "multi", [&]() { ++count; });
    int ret = nc.emitEvent("multi");
    CHECK_EQ(ret, 3, "emitEvent returns 3 when three listeners");
    CHECK_EQ(count, 3, "all three listeners were called");
}

TEST(NoticeCenter_same_tag_multiple_listeners_same_event) {
    // addListener uses unordered_multimap so same tag can register multiple times
    NoticeCenter nc;
    int tag = 0;
    int count = 0;
    nc.addListener(&tag, "event", [&]() { ++count; });
    nc.addListener(&tag, "event", [&]() { ++count; });
    nc.emitEvent("event");
    CHECK_EQ(count, 2, "same tag can register multiple listeners for same event");
}

// ===========================================================================
// Multiple events
// ===========================================================================

TEST(NoticeCenter_multiple_events_independent) {
    NoticeCenter nc;
    int tagA = 0, tagB = 0;
    int countA = 0, countB = 0;
    nc.addListener(&tagA, "event.A", [&]() { ++countA; });
    nc.addListener(&tagB, "event.B", [&]() { ++countB; });
    nc.emitEvent("event.A");
    CHECK_EQ(countA, 1, "event.A listener called");
    CHECK_EQ(countB, 0, "event.B listener not called by event.A");
    nc.emitEvent("event.B");
    CHECK_EQ(countB, 1, "event.B listener called");
    CHECK_EQ(countA, 1, "event.A listener not called by event.B");
}

// ===========================================================================
// delListener by (tag, event)
// ===========================================================================

TEST(NoticeCenter_delListener_tag_event_removes_listener) {
    NoticeCenter nc;
    int tag = 0;
    int called = 0;
    nc.addListener(&tag, "evt", [&]() { ++called; });
    nc.delListener(&tag, "evt");
    nc.emitEvent("evt");
    CHECK_EQ(called, 0, "listener not called after delListener(tag, event)");
}

TEST(NoticeCenter_delListener_tag_event_leaves_other_events) {
    NoticeCenter nc;
    int tag = 0;
    int calledA = 0, calledB = 0;
    nc.addListener(&tag, "A", [&]() { ++calledA; });
    nc.addListener(&tag, "B", [&]() { ++calledB; });
    nc.delListener(&tag, "A");
    nc.emitEvent("A");
    nc.emitEvent("B");
    CHECK_EQ(calledA, 0, "A listener removed");
    CHECK_EQ(calledB, 1, "B listener still active");
}

TEST(NoticeCenter_delListener_nonexistent_event_is_safe) {
    NoticeCenter nc;
    int tag = 0;
    // Should not throw or crash
    bool ok = true;
    try {
        nc.delListener(&tag, "nonexistent.event");
    } catch (...) {
        ok = false;
    }
    CHECK(ok, "delListener on non-existent event does not throw");
}

// ===========================================================================
// delListener by tag only (all events)
// ===========================================================================

TEST(NoticeCenter_delListener_tag_only_removes_from_all_events) {
    NoticeCenter nc;
    int tag = 0;
    int calledA = 0, calledB = 0;
    nc.addListener(&tag, "X", [&]() { ++calledA; });
    nc.addListener(&tag, "Y", [&]() { ++calledB; });
    nc.delListener(&tag);  // remove from all events
    nc.emitEvent("X");
    nc.emitEvent("Y");
    CHECK_EQ(calledA, 0, "tag removed from event X");
    CHECK_EQ(calledB, 0, "tag removed from event Y");
}

TEST(NoticeCenter_delListener_tag_only_leaves_other_tags) {
    NoticeCenter nc;
    int myTag = 0, otherTag = 1;
    int calledMine = 0, calledOther = 0;
    nc.addListener(&myTag,    "event", [&]() { ++calledMine; });
    nc.addListener(&otherTag, "event", [&]() { ++calledOther; });
    nc.delListener(&myTag);
    nc.emitEvent("event");
    CHECK_EQ(calledMine,  0, "myTag listener removed");
    CHECK_EQ(calledOther, 1, "otherTag listener still active");
}

// ===========================================================================
// clearAll
// ===========================================================================

TEST(NoticeCenter_clearAll_removes_everything) {
    NoticeCenter nc;
    int tag1 = 0, tag2 = 0;
    int c1 = 0, c2 = 0;
    nc.addListener(&tag1, "alpha", [&]() { ++c1; });
    nc.addListener(&tag2, "beta",  [&]() { ++c2; });
    nc.clearAll();
    nc.emitEvent("alpha");
    nc.emitEvent("beta");
    CHECK_EQ(c1, 0, "alpha listener cleared");
    CHECK_EQ(c2, 0, "beta listener cleared");
}

// ===========================================================================
// emitEventSafe
// ===========================================================================

TEST(NoticeCenter_emitEventSafe_calls_listener) {
    NoticeCenter nc;
    int tag = 0, called = 0;
    // Listener and emit must share the same deduced type.
    // Passing an lvalue causes ArgsType = int& → stl_func = std::function<void(int&)>.
    // Listener must accept int& to match.
    nc.addListener(&tag, "safe.event", [&](int &v) { called += v; });
    int arg = 5;
    int ret = nc.emitEventSafe("safe.event", arg);
    CHECK_EQ(ret, 1, "emitEventSafe returns listener count");
    CHECK_EQ(called, 5, "emitEventSafe passes args correctly");
}

// ===========================================================================
// Re-registration after deletion
// ===========================================================================

TEST(NoticeCenter_reregister_after_del) {
    NoticeCenter nc;
    int tag = 0, called = 0;
    nc.addListener(&tag, "evt", [&]() { ++called; });
    nc.delListener(&tag, "evt");
    nc.addListener(&tag, "evt", [&]() { ++called; });
    nc.emitEvent("evt");
    CHECK_EQ(called, 1, "re-registered listener works after del");
}

// ===========================================================================
// main
// ===========================================================================

int main() {
    setup_logger();
    return run_all_tests("NoticeCenter Unit Tests");
}
