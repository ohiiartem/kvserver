#include <iostream>
#include <csignal>
#include <memory>
#include <vector>
#include <utility>
#include <algorithm>
#include <atomic>
#include <functional>
#include <thread>
#include "core.hpp"
#include "server.hpp"
#include "sharded_map.hpp"

namespace {
    constexpr std::uint16_t kPort = 8080;

    kv::ShardedMap g_store;
    std::vector<std::unique_ptr<kv::Server>> g_servers;
    std::atomic<bool> g_failed{false};
    void stop_all() {
        for (auto& server : g_servers) {
            server->request_stop();
        }
    }
    void on_sigint(int) {
        stop_all();
    }

    bool start_servers(unsigned n) {
        for (unsigned i = 0; i < n; ++i) {
            auto server = std::make_unique<kv::Server>(kPort, g_store);
            if (!server->start()) {return false;}
            g_servers.push_back(std::move(server));
        }
        return true;
    }

    void run_server(kv::Server& server) {
        while (server.serve_one()) {}

        if (!server.stop_requested()) {
            std::cerr << "serve_one: false\n";
            g_failed = true;
            stop_all();
        }
    }
}

int main() {
    std::cout << "kvserver, version: " << version() << '\n';

    // how many threads: one per CPU core, at least 1
    const unsigned n = std::max(1u, std::thread::hardware_concurrency());

    if (!start_servers(n)) {
        std::cerr << "start: false\n";
        return 1;
    }
    std::signal(SIGINT, on_sigint);
    std::cout << "listening on 127.0.0.1:8080, threads: " << n << "\n";

    std::vector<std::thread> threads;

    for (auto& server : g_servers) {
        threads.emplace_back(run_server, std::ref(*server));
    }

    for (auto& thread : threads) {
        thread.join();
    }

    for (auto& server : g_servers) {
        server->stop();
    }

    if (g_failed) {
        return 1;
    }
    std::cout << "stopping\n";
    return 0;
}