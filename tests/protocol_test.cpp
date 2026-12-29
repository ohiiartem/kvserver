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

// --- framing ---

TEST(FrameTest, MakeFrameAddsLength) {
    // 4 length bytes (value 2) followed by "OK"
    EXPECT_EQ(kv::make_frame("OK"), std::string("\0\0\0\2OK", 6));
}

TEST(FrameTest, WaitsForSplitMessage) {
    const std::string message = kv::make_frame("GET a");
    std::string in;
    std::string body;

    in += message.substr(0, 2);    // half of the length
    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kIncomplete);

    in += message.substr(2, 5);    // rest of the length, part of the body
    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kIncomplete);

    in += message.substr(7);       // the rest
    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kReady);
    EXPECT_EQ(body, "GET a");
    EXPECT_TRUE(in.empty());
}

TEST(FrameTest, ExtractsTwoGluedMessages) {
    std::string in = kv::make_frame("GET a") + kv::make_frame("GET b");
    std::string body;

    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kReady);
    EXPECT_EQ(body, "GET a");
    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kReady);
    EXPECT_EQ(body, "GET b");
    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kIncomplete);
}

TEST(FrameTest, RejectsTooLongMessage) {
    std::string in = kv::make_frame(std::string(kv::kMaxBodySize + 1, 'x'));
    std::string body;

    EXPECT_EQ(kv::extract_frame(in, body), kv::FrameStatus::kTooLong);
}