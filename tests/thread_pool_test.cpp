#include <gtest/gtest.h>

#include <atomic>

#include "thread_pool.hpp"

TEST(ThreadPoolTest, RunsAllTasks) {
    std::atomic<int> counter{0};
    {
        kv::ThreadPool pool(4);
        for (int i = 0; i < 1000; ++i) {
            pool.submit([&counter] { ++counter; });
        }
    }  // destructor: close the queue, finish all tasks, join workers

    EXPECT_EQ(counter.load(), 1000);
}