# kvserver

A TCP server in C++17 for Linux, built step by step towards a multithreaded Redis-like key-value store. Work in progress: for now it is an echo server.

## Features
- TCP echo server on `127.0.0.1:8080`
- Fixed pool of 4 worker threads fed by a blocking task queue
- Thread-safe hash map split into 16 shards (not connected to the server yet)
- Graceful shutdown on `SIGINT`
- Handles partial sends and `EINTR`
- Move-only RAII wrapper for file descriptors
- Unit tests with GoogleTest, CI with GitHub Actions

## Requirements
- Linux
- C++17 compiler
- CMake 3.16 or newer
- Internet access on the first configure (GoogleTest is downloaded by CMake)

## Build and test
```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

ThreadSanitizer build:
```
cmake -S . -B build-tsan -DKV_ENABLE_TSAN=ON
cmake --build build-tsan
ctest --test-dir build-tsan
```

## Run
Start the server:
```
./build/kvserver
```
In another terminal:
```
nc 127.0.0.1 8080
```
Everything you type is echoed back. Press `Ctrl+C` in the server terminal to stop it.

## Known limitations
- A connected client occupies a worker for the whole session, so only 4 clients are served at once
- A worker blocked in `send` to a slow client is not woken on shutdown
- No key-value commands yet

## Roadmap
- [x] Sockets: echo server, thread-per-client
- [x] Concurrency: thread pool, sharded hash table, graceful shutdown
- [ ] epoll event loop
- [ ] Protocol: `SET`, `GET`, `DEL`, `TTL`
- [ ] Tests and benchmarks
- [ ] Docker, systemd
