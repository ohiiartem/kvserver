#pragma once
#include <cstdint>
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

private:
    std::uint16_t port_;
    FileDescriptor listen_fd_;
    ThreadPool pool_{4};   // 4 worker threads
};
} // namespace kv