#include "server.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>

namespace {
    constexpr int kListenBacklog = 128;
    constexpr std::size_t kRecvBufferSize = 1024;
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

    bool Server::server_one() {
        sockaddr_in client {};
        socklen_t len = sizeof(client);

        int client_fd = accept(listen_fd_, reinterpret_cast<sockaddr*>(&client), &len);
        if (client_fd == -1) {
            perror("accept");
            return false;
        }

        char dst [INET_ADDRSTRLEN];
        if (inet_ntop(AF_INET, &client.sin_addr, dst, INET_ADDRSTRLEN) == nullptr) {
            perror("inet_ntop");
        }
        std::cout << "Client connected: " << dst << ":" << ntohs(client.sin_port) << "\n";

        char buf_recv [kRecvBufferSize];
        ssize_t received = recv(client_fd, buf_recv, kRecvBufferSize, 0);
        if (received == -1) {
            perror("recv");
            close(client_fd);
            return false;
        } else if (received == 0) {
            close(client_fd);
            return true;
        } else {
            if (send(client_fd, buf_recv, static_cast<std::size_t>(received), MSG_NOSIGNAL) == -1) {
                perror("send");
                close(client_fd);
                return false;
            } else {
                close(client_fd);
                return true;
            }
        }


        return true;
    }
}

