#pragma once
#include <unordered_map>
#include <mutex>
#include <array>
#include <optional>
#include <string>
#include <functional>

namespace kv {

    class ShardedMap {
        public:
        void set(const std::string& key, const std::string& value);
        std::optional<std::string> get(const std::string& key);
        bool erase (const std::string& key);

        private:
        struct Shard {
            std::mutex mutex;
            std::unordered_map<std::string, std::string> items;
        };
        Shard& shard_for(const std::string& key);
        std::array<Shard, 16> shards_;

    };
}