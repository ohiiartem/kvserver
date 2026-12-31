#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <thread>

#include "executor.hpp"

namespace {
    // parse + execute, the same path the server takes
    std::string run(kv::ShardedMap& store, const std::string& body) {
        const auto command = kv::parse_command(body);
        return command ? kv::execute(*command, store) : "ERROR";
    }
}

TEST(ExecutorTest, SetGetDel) {
    kv::ShardedMap store;

    EXPECT_EQ(run(store, "GET a"), "NOT_FOUND");
    EXPECT_EQ(run(store, "SET a 1"), "OK");
    EXPECT_EQ(run(store, "GET a"), "1");
    EXPECT_EQ(run(store, "DEL a"), "OK");
    EXPECT_EQ(run(store, "DEL a"), "NOT_FOUND");
}

TEST(ExecutorTest, ReportsTtl) {
    kv::ShardedMap store;

    EXPECT_EQ(run(store, "TTL a"), "NOT_FOUND");
    run(store, "SET a 1");
    EXPECT_EQ(run(store, "TTL a"), "-1");
    run(store, "SET a 1 100");
    EXPECT_EQ(run(store, "TTL a"), "100");
}

TEST(ExecutorTest, KeyExpires) {
    kv::ShardedMap store;
    run(store, "SET a 1 1");

    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    EXPECT_EQ(run(store, "GET a"), "NOT_FOUND");
    EXPECT_EQ(run(store, "DEL a"), "NOT_FOUND");
}