#include "server.hpp"
#include "protocol.hpp"
#include "executor.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <cerrno>
#include <cstddef>
#include <utility>
#include <fcntl.h>
#include <thread>
#include <sys/epoll.h>

namespace {
    constexpr int kListenBacklog = 128;
    constexpr std::size_t kRecvBufferSize = 1024;
    constexpr std::size_t kMaxPendingOutput = 1024 * 1024;  // 1 MiB per client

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

        if (setsockopt(fd.get(), SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) == -1) {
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

    // Waits for events once and handles them: accepts new clients,
    // reads from existing ones and flushes their pending output.
    // Client errors close only that client.
    // Returns false on a server-level error or when stopping.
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
                const int fd = events[i].data.fd;
                const std::uint32_t got = events[i].events;

                if(got & EPOLLOUT) {
                    flush(fd);
                }
                if ((got & (EPOLLIN | EPOLLHUP | EPOLLERR)) && connections_.count(fd) > 0) {
                    handle_client(fd);
                }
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
        std::cout << "Client connected: " << ip_text << ":" << ntohs(client.sin_port) << " thread " << std::this_thread::get_id() <<"\n";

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

        connections_.emplace(fd, Connection{std::move(client_fd), {}, {}});
        return true;
    }

    bool Server::set_events(int fd, std::uint32_t events) {
            epoll_event ev{};
            ev.events = events;
            ev.data.fd = fd;

            if(epoll_ctl(epoll_fd_.get(), EPOLL_CTL_MOD, fd, &ev) == -1) {
                perror("epoll_ctl");
                return false;
            }
            return true;
        }

    void Server::handle_client(int fd) {
        char buf[kRecvBufferSize];
        ssize_t n = recv(fd, buf, sizeof(buf), 0);

        

        if (n > 0) {
            Connection& conn = connections_.at(fd);
            conn.in.append(buf, static_cast<std::size_t>(n));
            while (true) {
                std::string body;
                FrameStatus status = extract_frame(conn.in, body);

                if (status == FrameStatus::kIncomplete) {
                    break;
                }

                if (status == FrameStatus::kTooLong) {
                    connections_.erase(fd);
                    return;
                }

                auto cmd = parse_command(body);
                conn.out += make_frame(cmd ? execute(*cmd, store_) : "ERROR");
            }


            flush(fd);
            auto it = connections_.find(fd);  // flush may have erased it
            if (it != connections_.end() && it->second.out.size() > kMaxPendingOutput) {
                std::cerr << "client is too slow, closing\n";
                connections_.erase(it);
            }
            return;
        }

        if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
            return;  // nothing to read now, epoll will remind us
        }

        connections_.erase(fd);  // disconnected (0) or real error
    }

    void Server::flush(int fd) {
        std::string& out = connections_.at(fd).out;

        while(!out.empty()) {
            const ssize_t n = send(fd, out.data(), out.size(), MSG_NOSIGNAL);

            if (n > 0) {
                out.erase(0, n);
                continue;
            }
            if (errno == EINTR) {continue;}
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                set_events(fd, EPOLLIN | EPOLLOUT);
                return;
            }
            perror("send");
            connections_.erase(fd);
            return;
        }
        set_events(fd, EPOLLIN);
    }

     void Server::request_stop() {
            stopping_ = true;
            ::shutdown(listen_fd_.get(), SHUT_RD);
        }

        bool Server::stop_requested() const {
            return stopping_;
        }

        void Server::stop() {
            connections_.clear();
        }

}
