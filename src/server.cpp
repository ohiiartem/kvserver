#include "server.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <cerrno>
#include <cstddef>

namespace {
    constexpr int kListenBacklog = 128;
    constexpr std::size_t kRecvBufferSize = 1024;

    bool send_all(int fd, const char* data, std::size_t len) {
        std::size_t sent = 0;
        while (sent < len) {
            ssize_t n = send(fd, data+sent, len-sent, MSG_NOSIGNAL);
            if (n == -1) {
                if (errno == EINTR) {continue;}
                perror("send");
                return false;
            }
            if (n == 0) {
                std::cerr << "send returned 0\n";
                return false;
            }
            sent += static_cast<std::size_t>(n);
        }
        return true;
    }
}

namespace kv {
    Server::~Server() {
        if (listen_fd_ >= 0) {
            close(listen_fd_);
            listen_fd_ = -1;
        }
    }

    bool Server::start() {
        if (listen_fd_ != -1) {
            return false;
        }

        listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (listen_fd_ == -1) {
            perror("socket");
            return false;
        }

        int optval = 1;

        if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) == -1) {
            perror("setsockopt");
            close(listen_fd_);
            listen_fd_ = -1;
            return false;
        }

        sockaddr_in addr {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port_);
        if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1) {
            std::cerr << "Invalid address\n";
            close(listen_fd_);
            listen_fd_ = -1;
            return false;
        }

        if (bind(listen_fd_, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == -1) {
            perror("bind");
            close(listen_fd_);
            listen_fd_ = -1;
            return false;
        }

        if (listen(listen_fd_, kListenBacklog) == -1) {
            perror("listen");
            close(listen_fd_);
            listen_fd_ = -1;
            return false;
        }

        return true;
    }

// Accepts one client and serves it until the client disconnects.
// Returns true if the server is still healthy, including the case when
// the client failed (reset, broken pipe): that is the client's problem.
// Returns false only on a server-level error (accept failed): the caller
// should stop.

    bool Server::serve_one() {
        if (listen_fd_ == -1) {
            std::cerr << "serve_one: server is not started\n";
            return false;
        }
        sockaddr_in client {};
        socklen_t len = sizeof(client);

        int client_fd = -1;
        while (true) {
            len = sizeof(client);
            client_fd = accept(listen_fd_, reinterpret_cast<sockaddr*>(&client), &len);
            if (client_fd != -1) {break;}
            if (errno == EINTR || errno == ECONNABORTED) {continue;}
            perror("accept");
            return false;
        }

        char dst[INET_ADDRSTRLEN];
        const char* ip_text = "?";
        if (inet_ntop(AF_INET, &client.sin_addr, dst, INET_ADDRSTRLEN) == nullptr) {
            perror("inet_ntop");
        } else {
            ip_text = dst;
        }
        std::cout << "Client connected: " << ip_text << ":" << ntohs(client.sin_port) << "\n";

        char buf_recv[kRecvBufferSize];
        while (true) {
            ssize_t received = recv(client_fd, buf_recv, kRecvBufferSize, 0);
            if (received == -1) {
                if (errno == EINTR) {continue;}
                perror("recv");
                break;
            }
            if (received == 0) {
                break;
            }
            if (!send_all(client_fd, buf_recv, static_cast<std::size_t>(received))) {
                break;
            }
        }
        close(client_fd);
        return true;
    }
}
