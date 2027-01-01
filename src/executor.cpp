#include "executor.hpp"

namespace kv {

    std::string execute(const Command& command, ShardedMap& store) {
        switch (command.type) {
            case CommandType::kSet:
                store.set(command.key, command.value, command.ttl_seconds);
                return "OK";
            case CommandType::kGet: {
                const auto value = store.get(command.key);
                return value ? *value : "NOT_FOUND";
            }
            case CommandType::kDel:
                return store.erase(command.key) ? "OK" : "NOT_FOUND";
            case CommandType::kTtl: {
                const auto left = store.ttl(command.key);
                return left ? std::to_string(*left) : "NOT_FOUND";
            }
        }
        return "ERROR";
    }
}