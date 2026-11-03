#pragma once
#include <cstdint>

namespace kv {

class Server {
public:
    explicit Server(std::uint16_t port) : port_(port) {}

    ~Server();

    // non-copyable and non-movable: owns a socket
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    [[nodiscard]] bool start();
    [[nodiscard]] bool server_one();

private:
    std::uint16_t port_;
    int listen_fd_ = -1;
};
} // namespace kv