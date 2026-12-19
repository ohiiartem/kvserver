#include <gtest/gtest.h>

#include <chrono>
#include <thread>
#include <optional>

#include "task_queue.hpp"

TEST(TaskQueueTest, KeepsOrder) {
    kv::TaskQueue<int> queue;
    queue.push(1);
    queue.push(2);
    queue.push(3);

    EXPECT_EQ(queue.pop(), 1);
    EXPECT_EQ(queue.pop(), 2);
    EXPECT_EQ(queue.pop(), 3);
}

TEST(TaskQueueTest, PopWaitsForPush) {
    kv::TaskQueue<int> queue;
    int result = 0;

    // The consumer starts first and must block: the queue is empty.
    std::thread consumer([&] { result = queue.pop().value(); });

    // Give the consumer time to reach wait().
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(result, 0);  // still nothing: pop() has not returned

    queue.push(42);
    consumer.join();       // after join it is safe to read result

    EXPECT_EQ(result, 42);
}

TEST(TaskQueueTest, ProducerConsumer) {
    kv::TaskQueue<int> queue;
    const int count = 1000;

    std::thread producer([&] {
        for (int i = 1; i <= count; ++i) {
            queue.push(i);
        }
    });

    long long sum = 0;
    for (int i = 0; i < count; ++i) {
        sum += queue.pop().value();
    }
    producer.join();

    EXPECT_EQ(sum, 500500);  // 1 + 2 + ... + 1000
}

TEST(TaskQueueTest, CloseWakesWaitingPop) {
    kv::TaskQueue<int> queue;
    std::optional<int> result = 1;

    std::thread consumer([&] { result = queue.pop(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    queue.close();
    consumer.join();

    EXPECT_FALSE(result.has_value());
}

TEST(TaskQueueTest, DrainsAfterClose) {
    kv::TaskQueue<int> queue;
    queue.push(10);
    queue.push(20);
    queue.close();

    // Closing must not drop what is already queued.
    EXPECT_EQ(queue.pop(), 10);
    EXPECT_EQ(queue.pop(), 20);

    // Now it is closed AND empty: pop() returns an empty box.
    EXPECT_FALSE(queue.pop().has_value());
}