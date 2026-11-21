#include <iostream>
#include "core.hpp"
#include "server.hpp"

namespace {
    constexpr std::uint16_t kPort = 8080;
}

int main() {

    kv::Server server(kPort);

    std::cout << "kvserver, version: " << version() << '\n';

    if (!server.start()) {
        std::cerr << "start: false\n";
        return 1;
    }

    std::cout << "listening on 127.0.0.1:" << kPort << "\n";
    if (!server.serve_one()) {
        std::cerr << "serve_one: false\n";
        return 1;
    }

    return 0;
}