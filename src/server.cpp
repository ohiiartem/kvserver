#include "server.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>

namespace {
    constexpr int kListenBacklog = 128;
}

namespace kv {
    Server::~Server() {
        if (listen_fd_ >=0) {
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
}

