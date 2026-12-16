# Lightweight HTTP Server

Serve static files and a small HTTP API using TCP sockets, HTTP parsing, response serialization, routing, and concurrent client handling.

## Demo

*Coming soon.*

## Features

- **TCP server:** Non-blocking socket management using Winsock2 and a `WSAPoll()`-based event loop.
- **Concurrent client handling:** Manage multiple simultaneous client connections within a single-threaded event loop.
- **HTTP request parsing:** Extract request methods, targets, versions, headers, and bodies.
- **HTTP response serialization:** Construct HTTP responses from status lines, headers, and body data.
- **Routing:** Register routes and dispatch incoming requests to their corresponding handlers.
- **Static file serving:** Serve HTML content through HTTP routes.
- **HTTP API:** Includes a `/ping` endpoint.
- **Partial send handling:** Track transmission progress and handle incomplete socket sends.

## Tech Stack

- **Language:** C (C11)
- **Networking:** Windows Sockets 2 (Winsock2)
- **Build system:** CMake
- **Platform:** Windows

## Getting Started

### Prerequisites

- Windows 10/11
- C compiler supporting C11 (MSVC or MinGW-w64)
- CMake 3.15 or later
- Windows SDK (Winsock2)

### Installation & Run

Clone the repository:

```bash
git clone https://github.com/rayaneYAJJOU/c-http-server.git
cd c-http-server
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build --config Debug
```

Run the executable:

```bash
./bin/Debug/server.exe
```

## What I Learned & Next Steps

- **Key takeaway:** Implementing a server from the ground up provided practical experience with TCP socket programming, HTTP protocol fundamentals, request parsing, response serialization, event-driven client handling, routing, and manual memory management in C.
- **Future improvements:**
  - Improve parser robustness and input-length validation.
  - Strengthen serializer buffer management and error handling.
  - Expand HTTP protocol support.
  - Introduce automated tests for parsing, serialization, routing, and memory management.
  - Improve request buffering and handling of fragmented TCP input.