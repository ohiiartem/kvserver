#include "sharded_map.hpp"

namespace kv {

    ShardedMap::Shard& ShardedMap::shard_for(const std::string& key) {
        const std::size_t shard_num = std::hash<std::string>{}(key) % shards_.size();
        return shards_[shard_num]; 
    }
}