#include "sharded_map.hpp"

namespace kv {

    ShardedMap::Shard& ShardedMap::shard_for(const std::string& key) {
        const std::size_t shard_num = std::hash<std::string>{}(key) % shards_.size();
        return shards_[shard_num];
    }

    ShardedMap::Entry* ShardedMap::find_alive(Shard& shard, const std::string& key) {
        auto it = shard.items.find(key);
        if (it == shard.items.end()) {
            return nullptr;
        }
        const auto& expires_at = it->second.expires_at;
        if (expires_at && Clock::now() >= *expires_at) {
            shard.items.erase(it);
            return nullptr;
        }
        return &it->second;
    }

    void ShardedMap::set(const std::string& key, const std::string& value,
                         std::optional<int> ttl_seconds) {
        Entry entry{value, std::nullopt};
        if (ttl_seconds) {
            entry.expires_at = Clock::now() + std::chrono::seconds(*ttl_seconds);
        }

        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        shard.items[key] = std::move(entry);
    }

    std::optional<std::string> ShardedMap::get(const std::string& key) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        const Entry* entry = find_alive(shard, key);
        if (entry == nullptr) {
            return std::nullopt;
        }
        return entry->value;
    }

    bool ShardedMap::erase(const std::string& key) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        if (find_alive(shard, key) == nullptr) {
            return false;
        }
        shard.items.erase(key);
        return true;
    }

    std::optional<long long> ShardedMap::ttl(const std::string& key) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        const Entry* entry = find_alive(shard, key);
        if (entry == nullptr) {
            return std::nullopt;
        }
        if (!entry->expires_at) {
            return -1;
        }
        const auto left = *entry->expires_at - Clock::now();
        // round up: 0.5 s left is reported as 1, not 0
        return std::chrono::ceil<std::chrono::seconds>(left).count();
    }

}