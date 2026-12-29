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
                    words.push_back(text.substr(start, space));
                }
                
            }
        }
    } //namespace
} //namespace kv