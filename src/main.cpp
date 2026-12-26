#include <iostream>
#include <csignal>
#include "core.hpp"
#include "server.hpp"

namespace {
    constexpr std::uint16_t kPort = 8080;

    kv::Server* g_server = nullptr;
    void on_sigint(int) {
        g_server->request_stop(); 
    }
}

int main() {

    kv::Server server(kPort);

    std::cout << "kvserver, version: " << version() << '\n';

    if (!server.start()) {
        std::cerr << "start: false\n";
        return 1;
    }

    g_server = &server;
    std::signal(SIGINT, on_sigint);

    std::cout << "listening on 127.0.0.1:" << kPort << "\n";
     while (server.serve_one()) {}

    if (server.stop_requested()) {
        std::cout << "stopping\n";
        server.stop(); 
        return 0;
    }
    std::cerr << "serve_one: false\n";
    server.request_stop();
    server.stop();
    return 1;
}