#pragma once
#include <string>
#include <optional>
#include <string_view>

namespace kv {
    enum class CommandType {
        kSet,
        kGet,
        kDel,
        kTtl
    };

    struct Command {
        CommandType type;
        std::string key;
        std::string value;
        std::optional<int> ttl_seconds;
    };

    std::optional<Command> parse_command(std::string_view body);
} // namespace kv

    

