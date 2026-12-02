# kvserver

A TCP server in C++17 for Linux, built step by step towards a multithreaded
Redis-like key-value store. **Work in progress:** for now it is an echo server.

## Features
- TCP echo server on `127.0.0.1:8080`
- Thread-per-client model
- Handles partial sends and `EINTR`
- Move-only RAII wrapper for file descriptors
- Unit tests with GoogleTest

## Requirements
- Linux
- C++17 compiler
- CMake 3.16 or newer
- Internet access on the first configure (GoogleTest is downloaded by CMake)

## Build and test
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Run
Start the server:
```bash
./build/kvserver
```

In another terminal:
```bash
nc 127.0.0.1 8080
```
Everything you type is echoed back.

## Known limitations
- The number of client threads is not limited
- No graceful shutdown
- No key-value commands yet

## Roadmap
- [x] Sockets: echo server, thread-per-client
- [ ] Concurrency: thread pool, sharded hash table, graceful shutdown
- [ ] epoll event loop
- [ ] Protocol: `SET`, `GET`, `DEL`, `TTL`
- [ ] Tests and benchmarks
- [ ] CI, Docker, systemd
