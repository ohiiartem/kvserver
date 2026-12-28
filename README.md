# kvserver

A multithreaded TCP server in C++17 for Linux, built step by step towards a Redis-like key-value store. Work in progress: for now it is an echo server.

## Architecture
```mermaid
flowchart LR
    C["Clients"] -->|TCP 8080| K["Linux kernel<br/>SO_REUSEPORT"]
    K --> T1["Thread 1<br/>epoll + connections"]
    K --> T2["Thread 2<br/>epoll + connections"]
    K --> TN["Thread N<br/>epoll + connections"]
    S["ShardedMap<br/>16 shards<br/>not connected yet"]
```
One event loop per hardware thread. Each thread has its own listening socket, epoll instance and clients, so the threads share no connection data and need no locks.

## Shutdown sequence
```mermaid
sequenceDiagram
    participant U as User
    participant H as Signal handler
    participant T as Event loop threads
    participant M as Main thread
    U->>H: Ctrl+C (SIGINT)
    H->>T: set flag, shutdown(listening socket) wakes epoll_wait()
    T-->>M: loops exit, threads are joined
    M->>M: close all client sockets
```

## Design decisions
| Decision | Why |
|---|---|
| `epoll` with non-blocking sockets | One thread serves many clients |
| One server per thread | No shared connection state, no locks between event loops |
| Output buffer per connection | A partial `send` loses no data; the rest goes out on `EPOLLOUT` |
| 1 MiB limit on pending output | A client that does not read cannot exhaust memory |
| Signal handler only sets a flag and calls `shutdown` | Locking a mutex in a handler can deadlock |
| Mutex per shard | Threads wait only when they hit the same shard |
| `get` returns a copy | No references to data outlive the lock |

## Previous architectures
| Tag | Model |
|---|---|
| `v1-thread-per-client` | One thread for each client |
| `v2-thread-pool` | Fixed pool of 4 workers and a blocking task queue |
| `v3-epoll` | One `epoll` event loop per thread |

## Features
- TCP echo server on `127.0.0.1:8080`
- Non-blocking I/O with `epoll`, multi-reactor
- Graceful shutdown on `SIGINT`
- Handles partial sends and `EINTR`
- Move-only RAII wrapper for file descriptors
- Thread-safe hash map split into 16 shards (not connected to the server yet)
- Unit tests with GoogleTest; CI with GitHub Actions, including ThreadSanitizer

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
setarch "$(uname -m)" -R ctest --test-dir build-tsan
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
- No key-value commands yet
- Running out of file descriptors stops the whole server
- `SIGTERM` is not handled
- Address and port are hard-coded
- No automated tests for the server itself

## Roadmap
- [x] Sockets: echo server, thread-per-client
- [x] Concurrency: thread pool, sharded hash table, graceful shutdown
- [x] epoll event loop, multi-reactor
- [ ] Protocol: `SET`, `GET`, `DEL`, `TTL`
- [ ] Tests and benchmarks
- [ ] Docker, systemd
