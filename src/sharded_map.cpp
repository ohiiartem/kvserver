#include "sharded_map.hpp"

namespace kv {

    ShardedMap::Shard& ShardedMap::shard_for(const std::string& key) {
        const std::size_t shard_num = std::hash<std::string>{}(key) % shards_.size();
        return shards_[shard_num]; 
    }

    void ShardedMap::set(const std::string& key, const std::string& value) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        shard.items[key] = value;
    }
   std::optional<std::string> ShardedMap::get(const std::string& key) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        auto it = shard.items.find(key);
        if (it == shard.items.end()) {
            return std::nullopt;
        }
        return it->second;
    }
    bool ShardedMap::erase(const std::string& key) {
        Shard& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mutex);
        auto it = shard.items.find(key);
        if (it == shard.items.end()) {
            return false;
        }
        shard.items.erase(it);
        return true;
    }

}