#include "protocol.hpp"

#include <vector>
#include <charconv>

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
} //namespace kv