/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * Unit tests for _RingStorage<T>:
 *   - Frame acceptance logic (key frame required for IDR)
 *   - GOP creation and counting
 *   - max_gop_size enforcement
 *   - max_size overflow / eviction
 *   - clearCache semantics
 *   - clone independence
 */

#include <string>
#include <vector>
#include "Util/RingBuffer.h"
#include "unittest_common.h"

using namespace toolkit;

// Helper: count total frames stored across all GOPs
static size_t total_frames(const _RingStorage<int> &s) {
    size_t count = 0;
    s.getCache().for_each([&](const List<std::pair<bool, int>> &gop) {
        count += gop.size();
    });
    return count;
}

// Helper: count GOP slots (including empty trailing slot)
static size_t gop_count(const _RingStorage<int> &s) {
    return s.getCache().size();
}

// ===========================================================================
// Frame acceptance logic
// ===========================================================================

TEST(RingStorage_non_key_before_key_is_stored) {
    // Before any key frame: _started=false, _have_idr=false.
    // Condition: !_have_idr && _started → false → frame IS stored.
    _RingStorage<int> s(100, 10);
    s.write(99, false);
    CHECK_EQ(total_frames(s), (size_t)1, "non-key before first key frame is stored (started=false)");
}

TEST(RingStorage_key_frame_starts_idr) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);   // key frame
    // After key: _have_idr=true, _started=true
    // The key frame is stored in the current GOP slot
    CHECK_EQ(total_frames(s), (size_t)1, "key frame is stored");
}

TEST(RingStorage_non_key_after_key_stored) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);
    s.write(2, false);
    s.write(3, false);
    CHECK_EQ(total_frames(s), (size_t)3, "key + 2 non-key all stored");
}

TEST(RingStorage_after_clear_non_key_dropped) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);   // sets _started=true, _have_idr=true
    s.clearCache();     // resets _have_idr=false, but _started stays true
    s.write(10, false); // !_have_idr && _started → dropped
    CHECK_EQ(total_frames(s), (size_t)0, "non-key after clearCache dropped");
}

TEST(RingStorage_after_clear_key_restores_idr) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);
    s.clearCache();
    s.write(10, false); // dropped
    s.write(20, true);  // new key → restores IDR
    s.write(30, false); // stored
    CHECK_EQ(total_frames(s), (size_t)2, "after second key: key+non-key stored");
}

// ===========================================================================
// GOP creation
// ===========================================================================

TEST(RingStorage_new_key_creates_new_gop) {
    // First key: no new GOP (back is empty at start)
    // Second key: back is non-empty → new GOP added
    _RingStorage<int> s(100, 10);
    s.write(1, true);   // GOP 1 (initially back is empty, so no new GOP added)
    s.write(2, false);  // non-key → same GOP
    s.write(3, true);   // new key → back is non-empty → push new GOP slot
    // Now we have: [GOP1: {key=1, nk=2}], [GOP2: {key=3}]
    // Plus the trailing empty slot? No: emplace_back happens before write
    // Let's count GOPs: should be 2 (each key frame's group + current slot)
    CHECK(gop_count(s) >= 2u, "second key frame starts a new GOP");
}

TEST(RingStorage_multiple_gops_counted) {
    _RingStorage<int> s(100, 10);
    // Write 3 GOPs: K,P,P / K,P / K
    s.write(1, true);
    s.write(2, false);
    s.write(3, false);
    s.write(4, true);
    s.write(5, false);
    s.write(6, true);
    // 3 key frames → 3 GOPs (the 2nd and 3rd key create new slots)
    CHECK(gop_count(s) >= 3u, "three key frames → at least 3 GOP slots");
}

// ===========================================================================
// max_gop_size enforcement
// ===========================================================================

TEST(RingStorage_max_gop_size_evicts_oldest) {
    // max_gop_size = 2: at most 2 GOPs kept
    _RingStorage<int> s(1000, 2);
    s.write(1, true);   // GOP 1
    s.write(2, false);
    s.write(3, true);   // GOP 2
    s.write(4, false);
    s.write(5, true);   // GOP 3 → evict GOP 1
    // Total frames: GOP2 {3,4} + GOP3 {5} = 3 frames
    CHECK_EQ(total_frames(s), (size_t)3, "oldest GOP evicted when max_gop_size exceeded");
}

TEST(RingStorage_max_gop_size_1_keeps_only_last) {
    _RingStorage<int> s(1000, 1);
    s.write(10, true);
    s.write(11, false);
    s.write(12, false);
    s.write(20, true);  // new GOP → evict GOP with {10,11,12}
    CHECK_EQ(total_frames(s), (size_t)1, "max_gop_size=1 keeps only current key frame");
}

// ===========================================================================
// max_size overflow / eviction
// ===========================================================================

TEST(RingStorage_size_overflow_evicts_gops) {
    // max_size must be >= RING_MIN_SIZE (32). Use 32 so we can trigger overflow easily.
    // GOP1: 20 frames, GOP2: 13 frames → total 33 > 32 → evict GOP1 (20 frames).
    // Remaining: GOP2 = 13 frames.
    _RingStorage<int> s(32, 100);
    s.write(100, true);  // GOP1 start
    for (int i = 0; i < 19; ++i) s.write(i, false);  // 19 non-key → GOP1 = 20
    s.write(200, true);  // GOP2 start
    for (int i = 0; i < 12; ++i) s.write(i, false);  // 12 non-key → GOP2 = 13
    // total = 33 > 32 → evict GOP1
    CHECK_EQ(total_frames(s), (size_t)13, "overflow evicts oldest GOP");
}

TEST(RingStorage_size_overflow_clears_all_when_single_gop_overflows) {
    // Single GOP with 33 frames overflows max_size=32 with only 1 GOP → clearCache.
    _RingStorage<int> s(32, 100);
    s.write(1, true);  // GOP1 start (_started=true, _have_idr=true)
    for (int i = 0; i < 32; ++i) s.write(i, false);  // 32 non-key → total 33 > 32
    // Only 1 GOP → cannot evict → clearCache
    CHECK_EQ(total_frames(s), (size_t)0, "single overflowing GOP triggers clearCache");
}

// ===========================================================================
// clearCache
// ===========================================================================

TEST(RingStorage_clearCache_resets_size) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);
    s.write(2, false);
    s.write(3, true);
    s.clearCache();
    CHECK_EQ(total_frames(s), (size_t)0, "clearCache removes all frames");
}

TEST(RingStorage_clearCache_leaves_one_empty_gop_slot) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);
    s.write(2, true);
    s.clearCache();
    CHECK_EQ(gop_count(s), (size_t)1, "clearCache leaves exactly one empty GOP slot");
}

// ===========================================================================
// clone independence
// ===========================================================================

TEST(RingStorage_clone_is_independent) {
    _RingStorage<int> s(100, 10);
    s.write(1, true);
    s.write(2, false);
    auto clone = s.clone();

    // Write more to original: should NOT affect clone
    s.write(3, false);
    CHECK_EQ(total_frames(*clone), (size_t)2, "clone is independent of original after cloning");
    CHECK_EQ(total_frames(s), (size_t)3, "original has new frame");
}

TEST(RingStorage_clone_has_same_initial_content) {
    _RingStorage<int> s(100, 10);
    s.write(42, true);
    s.write(43, false);
    auto clone = s.clone();
    CHECK_EQ(total_frames(*clone), (size_t)2, "clone has same number of frames as original");
}

// ===========================================================================
// RingBuffer::write with delegate
// ===========================================================================

TEST(RingBuffer_write_uses_delegate_when_set) {
    int received = -1;
    bool key_flag = false;

    struct TestDelegate : public RingDelegate<int> {
        int &_received;
        bool &_key;
        TestDelegate(int &r, bool &k) : _received(r), _key(k) {}
        void onWrite(int in, bool is_key) override {
            _received = in;
            _key = is_key;
        }
    };

    auto ring = std::make_shared<RingBuffer<int>>(32);
    auto delegate = std::make_shared<TestDelegate>(received, key_flag);
    ring->setDelegate(delegate);
    ring->write(777, true);
    CHECK_EQ(received, 777, "delegate receives written value");
    CHECK(key_flag, "delegate receives key flag");
}

TEST(RingBuffer_flushGop_iterates_stored_frames) {
    auto ring = std::make_shared<RingBuffer<int>>(100);
    ring->write(1, true);
    ring->write(2, false);
    ring->write(3, false);

    std::vector<int> flushed;
    ring->flushGop([&](const int &v) { flushed.push_back(v); });
    CHECK_EQ(flushed.size(), (size_t)3, "flushGop visits all stored frames");
    CHECK_EQ(flushed[0], 1, "first frame is key");
    CHECK_EQ(flushed[2], 3, "third frame is last non-key");
}

TEST(RingBuffer_initial_reader_count_zero) {
    auto ring = std::make_shared<RingBuffer<int>>(64);
    CHECK_EQ(ring->readerCount(), 0, "no readers initially");
}

// ===========================================================================
// main
// ===========================================================================

int main() {
    setup_logger();
    return run_all_tests("RingBuffer Unit Tests");
}
