#pragma once
#include <string>
#include <optional>
#include <string_view>
#include <cstdint>

namespace kv {
    
    enum class CommandType {
        kSet,
        kGet,
        kDel,
        kTtl
    };
    
    enum class FrameStatus {
        kIncomplete,
        kReady,
        kTooLong
    };
    
    struct Command {
        CommandType type;
        std::string key;
        std::string value;
        std::optional<int> ttl_seconds;
    };

    std::optional<Command> parse_command(std::string_view body);

    constexpr std::uint32_t kMaxBodySize = 64 * 1024;

    FrameStatus extract_frame(std::string& in, std::string& body);
    std::string make_frame(std::string_view body);
} // namespace kv

    

