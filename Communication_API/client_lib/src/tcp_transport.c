#include "tcp_transport.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
    #pragma comment(lib, "ws2_32.lib")
    
    static int winsock_initialized = 0;
    
    static void init_winsock(void) {
        if (!winsock_initialized) {
            WSADATA wsaData;
            WSAStartup(MAKEWORD(2, 2), &wsaData);
            winsock_initialized = 1;
        }
    }
#else
    #include <fcntl.h>
    #include <sys/time.h>
#endif

int tcp_connect(TcpConnection* conn, const char* host, int port, int timeoutMs) {
    if (!conn || !host) return -1;
    
    memset(conn, 0, sizeof(TcpConnection));
    conn->host = strdup(host);
    conn->port = port;
    conn->timeoutMs = timeoutMs;
    
#ifdef _WIN32
    init_winsock();
    conn->sock = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->sock == INVALID_SOCKET) return -1;
    
    // Set non-blocking mode for timeout
    u_long mode = 1;
    ioctlsocket(conn->sock, FIONBIO, &mode);
#else
    conn->sock = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->sock < 0) return -1;
    
    // Set non-blocking mode for timeout
    int flags = fcntl(conn->sock, F_GETFL, 0);
    fcntl(conn->sock, F_SETFL, flags | O_NONBLOCK);
#endif
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &addr.sin_addr);
    
    int result = connect(conn->sock, (struct sockaddr*)&addr, sizeof(addr));
    
    if (result < 0) {
#ifdef _WIN32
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
#else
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
#endif
    }
    
    // Set back to blocking mode
#ifdef _WIN32
    mode = 0;
    ioctlsocket(conn->sock, FIONBIO, &mode);
#else
    fcntl(conn->sock, F_SETFL, flags);
#endif

    /* The protocol is strictly request/response with small frames (a read of a
     * few registers is ~10 bytes). Nagle's algorithm would hold a small frame
     * back until the previous one is acknowledged, and the peer's delayed ACK
     * adds tens of milliseconds per exchange. Every command is one exchange,
     * so that latency is paid on every single register access. Disable it. */
    {
        int one = 1;
        setsockopt(conn->sock, IPPROTO_TCP, TCP_NODELAY,
                   (const char*)&one, sizeof(one));
    }

    return 0;
}

void tcp_disconnect(TcpConnection* conn) {
    tcp_close(conn);
}

int tcp_is_connected(TcpConnection* conn) {
    if (!conn || conn->sock == INVALID_SOCKET_VAL) return 0;
    return 1;
}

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

int tcp_receive(TcpConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
    if (!conn || !buffer || conn->sock == INVALID_SOCKET_VAL) return -1;

    if (received) *received = 0;

    /* Set timeout for receive */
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

    if (result == 0) {
        /* Orderly shutdown by the peer. There will never be more data, so mark
         * the connection dead - otherwise tcp_is_connected keeps reporting a
         * live socket and every later call fails with a confusing timeout. */
        tcp_close(conn);
        return TCP_RECV_CLOSED;
    }

    if (result < 0) {
#ifdef _WIN32
        int err = WSAGetLastError();
        if (err == WSAETIMEDOUT || err == WSAEWOULDBLOCK) {
            return TCP_RECV_TIMEOUT;
        }
#else
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            return TCP_RECV_TIMEOUT;
        }
#endif
        return -1;
    }

    if (received) *received = (size_t)result;
    return 0;
}

void tcp_flush(TcpConnection* conn) {
    if (!conn || conn->sock == INVALID_SOCKET_VAL) return;

    /* Drain whatever is already sitting in the receive buffer so a late reply
     * to a previous (timed-out) command cannot be mistaken for the answer to
     * the next one.
     *
     * This used to just call recv() with a 10 ms timeout and loop until it
     * returned <= 0. On an idle socket recv() has nothing to return, so the
     * loop waited the full 10 ms on every single command. With four round trips
     * per register access that added 40 ms to every read, which made a full
     * address sweep take hours. select() with a zero timeout answers "is there
     * anything to drain?" immediately, so the common case costs nothing and the
     * drain still happens when data really is pending. */
    uint8_t scratch[256];

    for (;;) {
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(conn->sock, &readable);

        struct timeval zero;
        zero.tv_sec = 0;
        zero.tv_usec = 0;

        int ready = select((int)conn->sock + 1, &readable, NULL, NULL, &zero);
        if (ready <= 0) {
            /* Nothing buffered (or the socket is gone). Either way there is
             * nothing to drain, and we must not block waiting for some. */
            return;
        }

        int r = recv(conn->sock, (char*)scratch, (int)sizeof(scratch), 0);
        if (r > 0) continue;          /* more may be queued; check again */
        if (r == 0) tcp_close(conn);  /* orderly shutdown by the peer */
        return;
    }
}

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