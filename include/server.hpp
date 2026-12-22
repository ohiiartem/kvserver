#pragma once
#include <cstdint>
#include <atomic>
#include "file_descriptor.hpp"
#include "thread_pool.hpp"

namespace kv {

class Server {
public:
    explicit Server(std::uint16_t port) : port_(port) {}

    // non-copyable and non-movable: owns a socket
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    [[nodiscard]] bool start();
    [[nodiscard]] bool serve_one();

    void request_stop();
    bool stop_requested() const;

private:
    std::uint16_t port_;
    FileDescriptor listen_fd_;
    ThreadPool pool_{4};   // 4 worker threads
    std::atomic<bool> stopping_{false};
};
} // namespace kv