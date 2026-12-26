#include "server.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <cerrno>
#include <cstddef>
#include <utility>
#include <memory>
#include <fcntl.h>
#include <sys/epoll.h>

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

    bool set_nonblocking (int fd) {
        int flags = fcntl(fd, F_GETFL, 0);
        if (flags == -1) {
            perror("fcntl");
            return false;
        }
        if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
            perror("fcntl");
            return false;
        }
        return true;
    }

    void serve_client(int fd) {
        char buf_recv[kRecvBufferSize];
        while (true) {
            ssize_t received = recv(fd, buf_recv, kRecvBufferSize, 0);
            if (received == -1) {
                if (errno == EINTR) {continue;}
                perror("recv");
                break;
            }
            if (received == 0) {
                break;
            }
            if (!send_all(fd, buf_recv, static_cast<std::size_t>(received))) {
                break;
            }
        }
    }
}


namespace kv {

    bool Server::start() {
        if (listen_fd_.valid()) {
            return false;
        }

        FileDescriptor fd(socket(AF_INET, SOCK_STREAM, 0));
        if (!fd.valid()) {
            perror("socket");
            return false;
        }

        int optval = 1;

        if (setsockopt(fd.get(), SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) == -1) {
            perror("setsockopt");
            return false;
        }

        sockaddr_in addr {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port_);
        if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1) {
            std::cerr << "Invalid address\n";
            return false;
        }

        if (bind(fd.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == -1) {
            perror("bind");
            return false;
        }

        if (listen(fd.get(), kListenBacklog) == -1) {
            perror("listen");
            return false;
        }

        if (!set_nonblocking(fd.get())) {
            return false;
        }

        
        FileDescriptor ep(epoll_create1(0));
        if (!ep.valid()) {
            perror("epoll_create1");
            return false;
        }

        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data.fd = fd.get();

        if (epoll_ctl(ep.get(), EPOLL_CTL_ADD, fd.get(), &ev) == -1) {
            perror("epoll_ctl");
            return false;
        }

        listen_fd_ = std::move(fd);
        epoll_fd_ = std::move(ep);
        return true;
    }

// Accepts one client and hands it off to the thread pool.
// The connection is served by the first free worker.
// Returns true if a client was accepted. Client errors (reset, broken pipe)
// happen inside a worker thread and do not affect the return value.
// Returns false on a server-level error (server not started, accept failed):
// the caller should stop.

    bool Server::serve_one() {
        if (!listen_fd_.valid()) {
            std::cerr << "serve_one: server is not started\n";
            return false;
        }

        epoll_event events[64];
        int ready = epoll_wait(epoll_fd_.get(), events, 64, -1);
        if(ready == -1) {
            if (errno == EINTR) {
                return true;
            }
            perror("epoll_wait");
            return false;
        }

        for (int i =0; i < ready; i++) {
            if (events[i].data.fd == listen_fd_.get()) {
                if (!accept_client()) {
                    return false;
                }
            } else {
                handle_client(events[i].data.fd);
            }
        }
        return true;
    }

    bool Server::accept_client() {
        sockaddr_in client {};
        socklen_t len = sizeof(client);

        int raw_fd = -1;
        while (true) {
            len = sizeof(client);
            raw_fd = accept(listen_fd_.get(), reinterpret_cast<sockaddr*>(&client), &len);
            if (raw_fd != -1) {break;}
            if (errno == EINTR || errno == ECONNABORTED) {continue;}
            if (errno == EAGAIN || errno == EWOULDBLOCK) {return true;}
            if (stopping_) { return false; }
            perror("accept");
            return false;
        }

        FileDescriptor client_fd(raw_fd);
        char dst[INET_ADDRSTRLEN];
        const char* ip_text = "?";
        if (inet_ntop(AF_INET, &client.sin_addr, dst, INET_ADDRSTRLEN) == nullptr) {
            perror("inet_ntop");
        } else {
            ip_text = dst;
        }
        std::cout << "Client connected: " << ip_text << ":" << ntohs(client.sin_port) << "\n";

        const int fd = client_fd.get();

        if (!set_nonblocking(fd)) {
            return true;
        }

        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data.fd = fd;

        if(epoll_ctl(epoll_fd_.get(), EPOLL_CTL_ADD, fd, &ev) == -1) {
            perror("epoll_ctl");
            return true;
        }

        connections_.emplace(fd, std::move(client_fd));
        return true;
    }

    void Server::handle_client(int fd) {
        char buf[kRecvBufferSize];
        ssize_t n = recv(fd, buf, sizeof(buf), 0);

        if (n > 0) {
            if (!send_all(fd, buf, static_cast<std::size_t>(n))) {
                connections_.erase(fd);
            }
            return;
        }

        if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
            return;  // nothing to read now, epoll will remind us
        }

        connections_.erase(fd);  // disconnected (0) or real error
    }

     void Server::request_stop() {
            stopping_ = true;
            ::shutdown(listen_fd_.get(), SHUT_RD);
        }

        bool Server::stop_requested() const {
            return stopping_;
        }

        bool Server::add_client(int fd) {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            if (stopping_) {
                return false;
            }
            clients_.insert(fd);
            return true;
        }

        void Server::remove_client(int fd) {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            clients_.erase(fd);
        }

        void Server::stop() {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            for (int fd : clients_) {
                ::shutdown(fd, SHUT_RD);
            }
        }

}
