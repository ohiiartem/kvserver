#include <gtest/gtest.h>

#include <string>
#include <thread>
#include <vector>

#include "sharded_map.hpp"

TEST(ShardedMapTest, SetThenGet) {
    kv::ShardedMap map;
    map.set("name", "Artem");

    EXPECT_EQ(map.get("name").value(), "Artem");
}

TEST(ShardedMapTest, MissingKeyReturnsNothing) {
    kv::ShardedMap map;

    EXPECT_FALSE(map.get("name").has_value());
}

TEST(ShardedMapTest, SetOverwritesValue) {
    kv::ShardedMap map;
    map.set("name", "Artem");
    map.set("name", "Bob");

    EXPECT_EQ(map.get("name").value(), "Bob");
}

TEST(ShardedMapTest, EraseRemovesKey) {
    kv::ShardedMap map;
    map.set("name", "Artem");

    EXPECT_TRUE(map.erase("name"));
    EXPECT_FALSE(map.get("name").has_value());
    EXPECT_FALSE(map.erase("name"));
}

TEST(ShardedMapTest, ConcurrentSetsKeepAllKeys) {
    kv::ShardedMap map;
    std::vector<std::thread> threads;

    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&map, t] {
            for (int i = 0; i < 1000; ++i) {
                map.set(std::to_string(t) + ":" + std::to_string(i), "x");
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    for (int t = 0; t < 4; ++t) {
        for (int i = 0; i < 1000; ++i) {
            EXPECT_TRUE(map.get(std::to_string(t) + ":" + std::to_string(i)).has_value());
        }
    }
}