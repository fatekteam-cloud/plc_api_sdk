#ifndef TCP_TRANSPORT_H
#define TCP_TRANSPORT_H

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET socket_t;
    #define INVALID_SOCKET_VAL INVALID_SOCKET
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int socket_t;
    #define INVALID_SOCKET_VAL -1
#endif

#include <stdint.h>
#include <stddef.h>

typedef struct {
    socket_t sock;
    char* host;
    int port;
    int timeoutMs;
} TcpConnection;

int tcp_connect(TcpConnection* conn, const char* host, int port, int timeoutMs);
void tcp_disconnect(TcpConnection* conn);
int tcp_is_connected(TcpConnection* conn);
int tcp_send(TcpConnection* conn, const uint8_t* data, size_t len);
int tcp_receive(TcpConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received);
void tcp_close(TcpConnection* conn);

#endif