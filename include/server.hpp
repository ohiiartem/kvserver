#pragma once
#include <cstdint>
#include <atomic>
#include "file_descriptor.hpp"
#include <unordered_map>
#include <string>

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

    void stop();

private:
    std::uint16_t port_;

    FileDescriptor listen_fd_;
    FileDescriptor epoll_fd_;
    
    struct Connection {
        FileDescriptor fd;
        std::string out;
        std::string in;
    };

    std::unordered_map<int, Connection> connections_;

    std::atomic<bool> stopping_{false};

    bool accept_client();
    void handle_client(int fd);
    void flush(int fd);
    bool set_events(int fd, std::uint32_t events);
};
} // namespace kv