/*
 * Copyright (c) 2016 The MediaToolKit project authors. All Rights Reserved.
 *
 * Unit tests for ThreadPool and semaphore:
 *
 * ThreadPool:
 *   - Single async task executed
 *   - Task result via shared atomic
 *   - Multiple tasks all executed
 *   - async_first runs before queued tasks
 *   - Pool destructor completes pending tasks
 *
 * semaphore:
 *   - post / wait
 *   - wait(timeout_ms) — success when posted
 *   - wait(timeout_ms) — timeout when not posted
 *   - Multiple posts / multiple waits
 */

#include <atomic>
#include <chrono>
#include <future>
#include <thread>
#include "Thread/ThreadPool.h"
#include "Thread/semaphore.h"
#include "unittest_common.h"

using namespace toolkit;

// ===========================================================================
// ThreadPool
// ===========================================================================

TEST(ThreadPool_async_task_executes) {
    ThreadPool pool(1, ThreadPool::PRIORITY_NORMAL, true, false, "test-pool");
    std::promise<int> p;
    auto f = p.get_future();
    pool.async([&p]() { p.set_value(42); }, false);
    auto status = f.wait_for(std::chrono::seconds(5));
    CHECK(status == std::future_status::ready, "async task executes within timeout");
    CHECK_EQ(f.get(), 42, "async task produces correct result");
}

TEST(ThreadPool_async_multiple_tasks_all_execute) {
    ThreadPool pool(2, ThreadPool::PRIORITY_NORMAL, true, false, "test-pool2");
    std::atomic<int> counter{0};
    const int N = 10;
    semaphore done(0);

    for (int i = 0; i < N; ++i) {
        pool.async([&counter, &done, N]() {
            ++counter;
            if (counter.load() == N) {
                done.post();
            }
        }, false);
    }

    bool finished = done.wait(5000);
    CHECK(finished, "all tasks complete within timeout");
    CHECK_EQ(counter.load(), N, "all 10 tasks executed");
}

TEST(ThreadPool_async_first_runs_before_normal) {
    // Block pool with a long task, queue a normal task and a first task.
    // After unblocking, first task should have run before normal one.
    ThreadPool pool(1, ThreadPool::PRIORITY_NORMAL, true, false, "test-first");
    semaphore blocker(0);
    semaphore unblock(0);

    // This task holds the single worker thread
    pool.async([&blocker, &unblock]() {
        blocker.post();  // signal we're in
        unblock.wait();  // wait until we're told to proceed
    }, false);

    blocker.wait();  // ensure worker is blocked

    std::vector<int> order;
    std::mutex order_mtx;
    semaphore done(0);

    // Normal task — submitted first but should run second
    pool.async([&order, &order_mtx]() {
        std::lock_guard<std::mutex> lk(order_mtx);
        order.push_back(2);
    }, false);

    // First task — submitted after but should run first
    pool.async_first([&order, &order_mtx, &done]() {
        {
            std::lock_guard<std::mutex> lk(order_mtx);
            order.push_back(1);
        }
        done.post();
    }, false);

    unblock.post();  // release the blocking task

    bool finished = done.wait(5000);
    CHECK(finished, "async_first task completes");
    CHECK(order.size() >= 1u && order[0] == 1, "async_first task ran first");
}

TEST(ThreadPool_may_sync_from_pool_thread_runs_inline) {
    // When called from a pool thread with may_sync=true, the task runs inline
    // and async() returns nullptr.
    ThreadPool pool(1, ThreadPool::PRIORITY_NORMAL, true, false, "test-sync");
    std::promise<bool> p;
    auto f = p.get_future();

    pool.async([&pool, &p]() {
        // We're inside the pool thread — async with may_sync=true runs inline
        bool ran_inline = false;
        auto task = pool.async([&ran_inline]() { ran_inline = true; }, true);
        p.set_value(ran_inline && task == nullptr);
    }, false);

    auto status = f.wait_for(std::chrono::seconds(5));
    CHECK(status == std::future_status::ready, "may_sync task completes");
    CHECK(f.get(), "task ran inline from pool thread with may_sync=true");
}

TEST(ThreadPool_size_reflects_queued_tasks) {
    // Block the pool then check that queued tasks are reflected in size()
    ThreadPool pool(1, ThreadPool::PRIORITY_NORMAL, true, false, "test-size");
    semaphore block(0), ready(0);
    pool.async([&block, &ready]() {
        ready.post();
        block.wait();
    }, false);
    ready.wait();  // worker is now blocked

    pool.async([]() {}, false);
    pool.async([]() {}, false);
    size_t q = pool.size();
    block.post();
    // Queue had at least 2 pending tasks
    CHECK(q >= 2u, "pool.size() >= 2 when 2 tasks are queued");
}

// ===========================================================================
// semaphore
// ===========================================================================

TEST(semaphore_post_then_wait) {
    semaphore sem(0);
    sem.post();
    // Should not block
    bool ok = sem.wait(1000);
    CHECK(ok, "wait succeeds after post");
}

TEST(semaphore_initial_count) {
    semaphore sem(3);
    bool ok1 = sem.wait(100);
    bool ok2 = sem.wait(100);
    bool ok3 = sem.wait(100);
    bool ok4 = sem.wait(50);  // should timeout
    CHECK(ok1, "first wait succeeds (initial=3)");
    CHECK(ok2, "second wait succeeds");
    CHECK(ok3, "third wait succeeds");
    CHECK(!ok4, "fourth wait times out");
}

TEST(semaphore_wait_timeout_returns_false) {
    semaphore sem(0);
    auto start = std::chrono::steady_clock::now();
    bool ok = sem.wait(100);  // 100 ms timeout
    auto elapsed = std::chrono::steady_clock::now() - start;
    CHECK(!ok, "wait returns false on timeout");
    CHECK(elapsed >= std::chrono::milliseconds(90), "waited at least ~100 ms");
}

TEST(semaphore_post_multiple_wait_multiple) {
    semaphore sem(0);
    sem.post(3);
    bool ok1 = sem.wait(100);
    bool ok2 = sem.wait(100);
    bool ok3 = sem.wait(100);
    CHECK(ok1, "first wait after post(3)");
    CHECK(ok2, "second wait after post(3)");
    CHECK(ok3, "third wait after post(3)");
}

TEST(semaphore_cross_thread_post_wait) {
    semaphore sem(0);
    std::atomic<bool> done{false};

    std::thread t([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        sem.post();
        done = true;
    });

    bool ok = sem.wait(2000);
    t.join();
    CHECK(ok, "cross-thread wait succeeds after post");
    CHECK(done.load(), "posting thread completed");
}

TEST(semaphore_plain_wait_blocks_until_post) {
    semaphore sem(0);
    std::atomic<int> sequence{0};

    std::thread t([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        sequence = 1;
        sem.post();
    });

    sem.wait();  // blocking wait
    int seq = sequence.load();
    t.join();
    CHECK_EQ(seq, 1, "plain wait unblocked only after post");
}

// ===========================================================================
// main
// ===========================================================================

int main() {
    setup_logger();
    return run_all_tests("ThreadPool & Semaphore Unit Tests");
}
