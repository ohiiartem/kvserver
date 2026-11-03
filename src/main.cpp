#include <iostream>
#include "core.hpp"
#include "server.hpp"

namespace {
    constexpr std::uint16_t kPort = 8080;
}

int main() {

    kv::Server server(kPort);

    if (!server.start()) {
        std::cerr << "start: false\n";
        return 1;
    }

    std::cout << "listening on 127.0.0.1:" << kPort << "\n";
    if (!server.server_one()) {
        std::cerr << "server_one: false\n";
        return 1;
    }

    std::cout << "kvserver started, version: " << version() << '\n';
    return 0;
}