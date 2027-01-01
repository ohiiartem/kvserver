#pragma once
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <array>
#include <optional>
#include <string>
#include <functional>
#include <utility>

namespace kv {

    class ShardedMap {
        public:
        void set(const std::string& key, const std::string& value, std::optional<int> ttl_seconds = std::nullopt);
        std::optional<std::string> get(const std::string& key);

        bool erase (const std::string& key);
        std::optional<long long> ttl(const std::string& key);

        private:

        using Clock = std::chrono::steady_clock;

        struct Entry {
            std::string value;
            std::optional<Clock::time_point> expires_at;
        };
        
        struct Shard {
            std::mutex mutex;
            std::unordered_map<std::string, Entry> items;
        };

        Shard& shard_for(const std::string& key);
        static Entry* find_alive(Shard& shard, const std::string& key);

        std::array<Shard, 16> shards_;

    };
}