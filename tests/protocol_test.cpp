#include <gtest/gtest.h>

#include "protocol.hpp"

// --- valid commands ---

TEST(ProtocolTest, ParsesGet) {
    const auto command = kv::parse_command("GET a");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->type, kv::CommandType::kGet);
    EXPECT_EQ(command->key, "a");
}

TEST(ProtocolTest, ParsesDelAndTtl) {
    const auto del = kv::parse_command("DEL a");
    ASSERT_TRUE(del.has_value());
    EXPECT_EQ(del->type, kv::CommandType::kDel);

    const auto ttl = kv::parse_command("TTL a");
    ASSERT_TRUE(ttl.has_value());
    EXPECT_EQ(ttl->type, kv::CommandType::kTtl);
}

TEST(ProtocolTest, ParsesSet) {
    const auto command = kv::parse_command("SET a 5");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->type, kv::CommandType::kSet);
    EXPECT_EQ(command->key, "a");
    EXPECT_EQ(command->value, "5");
    EXPECT_FALSE(command->ttl_seconds.has_value());
}

TEST(ProtocolTest, ParsesSetWithTtl) {
    const auto command = kv::parse_command("SET a 5 10");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->value, "5");
    EXPECT_EQ(command->ttl_seconds, 10);
}

// --- invalid commands ---

TEST(ProtocolTest, RejectsUnknownCommand) {
    EXPECT_FALSE(kv::parse_command("HELLO a").has_value());
    EXPECT_FALSE(kv::parse_command("get a").has_value());
}

TEST(ProtocolTest, RejectsWrongWordCount) {
    EXPECT_FALSE(kv::parse_command("GET").has_value());
    EXPECT_FALSE(kv::parse_command("GET a b").has_value());
    EXPECT_FALSE(kv::parse_command("SET a").has_value());
    EXPECT_FALSE(kv::parse_command("SET a 5 10 x").has_value());
}

TEST(ProtocolTest, RejectsBadTtl) {
    EXPECT_FALSE(kv::parse_command("SET a 5 abc").has_value());
    EXPECT_FALSE(kv::parse_command("SET a 5 10abc").has_value());
    EXPECT_FALSE(kv::parse_command("SET a 5 0").has_value());
    EXPECT_FALSE(kv::parse_command("SET a 5 -5").has_value());
    EXPECT_FALSE(kv::parse_command("SET a 5 99999999999").has_value());
}

TEST(ProtocolTest, RejectsExtraSpaces) {
    EXPECT_FALSE(kv::parse_command("").has_value());
    EXPECT_FALSE(kv::parse_command(" GET a").has_value());
    EXPECT_FALSE(kv::parse_command("GET a ").has_value());
    EXPECT_FALSE(kv::parse_command("GET  a").has_value());
}