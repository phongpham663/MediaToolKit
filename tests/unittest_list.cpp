/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * Unit tests for toolkit::List<T>:
 *   - Inherits std::list<T> so standard operations work
 *   - Extra methods: append(), for_each() (mutable + const)
 */

#include <string>
#include <vector>
#include "Util/List.h"
#include "unittest_common.h"

using namespace toolkit;

// Helper: build a List<int> from an explicit initializer_list
static List<int> make_list(std::initializer_list<int> values) {
    List<int> lst;
    for (int v : values) lst.push_back(v);
    return lst;
}

// ===========================================================================
// Construction and basic queries
// ===========================================================================

TEST(List_default_empty) {
    List<int> lst;
    CHECK_EQ(lst.size(), (size_t)0, "default constructed size is 0");
    CHECK(lst.empty(), "default constructed is empty");
}

TEST(List_push_back_size) {
    List<int> lst;
    lst.push_back(1);
    lst.push_back(2);
    lst.push_back(3);
    CHECK_EQ(lst.size(), (size_t)3, "size correct after 3 push_backs");
    CHECK(!lst.empty(), "not empty after push_back");
}

TEST(List_push_back_front_back) {
    List<int> lst;
    lst.push_back(10);
    lst.push_back(20);
    lst.push_front(0);
    CHECK_EQ(lst.size(), (size_t)3, "size after 3 pushes");
    CHECK_EQ(lst.front(), 0,  "push_front sets new front");
    CHECK_EQ(lst.back(),  20, "back still correct");
}

TEST(List_emplace_back) {
    List<std::string> lst;
    lst.emplace_back("hello");
    lst.emplace_back("world");
    CHECK_EQ(lst.size(), (size_t)2, "emplace_back size");
    CHECK_EQ(lst.front(), "hello", "first element");
    CHECK_EQ(lst.back(),  "world", "second element");
}

TEST(List_pop_front) {
    auto lst = make_list({1, 2, 3});
    lst.pop_front();
    CHECK_EQ(lst.size(), (size_t)2, "size after pop_front");
    CHECK_EQ(lst.front(), 2, "new front after pop");
}

TEST(List_pop_back) {
    auto lst = make_list({10, 20, 30});
    lst.pop_back();
    CHECK_EQ(lst.size(), (size_t)2, "size after pop_back");
    CHECK_EQ(lst.back(), 20, "new back after pop");
}

TEST(List_clear) {
    auto lst = make_list({1, 2, 3, 4, 5});
    lst.clear();
    CHECK_EQ(lst.size(), (size_t)0, "clear sets size to 0");
    CHECK(lst.empty(), "empty after clear");
}

// ===========================================================================
// for_each (mutable)
// ===========================================================================

TEST(List_for_each_mutable_sum) {
    auto lst = make_list({1, 2, 3});
    int sum = 0;
    lst.for_each([&](int &v) { sum += v; });
    CHECK_EQ(sum, 6, "for_each mutable computes correct sum");
}

TEST(List_for_each_mutates_elements) {
    auto lst = make_list({1, 2, 3});
    lst.for_each([](int &v) { v *= 2; });
    std::vector<int> result;
    lst.for_each([&](int &v) { result.push_back(v); });
    CHECK_EQ(result[0], 2, "first element doubled");
    CHECK_EQ(result[1], 4, "second element doubled");
    CHECK_EQ(result[2], 6, "third element doubled");
}

TEST(List_for_each_const) {
    const auto lst = make_list({10, 20, 30});
    int count = 0;
    lst.for_each([&](const int &) { ++count; });
    CHECK_EQ(count, 3, "const for_each visits all elements");
}

TEST(List_for_each_empty) {
    List<int> lst;
    int count = 0;
    lst.for_each([&](int &) { ++count; });
    CHECK_EQ(count, 0, "for_each on empty list visits nothing");
}

// ===========================================================================
// append
// ===========================================================================

TEST(List_append_moves_elements) {
    auto a = make_list({1, 2, 3});
    auto b = make_list({4, 5, 6});
    a.append(b);
    CHECK_EQ(a.size(), (size_t)6, "appended list has combined size");
    CHECK_EQ(a.back(), 6, "last element is from b");
    CHECK(b.empty(), "source list is empty after append");
}

TEST(List_append_to_empty) {
    List<int> a;
    auto b = make_list({1, 2, 3});
    a.append(b);
    CHECK_EQ(a.size(), (size_t)3, "append to empty gives source size");
    CHECK_EQ(a.front(), 1, "first element correct after append to empty");
    CHECK(b.empty(), "source cleared after append");
}

TEST(List_append_empty_source) {
    auto a = make_list({1, 2});
    List<int> b;
    a.append(b);
    CHECK_EQ(a.size(), (size_t)2, "append of empty source does not change dest");
    CHECK(b.empty(), "empty source remains empty");
}

TEST(List_append_preserves_order) {
    auto a = make_list({1, 2});
    auto b = make_list({3, 4});
    a.append(b);
    std::vector<int> collected;
    a.for_each([&](int &v) { collected.push_back(v); });
    CHECK_EQ(collected[0], 1, "order preserved: element 0");
    CHECK_EQ(collected[1], 2, "order preserved: element 1");
    CHECK_EQ(collected[2], 3, "order preserved: element 2");
    CHECK_EQ(collected[3], 4, "order preserved: element 3");
}

TEST(List_append_then_append_again) {
    auto a = make_list({1});
    auto b = make_list({2});
    auto c = make_list({3});
    a.append(b);
    a.append(c);
    CHECK_EQ(a.size(), (size_t)3, "double append gives correct size");
    CHECK(b.empty(), "b empty after first append");
    CHECK(c.empty(), "c empty after second append");
}

// ===========================================================================
// Iterator compatibility (inherited from std::list)
// ===========================================================================

TEST(List_range_for) {
    auto lst = make_list({5, 10, 15});
    int sum = 0;
    for (auto &v : lst) { sum += v; }
    CHECK_EQ(sum, 30, "range-for works correctly");
}

TEST(List_iterator_begin_end) {
    auto lst = make_list({7, 8, 9});
    int first = *lst.begin();
    CHECK_EQ(first, 7, "begin() points to first element");
}

// ===========================================================================
// main
// ===========================================================================

int main() {
    setup_logger();
    return run_all_tests("List Unit Tests");
}
