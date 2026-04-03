# Simple Group Chat Server

A simple multi-client chat server built in C++ using TCP sockets and `select()`-based I/O multiplexing.

## Overview

This project implements a basic group chat server that allows multiple clients to connect over TCP and exchange messages. The server monitors the listening socket and all connected client sockets using `select()`, so it can handle multiple clients in a single process without threads.

A key part of the project is correct TCP stream parsing. Since TCP is stream-based rather than message-based, the server uses a per-client buffer to handle incomplete and combined messages correctly.

## Features

- Accepts multiple client connections at the same time
- Uses TCP sockets for communication
- Uses `select()` for I/O multiplexing
- Broadcasts received messages to all other connected clients
- Handles client disconnects cleanly
- Uses per-client buffers to correctly parse newline-delimited messages
- Correctly handles:
  - partial messages
  - multiple messages received in one `recv()`

## Technologies Used

- C++
- TCP sockets
- `select()`
- Linux / Unix socket APIs
- WSL Ubuntu for development and testing

## File Structure

```text
simple-chat-server/
├── server.cpp
├── Makefile
└── README.md