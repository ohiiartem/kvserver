# kvserver

A multithreaded in-memory key-value server in C++17 for Linux, inspired by Redis and built step by step from a plain echo server.

## Features
- `SET`, `GET`, `DEL`, `TTL` over a length-prefixed binary protocol
- Keys with an optional time to live
- Non-blocking I/O with `epoll`, one event loop per hardware thread
- Thread-safe store split into 16 shards, shared by all threads
- Handles split and merged messages, partial sends and `EINTR`
- Graceful shutdown on `SIGINT`
- GoogleTest unit tests; CI with GitHub Actions, including ThreadSanitizer

## Architecture
```mermaid
flowchart LR
    C["Clients"] -->|TCP 8080| K["Linux kernel<br/>SO_REUSEPORT"]
    K --> T1["Thread 1<br/>epoll + connections"]
    K --> T2["Thread 2<br/>epoll + connections"]
    K --> TN["Thread N<br/>epoll + connections"]
    T1 --> S["ShardedMap<br/>16 shards, mutex per shard"]
    T2 --> S
    TN --> S
```
Each thread has its own listening socket, epoll instance and clients, so connection data needs no locks. Only the store is shared.

## Request path
```mermaid
flowchart LR
    R["recv"] --> I["input buffer"] --> F["extract_frame"] --> P["parse_command"] --> E["execute"] --> O["output buffer"] --> W["send"]
    E <--> S["ShardedMap"]
```
The parser and the executor know nothing about sockets, so they are tested without a network.

## Protocol
Every message in both directions is a 4-byte big-endian body length followed by the body. The maximum body is 64 KiB; a longer one closes the connection.

| Request | Reply |
|---|---|
| `SET key value` | `OK` |
| `SET key value ttl_seconds` | `OK` |
| `GET key` | the value or `NOT_FOUND` |
| `DEL key` | `OK` or `NOT_FOUND` |
| `TTL key` | seconds left, `-1` if the key never expires, or `NOT_FOUND` |
| anything else | `ERROR` |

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
Start the server (it listens on `127.0.0.1:8080`, press `Ctrl+C` to stop):
```
./build/kvserver
```

A minimal client in Python:
```python
import socket, struct

sock = socket.create_connection(("127.0.0.1", 8080))
reader = sock.makefile("rb")

def send(command):
    body = command.encode()
    sock.sendall(struct.pack(">I", len(body)) + body)
    length = struct.unpack(">I", reader.read(4))[0]
    print(command, "->", reader.read(length).decode())

send("SET name Alice 60")
send("GET name")
send("TTL name")
```

## Design decisions
| Decision | Why |
|---|---|
| `epoll` with non-blocking sockets | One thread serves many clients |
| One server per thread | No shared connection state between event loops |
| Length prefix instead of a delimiter | The server knows where a message ends before parsing it |
| Input and output buffers per connection | Partial `recv` and `send` lose no data |
| 1 MiB limit on pending output | A client that does not read cannot exhaust memory |
| Mutex per shard | Threads wait only when they hit the same shard |
| `get` returns a copy | No references to data outlive the lock |
| Lazy expiry on `steady_clock` | No background thread; wall clock changes do not affect TTL |

## Previous architectures
| Tag | Model |
|---|---|
| `v1-thread-per-client` | One thread for each client |
| `v2-thread-pool` | Fixed pool of 4 workers and a blocking task queue |
| `v3-epoll` | One `epoll` event loop per thread, echo server |
| `v4-protocol` | Binary protocol and key-value commands |

## Known limitations
- Keys and values cannot contain spaces
- A stored value equal to `NOT_FOUND` looks the same as a missing key
- An expired key stays in memory until it is accessed again
- Data is not persisted to disk
- Running out of file descriptors stops the whole server
- `SIGTERM` is not handled
- Address and port are hard-coded
- No automated tests for the networking code

## Roadmap
- [x] Sockets: echo server, thread-per-client
- [x] Concurrency: thread pool, sharded hash table, graceful shutdown
- [x] epoll event loop, multi-reactor
- [x] Protocol: `SET`, `GET`, `DEL`, `TTL`
- [ ] Tests and benchmarks
- [ ] Docker, systemd
