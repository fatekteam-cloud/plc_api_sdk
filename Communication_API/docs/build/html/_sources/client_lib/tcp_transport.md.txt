# tcp_transport.h - Cross-Platform TCP/IP Communication

[![Version](https://img.shields.io/badge/version-1.0.3-blue)]()
**File:** `tcp_transport.h` / `tcp_transport.c` | **Module:** [`client_lib`](client_lib.md)

## Overview

This module provides cross-platform TCP/IP socket communication for Windows and Linux. It handles connecting, disconnecting, sending, and receiving data over TCP.

## 📁 Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `basic_read.c` | Read via Ethernet connection |
| `basic_write.c` | Write via Ethernet connection |
| `plc_control.c` | PLC control via Ethernet |

## Platform Support

| Platform | Implementation | Header |
|----------|----------------|--------|
| Windows | Winsock2 (`socket`, `connect`, `send`, `recv`) | `winsock2.h`, `ws2tcpip.h` |
| Linux | POSIX (`socket`, `connect`, `send`, `recv`) | `sys/socket.h`, `netinet/in.h`, `arpa/inet.h` |

## Data Structure

### `TcpConnection`

```c
typedef struct {
#ifdef _WIN32
    socket_t sock;          // Windows SOCKET
#else
    socket_t sock;          // Linux file descriptor
#endif
    char* host;             // Host IP address
    int port;               // Port number
    int timeoutMs;          // Timeout in milliseconds
} TcpConnection;

// Socket type abstraction
#ifdef _WIN32
    typedef SOCKET socket_t;
    #define INVALID_SOCKET_VAL INVALID_SOCKET
#else
    typedef int socket_t;
    #define INVALID_SOCKET_VAL -1
#endif
```

## Function Reference
### TCP Functions
| Function            | Description              | Link                                         |
|---------------------|--------------------------|----------------------------------------------|
| `tcp_connect()`     | Connect to a TCP server  | [`Details`](tcp_transport.md#tcp_connect)    |
| `tcp_disconnect()`  | Disconnect from server   | [`Details`](tcp_transport.md#tcp_disconnect) |
| `tcp_is_connected()`| Check connection status  | [`Details`](tcp_transport.md#tcp_is_connected) |
| `tcp_send()`        | Send data                | [`Details`](tcp_transport.md#tcp_send)       |
| `tcp_receive()`     | Receive data             | [`Details`](tcp_transport.md#tcp_receive)    |
| `tcp_close()`       | Close socket             | [`Details`](tcp_transport.md#tcp_close)      |


## TCP Default Settings

| Setting       | Value                          |
|---------------|--------------------------------|
| Default Port  | 501 (Fatek PLC default)        |
| Timeout       | Configurable (default: 3000ms) |
| Socket Type   | TCP Stream                     |
| Address Family| IPv4                           |

### Usage Example
```c
#include "tcp_transport.h"

TcpConnection conn;

// Connect to PLC at 192.168.2.4:501 with 3 second timeout
if (tcp_connect(&conn, "192.168.2.4", 501, 3000) == 0) {
    printf("Connected to PLC\n");
    
    // Send data
    uint8_t frame[] = {0x51, 0x10, 0x00, 0x02, 0x01, 0x40};
    tcp_send(&conn, frame, sizeof(frame));
    
    // Receive response
    uint8_t buffer[256];
    size_t received;
    tcp_receive(&conn, buffer, sizeof(buffer), &received);
    
    tcp_disconnect(&conn);
}
```
---

## See Also
- [`Serial Transport`](serial_transport.md) - Serial communication
- [`Client Library`](plc_client.md) - High-level C API

----
---
## Detailed Function Documentation
### `tcp_connect()`

```c
int tcp_connect(TcpConnection* conn, const char* host, int port, int timeoutMs) {
    if (!conn || !host) return -1;
    
    memset(conn, 0, sizeof(TcpConnection));
    conn->host = strdup(host);
    conn->port = port;
    conn->timeoutMs = timeoutMs;
    
    init_winsock();
    conn->sock = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->sock == INVALID_SOCKET) return -1;
    
    // Set non-blocking mode for timeout
    u_long mode = 1;
    ioctlsocket(conn->sock, FIONBIO, &mode);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &addr.sin_addr);
    
    int result = connect(conn->sock, (struct sockaddr*)&addr, sizeof(addr));
    
    if (result < 0) {
        if (WSAGetLastError() != WSAEWOULDBLOCK) {
            tcp_close(conn);
            return -1;
        }
        
        // Wait for connection with timeout
        fd_set fdset;
        FD_ZERO(&fdset);
        FD_SET(conn->sock, &fdset);
        struct timeval tv;
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        
        result = select((int)conn->sock + 1, NULL, &fdset, NULL, &tv);
        if (result <= 0) {
            tcp_close(conn);
            return -1;
        }
    }
    
    // Set back to blocking mode
    mode = 0;
    ioctlsocket(conn->sock, FIONBIO, &mode);
    
    return 0;
}
```

### Purpose
- Establishes a TCP connection to a remote host with timeout support.

### Parameters
### TCP Connection Parameters
| Parameter  | Type            | Description                                   |
|------------|-----------------|-----------------------------------------------|
| conn`       | `TcpConnection*`  | Connection structure                          |
| `host`       | `const char*`     | IP address (e.g., "192.168.2.4")              |
| `port`       | `int`             | Port number (e.g., 501)                       |
| `timeoutM`  | `int`             | Connection timeout in milliseconds            |


### Return Value
- 0 - Success
- -1 - Error (connection failed, timeout, invalid parameters)
---

## Connection Flow
```text
┌─────────────────────────────────────────────────────────────────┐
│                        tcp_connect()                            │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  1. Create socket (AF_INET, SOCK_STREAM)                        │
│                                                                 │
│  2. Set socket to non-blocking mode                             │
│     • Windows: ioctlsocket(FIONBIO, 1)                          │
│     • Linux: fcntl(F_SETFL, O_NONBLOCK)                         │
│                                                                 │
│  3. Initiate `connect() `                                       │
│                                                                 │
│  4. Wait for connection using `select()` with timeout           │
│                                                                 │
│  5. Set socket back to blocking mode                            │
│                                                                 │
│  6. Return result                                               │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```
---

### Linux Implementation
```c
int tcp_connect(TcpConnection* conn, const char* host, int port, int timeoutMs) {
    if (!conn || !host) return -1;
    
    memset(conn, 0, sizeof(TcpConnection));
    conn->host = strdup(host);
    conn->port = port;
    conn->timeoutMs = timeoutMs;
    
    conn->sock = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->sock < 0) return -1;
    
    // Set non-blocking mode for timeout
    int flags = fcntl(conn->sock, F_GETFL, 0);
    fcntl(conn->sock, F_SETFL, flags | O_NONBLOCK);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &addr.sin_addr);
    
    int result = connect(conn->sock, (struct sockaddr*)&addr, sizeof(addr));
    
    if (result < 0) {
        if (errno != EINPROGRESS) {
            tcp_close(conn);
            return -1;
        }
        
        fd_set fdset;
        FD_ZERO(&fdset);
        FD_SET(conn->sock, &fdset);
        struct timeval tv;
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        
        result = select(conn->sock + 1, NULL, &fdset, NULL, &tv);
        if (result <= 0) {
            tcp_close(conn);
            return -1;
        }
    }
    
    // Set back to blocking mode
    fcntl(conn->sock, F_SETFL, flags);
    
    return 0;
}
```

### Platform Differences
| Aspect          | Windows              | Linux             |
|-----------------|----------------------|-------------------|
| Socket Type     | `SOCKET`             | `int`             |
| Invalid Value   | `INVALID_SOCKET`     | `-1`              |
| Non-blocking    | `ioctlsocket(FIONBIO)` | `fcntl(O_NONBLOCK)` |
| Error Check     | `WSAGetLastError()`  | `errno`           |
| Close           | `closesocket()`      | `close()`         |

### Example
```c
TcpConnection conn;

// Connect with 5 second timeout
if (tcp_connect(&conn, "192.168.2.4", 501, 5000) == 0) {
    printf("Connected to PLC\n");
    // Use connection...
} else {
    printf("Connection failed\n");
}
```

### Error Handling
| Error               | Windows             | Linux        | Cause                  | Solution                          |
|---------------------|---------------------|--------------|------------------------|-----------------------------------|
| Timeout             | `WSAETIMEDOUT`      | `ETIMEDOUT`  | PLC not responding     | Check IP and port                 |
| Connection refused  | `WSAECONNREFUSED`   | `ECONNREFUSED` | PLC not listening     | Check PLC is running              |
| Network unreachable | `WSAENETUNREACH`    | `ENETUNREACH` | Network issue          | Check network connection          |
| Invalid IP          | `WSAEINVAL`         | `EINVAL`     | Invalid IP address     | Check IP format                   |

### Related Functions
- [`tcp_disconnect()`](tcp_transport.md#tcp_disconnect) - Disconnect
- [`tcp_close()`](tcp_transport.md#tcp_close) - Close socket

---

### `tcp_disconnect()`
```c
void tcp_disconnect(TcpConnection* conn) {
    tcp_close(conn);
}
```

### Purpose
- Disconnects a TCP connection and closes the socket.

### Parameters
| Parameter | Type            | Description           |
|-----------|-----------------|-----------------------|
| conn      | TcpConnection*  | Connection structure  |

### Return Value
- None.
---

**Note**:**[`tcp_disconnect()`](tcp_transport.md#tcp_disconnect) is a wrapper around tcp_close().*

### Example
```c
// After done with connection
tcp_disconnect(&conn);
```

### Related Functions
- [`tcp_connect()`](tcp_transport.md#tcp_connect) - Connect
- [`tcp_close()`](tcp_transport.md#tcp_close) - Close socket
---

### `tcp_is_connected()`
```c
int tcp_is_connected(TcpConnection* conn) {
    if (!conn || conn->sock == INVALID_SOCKET_VAL) return 0;
    return 1;
}
```

### Purpose
- Checks if a TCP connection is currently established.

### Parameters
| Parameter | Type            | Description           |
|-----------|-----------------|-----------------------|
| `conn`      | `TcpConnection*`  | Connection structure  |

### Return Value
- 1 - Connected
- 0 - Not connected
---

### Example
```c
if (tcp_is_connected(&conn)) {
    printf("Connected to %s:%d\n", conn.host, conn.port);
} else {
    printf("Not connected\n");
}
```

### Related Functions
- [`tcp_connect()`](tcp_transport.md#tcp_connect) - Connect
---

### `tcp_send()`
```c
int tcp_send(TcpConnection* conn, const uint8_t* data, size_t len) {
    if (!conn || !data || conn->sock == INVALID_SOCKET_VAL) return -1;
    
    size_t sent = 0;
    while (sent < len) {
        int result = send(conn->sock, (const char*)(data + sent), (int)(len - sent), 0);
        if (result <= 0) return -1;
        sent += result;
    }
    return (int)sent;
}
```

### Purpose
- Sends data over a TCP connection. Handles partial sends automatically.

### Parameters
| Parameter | Type           | Description              |
|-----------|----------------|--------------------------|
| `conn`      | `TcpConnection*` | Connection structure     |
| `data`      | `const uint8_t*` | Data to send             |
| `len`       | `size_t`         | Number of bytes to send  |


### Return Value
- Success: Number of bytes sent
- Error: -1

### Example
```c
uint8_t frame[] = {0x51, 0x10, 0x00, 0x02, 0x01, 0x40};
int sent = tcp_send(&conn, frame, sizeof(frame));
if (sent == sizeof(frame)) {
    printf("Sent %d bytes successfully\n", sent);
}
```

### Related Functions
- [`tcp_receive()`](tcp_transport.md#tcp_receive) - Receive data
---

### `tcp_receive()`
```c
int tcp_receive(TcpConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
    if (!conn || !buffer || conn->sock == INVALID_SOCKET_VAL) return -1;
    
    // Set timeout for receive
#ifdef _WIN32
    int timeout = conn->timeoutMs;
    setsockopt(conn->sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));
#else
    struct timeval tv;
    tv.tv_sec = conn->timeoutMs / 1000;
    tv.tv_usec = (conn->timeoutMs % 1000) * 1000;
    setsockopt(conn->sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
    
    int result = recv(conn->sock, (char*)buffer, (int)bufferSize, 0);
    if (result <= 0) return -1;
    
    if (received) *received = result;
    return 0;
}
```

### Purpose
- Receives data from a TCP connection with timeout support.

### Parameters
| Parameter   | Type           | Description                       |
|-------------|----------------|-----------------------------------|
| conn        | TcpConnection* | Connection structure              |
| buffer      | uint8_t*       | Buffer for received data          |
| bufferSize  | size_t         | Maximum bytes to receive          |
| received    | size_t*        | Output: Actual bytes received     |

### Return Value
- 0 - Success
- -1 - Error or timeout
---

## Timeout Behavior
| Setting          | Value                                   |
|------------------|-----------------------------------------|
| Receive Timeout  | Configurable via `conn->timeoutMs`      |
| Default          | 3000ms (set in `tcp_connect`)           |
| Blocking Mode    | Blocking with timeout                   |

### Example
```c
uint8_t response[256];
size_t received;

if (tcp_receive(&conn, response, sizeof(response), &received) == 0) {
    printf("Received %zu bytes\n", received);
    for (size_t i = 0; i < received; i++) {
        printf("%02X ", response[i]);
    }
    printf("\n");
} else {
    printf("Receive failed or timeout\n");
}
```

### Related Functions
- [`tcp_send()`](tcp_transport.md#tcp_send) - Send data
---

### `tcp_close()`
```c
void tcp_close(TcpConnection* conn) {
    if (conn) {
        if (conn->sock != INVALID_SOCKET_VAL) {
#ifdef _WIN32
            closesocket(conn->sock);
#else
            close(conn->sock);
#endif
            conn->sock = INVALID_SOCKET_VAL;
        }
        if (conn->host) {
            free(conn->host);
            conn->host = NULL;
        }
    }
}
```

### Purpose
- Closes a TCP socket and frees associated resources.

### Parameters
| Parameter | Type           | Description           |
|-----------|----------------|-----------------------|
| conn      | TcpConnection* | Connection structure  |

### Return Value
- None.

### Example
```c
// Cleanup after disconnect
tcp_close(&conn);
```

### Related Functions
- [`tcp_connect()`](tcp_transport.md#tcp_connect) - Connect
- [`tcp_disconnect()`](tcp_transport.md#tcp_disconnect) - Disconnect

---

## TCP Communication Flow

```text
┌─────────────────────────────────────────────────────────────────┐
│                     TCP Communication Flow                      │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  Master (PC)                               PLC (Server)         │
│  ──────────                                ────────────         │
│                                                                 │
│  [1] tcp_connect() ─────────────────────────────────────►       │
│      SYN                                                        │
│                                                                 │
│    ◄─────────────────────────────────────────────────── SYN-ACK │
│                                                                 │
│    ACK ─────────────────────────────────────────────────────►   │
│                                                                 │
│  [2] tcp_send() ─────────────────────────────────────────────►  │
│      Query Frame                                                │
│                                                                 │
│  [3] tcp_receive() ◄──────────────────────────────────────────  │
│      Response Frame                                             │
│                                                                 │
│  [4] tcp_disconnect() ──────────────────────────────────────►   │
│      FIN                                                        │
│                                                                 │
│      ◄──────────────────────────────────────────────── FIN-ACK  │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```
---

## Error Handling
### Common TCP Errors
| Error               | Windows             | Linux        | Cause                | Solution                          |
|---------------------|---------------------|--------------|----------------------|-----------------------------------|
| Connection timeout  | `WSAETIMEDOUT`      | `ETIMEDOUT`  | PLC not responding   | Check IP, port, cable             |
| Connection refused  | `WSAECONNREFUSED`   | `ECONNREFUSED` | PLC not listening   | Check PLC is running              |
| Broken pipe         | `WSAECONNABORTED`   | `EPIPE`      | PLC disconnected     | Reconnect                         |
| Network down        | `WSAENETDOWN`       | `ENETDOWN`   | Network issue        | Check network                     |

### Example Error Handling
```c
if (tcp_connect(&conn, "192.168.2.4", 501, 3000) != 0) {
    // Try alternative IP
    if (tcp_connect(&conn, "192.168.2.5", 501, 3000) != 0) {
        printf("Failed to connect to any PLC\n");
        return -1;
    }
}
```

## Testing
### Simple TCP Test
```c
TcpConnection conn;

if (tcp_connect(&conn, "192.168.2.4", 501, 3000) == 0) {
    printf("✓ TCP connection established\n");
    
    // Send a simple frame
    uint8_t frame[] = {0x51, 0x10, 0x00, 0x02, 0x01, 0x40};
    if (tcp_send(&conn, frame, sizeof(frame)) == sizeof(frame)) {
        printf("✓ Frame sent\n");
    }
    
    // Try to receive response
    uint8_t response[256];
    size_t received;
    if (tcp_receive(&conn, response, sizeof(response), &received) == 0) {
        printf("✓ Received %zu bytes\n", received);
    }
    
    tcp_disconnect(&conn);
} else {
    printf("✗ Connection failed\n");
}
```

---
## Version History
|Version	|Date	    |Changes|
|-----------|-----------|-------|
|1.0.3	    |2026-06-15	|Complete documentation|
|1.0.0	    |2024-12-23	|Initial implementation|