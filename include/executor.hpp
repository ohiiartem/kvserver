#pragma once
#include <string>

#include "protocol.hpp"
#include "sharded_map.hpp"

namespace kv {
    std::string execute(const Command& command, ShardedMap& store);
}