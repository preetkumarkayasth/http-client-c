# Network Programming — HTTP Client in C (SGA 1)

A client written in C using the **BSD sockets API**: it resolves a hostname, opens a TCP connection, sends an **HTTP GET** request and prints what the server returns. It tracks error and request-sent state and prints messages such as *HTTP GET request sent to <host>*.

## Build and run
```bash
gcc -o client client.c
./client <hostname> [path]
# example
./client example.com /
```
`path` is optional and defaults to `/`. The client connects to **port 80** (plain HTTP, no TLS), so it cannot talk to HTTPS-only sites. Linux or macOS (uses `<sys/socket.h>` and `<netdb.h>`).

## Notes
- The compiled Linux binary (`client`) that was in the original folder is not included; build it with the command above.

## Contents
```text
08_Network-Programming-HTTP-Client/
└── client.c
```

---
*Author: Preetkumar Kayasth · BSc Computer Science coursework*
