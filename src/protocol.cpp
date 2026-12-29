#include "protocol.hpp"

#include <vector>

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
    } //namespace
} //namespace kv