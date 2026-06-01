/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * Unit tests for Buffer hierarchy:
 *   - BufferRaw  (create, setCapacity, assign, setSize, bounds check)
 *   - BufferLikeString  (append, erase, insert, substr, resize, edge cases)
 *   - BufferOffset / BufferString  (view, size, data pointer)
 */

#include <cstring>
#include <stdexcept>
#include "Network/Buffer.h"
#include "unittest_common.h"

using namespace toolkit;

// ===========================================================================
// BufferRaw
// ===========================================================================

TEST(BufferRaw_create_default) {
    auto buf = BufferRaw::create();
    CHECK(buf != nullptr, "create() returns non-null");
    CHECK_EQ(buf->size(), (size_t)0, "default size is 0");
    CHECK_EQ(buf->getCapacity(), (size_t)0, "default capacity is 0");
}

TEST(BufferRaw_create_with_size) {
    auto buf = BufferRaw::create(128);
    CHECK(buf != nullptr, "create(128) returns non-null");
    CHECK(buf->getCapacity() >= 128u, "capacity >= requested");
}

TEST(BufferRaw_assign_cstring) {
    auto buf = BufferRaw::create();
    const char *msg = "hello mediaToolKit";
    buf->assign(msg);
    CHECK_EQ(buf->size(), strlen(msg), "size equals strlen after assign");
    CHECK_EQ(std::string(buf->data(), buf->size()), std::string(msg), "data matches assigned string");
}

TEST(BufferRaw_assign_with_explicit_size) {
    auto buf = BufferRaw::create();
    buf->assign("hello\0world", 11);
    CHECK_EQ(buf->size(), (size_t)11, "size equals explicit length (with embedded null)");
    CHECK_EQ(buf->data()[5], '\0', "embedded null preserved");
}

TEST(BufferRaw_setSize_valid) {
    auto buf = BufferRaw::create(64);
    buf->setSize(32);
    CHECK_EQ(buf->size(), (size_t)32, "setSize(32) reflects correctly");
}

TEST(BufferRaw_setSize_out_of_range_throws) {
    auto buf = BufferRaw::create(16);
    CHECK_THROW(buf->setSize(100), std::invalid_argument, "setSize beyond capacity throws");
}

TEST(BufferRaw_setCapacity_reuse_small) {
    // Buffers < 2 KB should be reused when new capacity <= current
    auto buf = BufferRaw::create(512);
    buf->assign("init");
    char *ptr_before = buf->data();
    buf->setCapacity(256);   // smaller → should reuse (< 2K threshold)
    CHECK_EQ((void*)buf->data(), (void*)ptr_before, "ptr unchanged for small buffer reuse");
}

TEST(BufferRaw_setCapacity_grow_reallocates) {
    auto buf = BufferRaw::create(64);
    buf->assign("data");
    buf->setCapacity(4096);  // grow → must reallocate
    CHECK(buf->getCapacity() >= 4096u, "capacity updated after grow");
}

TEST(BufferRaw_data_null_terminated_after_assign) {
    auto buf = BufferRaw::create();
    buf->assign("test");
    CHECK_EQ(buf->data()[buf->size()], '\0', "data is null-terminated after assign");
}

// ===========================================================================
// BufferLikeString
// ===========================================================================

TEST(BufferLikeString_default_empty) {
    BufferLikeString s;
    CHECK_EQ(s.size(), (size_t)0, "default constructed size is 0");
    CHECK(s.empty(), "default constructed is empty");
}

TEST(BufferLikeString_construct_from_string) {
    BufferLikeString s(std::string("hello"));
    CHECK_EQ(s.size(), (size_t)5, "size from string ctor");
    CHECK_EQ(s[0], 'h', "first char correct");
    CHECK_EQ(s[4], 'o', "last char correct");
}

TEST(BufferLikeString_append_string) {
    BufferLikeString s("foo");
    s.append(std::string("bar"));
    CHECK_EQ(s.size(), (size_t)6, "size after append");
    CHECK_EQ(std::string(s.data(), s.size()), "foobar", "content after append");
}

TEST(BufferLikeString_append_cstr) {
    BufferLikeString s("abc");
    s.append("def");
    CHECK_EQ(std::string(s.data(), s.size()), "abcdef", "append c-string");
}

TEST(BufferLikeString_erase_head) {
    BufferLikeString s("hello world");
    s.erase(0, 6);   // erase "hello "
    CHECK_EQ(std::string(s.data(), s.size()), "world", "erase head 6 bytes");
}

TEST(BufferLikeString_erase_tail) {
    BufferLikeString s("hello world");
    s.erase(5);      // erase from pos 5 to end
    CHECK_EQ(std::string(s.data(), s.size()), "hello", "erase tail from pos 5");
}

TEST(BufferLikeString_erase_all) {
    BufferLikeString s("hello");
    s.erase(0);      // erase all
    CHECK_EQ(s.size(), (size_t)0, "erase(0) clears all");
    CHECK(s.empty(), "empty after erase all");
}

TEST(BufferLikeString_erase_head_out_of_range_throws) {
    BufferLikeString s("hi");
    CHECK_THROW(s.erase(0, 10), std::out_of_range, "erase head beyond size throws");
}

TEST(BufferLikeString_substr_full) {
    BufferLikeString s("hello world");
    auto sub = s.substr(0);
    CHECK_EQ(sub, "hello world", "substr from 0 gives full string");
}

TEST(BufferLikeString_substr_partial) {
    BufferLikeString s("hello world");
    auto sub = s.substr(6, 5);
    CHECK_EQ(sub, "world", "substr(6,5) gives 'world'");
}

TEST(BufferLikeString_substr_out_of_range_throws) {
    BufferLikeString s("hi");
    CHECK_THROW(s.substr(0, 100), std::out_of_range, "substr beyond size throws");
}

TEST(BufferLikeString_resize_grow) {
    BufferLikeString s("abc");
    s.resize(6, 'x');
    CHECK_EQ(s.size(), (size_t)6, "resize grow size");
    CHECK_EQ(s[3], 'x', "padded with fill char");
    CHECK_EQ(s[5], 'x', "last padded char");
}

TEST(BufferLikeString_resize_shrink) {
    BufferLikeString s("abcdef");
    s.resize(3);
    CHECK_EQ(s.size(), (size_t)3, "resize shrink size");
    CHECK_EQ(std::string(s.data(), s.size()), "abc", "content after shrink");
}

TEST(BufferLikeString_operator_index) {
    BufferLikeString s("xyz");
    CHECK_EQ(s[0], 'x', "operator[] index 0");
    CHECK_EQ(s[2], 'z', "operator[] index 2");
    CHECK_THROW(s[10], std::out_of_range, "operator[] out of range throws");
}

TEST(BufferLikeString_push_back) {
    BufferLikeString s("ab");
    s.push_back('c');
    CHECK_EQ(s.size(), (size_t)3, "push_back increases size");
    CHECK_EQ(s[2], 'c', "pushed char present");
}

TEST(BufferLikeString_clear) {
    BufferLikeString s("data");
    s.clear();
    CHECK_EQ(s.size(), (size_t)0, "clear sets size to 0");
    CHECK(s.empty(), "empty after clear");
}

TEST(BufferLikeString_move_constructor) {
    BufferLikeString src("hello");
    BufferLikeString dst(std::move(src));
    CHECK_EQ(std::string(dst.data(), dst.size()), "hello", "move ctor preserves data");
    CHECK_EQ(src.size(), (size_t)0, "moved-from is empty");
}

TEST(BufferLikeString_assign_operator) {
    BufferLikeString s;
    s = "assigned";
    CHECK_EQ(std::string(s.data(), s.size()), "assigned", "operator= from c-string");
}

TEST(BufferLikeString_erase_then_append) {
    BufferLikeString s("hello world");
    s.erase(0, 6);
    s.append(" suffix");
    CHECK_EQ(std::string(s.data(), s.size()), "world suffix", "erase head then append");
}

// ===========================================================================
// BufferString (BufferOffset<std::string>)
// ===========================================================================

TEST(BufferString_full_view) {
    std::string raw = "fullview";
    auto buf = std::make_shared<BufferString>(raw);
    CHECK_EQ(buf->size(), raw.size(), "BufferString size matches source");
    CHECK_EQ(std::string(buf->data(), buf->size()), raw, "BufferString data matches source");
}

TEST(BufferString_offset_view) {
    std::string raw = "hello world";
    auto buf = std::make_shared<BufferString>(raw, 6, 5);
    CHECK_EQ(buf->size(), (size_t)5, "offset view size is 5");
    CHECK_EQ(std::string(buf->data(), buf->size()), "world", "offset view content");
}

TEST(BufferString_offset_zero_len_means_rest) {
    std::string raw = "abcdef";
    auto buf = std::make_shared<BufferString>(raw, 2);  // offset=2, len=0 → rest
    CHECK_EQ(std::string(buf->data(), buf->size()), "cdef", "offset 2, no len → rest of string");
}

// ===========================================================================
// main
// ===========================================================================

int main() {
    setup_logger();
    return run_all_tests("Buffer Unit Tests");
}
