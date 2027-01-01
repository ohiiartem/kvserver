#include "protocol.hpp"

#include <vector>
#include <charconv>
#include <cstring>
#include <arpa/inet.h>

namespace kv {
    namespace {
        std::vector<std::string_view> split(std::string_view text) {
            std::vector<std::string_view> words;
            std::size_t start = 0;
            while (true) {
                const std::size_t space = text.find(' ', start);

                if (space == std::string_view::npos) {
                    words.push_back(text.substr(start));
                    return words;
                }

                words.push_back(text.substr(start, space - start));
                start = space + 1;
            }
        }

        std::optional<CommandType> parse_type(std::string_view word) {
            if (word == "SET") {
                return CommandType::kSet;
            }
            if (word == "GET") {
                return CommandType::kGet;
            }
            if (word == "DEL") {
                return CommandType::kDel;
            }
            if (word == "TTL") {
                return CommandType::kTtl;
            }
            return std::nullopt;
        }

        std::optional<int> parse_ttl(std::string_view word) {
            int seconds = 0;
            const char* end = word.data() + word.size();
            const auto result = std::from_chars(word.data(), end, seconds);

            if (result.ec != std::errc{}) {
                return std::nullopt;
            }

            if (result.ptr != end) {
                return std:: nullopt;
            }

            if (seconds <= 0) {
                return std::nullopt;
            }
            
            return seconds;
        }

    } //namespace

    std::optional<Command> parse_command(std::string_view body) {
        const auto words = split(body);

        for (const auto word : words) {
            if (word.empty()) {
                return std::nullopt;
            }
        }
        const auto type = parse_type(words[0]);
        if (!type) {
            return std::nullopt;
        }

        if (*type == CommandType::kSet) {
            if (words.size() < 3 || words.size() > 4 ) {
                return std::nullopt;
            }
        } else if (words.size() != 2) {
            return std::nullopt;
        }

        Command command;
        command.type = *type;
        command.key = std::string(words[1]);

        if (*type == CommandType::kSet) {
            command.value = words[2];
        }

        if (words.size() == 4) {
            const auto ttl = parse_ttl(words[3]);
            if (!ttl) {
                return std::nullopt;
            }
            command.ttl_seconds = ttl;
        }
        
        return command;
    }
    
    std::string make_frame(std::string_view body) {
        const std::uint32_t length = htonl(static_cast<std::uint32_t>(body.size()));
        std::string frame(reinterpret_cast<const char*>(&length), sizeof(length));
        frame.append(body);
        return frame;
    }

    FrameStatus extract_frame(std::string& in, std::string& body) {
        if (in.size() < 4) {
            return FrameStatus::kIncomplete;
        }

        std::uint32_t network_length = 0;
        std::memcpy(&network_length, in.data(), sizeof(network_length));
        const std::uint32_t length = ntohl(network_length);

        if (length > kMaxBodySize) {
            return FrameStatus::kTooLong;
        }

        if(in.size() < length + 4) {
            return FrameStatus::kIncomplete;
        }

        body = in.substr(4, length);
        in.erase(0, 4+length);
        return FrameStatus::kReady;
    }
} //namespace kv