#ifndef SERIAL_TRANSPORT_H
#define SERIAL_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <termios.h>
    #include <unistd.h>
    #include <fcntl.h>
#endif

typedef struct {
#ifdef _WIN32
    HANDLE handle;
#else
    int fd;
#endif
    char portName[50];
    int baudRate;
    int dataBits;      
    int stopBits;      
    char parity;       
    int isOpen;
} SerialConnection;

int serial_open(SerialConnection* conn, const char* port, int baudRate, 
                int dataBits, int stopBits, char parity);
void serial_close(SerialConnection* conn);
int serial_is_open(SerialConnection* conn);
int serial_send(SerialConnection* conn, const uint8_t* data, size_t len);
int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received);
void serial_flush(SerialConnection* conn);

#endif // SERIAL_TRANSPORT_H