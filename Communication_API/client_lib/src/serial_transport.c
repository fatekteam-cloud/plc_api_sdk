#include "serial_transport.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h> 

#ifdef _WIN32
    // Windows serial implementation
    static int baudrate_to_windows_constant(int baudRate) {
        switch (baudRate) {
            case 9600: return CBR_9600;
            case 19200: return CBR_19200;
            case 38400: return CBR_38400;
            case 57600: return CBR_57600;
            case 115200: return CBR_115200;
            default: return CBR_9600;
        }
    }
    
    // UPDATED: Added dataBits, stopBits, parity parameters
    int serial_open(SerialConnection* conn, const char* port, int baudRate,
                    int dataBits, int stopBits, char parity) {
        if (!conn || !port) return -1;
        
        memset(conn, 0, sizeof(SerialConnection));
        strncpy(conn->portName, port, sizeof(conn->portName) - 1);
        conn->baudRate = baudRate;
        conn->dataBits = dataBits;    
        conn->stopBits = stopBits;    
        conn->parity = parity;       
        
        char portPath[50];
        sprintf(portPath, "\\\\.\\%s", port);
        
        conn->handle = CreateFileA(portPath, 
            GENERIC_READ | GENERIC_WRITE,
            0, NULL, OPEN_EXISTING, 0, NULL);
        
        if (conn->handle == INVALID_HANDLE_VALUE) {
            return -1;
        }
        
        DCB dcb = {0};
        dcb.DCBlength = sizeof(DCB);
        
        if (!GetCommState(conn->handle, &dcb)) {
            serial_close(conn);
            return -1;
        }
        
        dcb.BaudRate = baudrate_to_windows_constant(baudRate);
        
        dcb.ByteSize = (BYTE)dataBits;
        dcb.StopBits = (stopBits == 1) ? ONESTOPBIT : (stopBits == 2) ? TWOSTOPBITS : ONESTOPBIT;
        dcb.Parity = (parity == 'E') ? EVENPARITY : (parity == 'O') ? ODDPARITY : NOPARITY;
        
        dcb.fDtrControl = DTR_CONTROL_ENABLE;
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        
        if (!SetCommState(conn->handle, &dcb)) {
            serial_close(conn);
            return -1;
        }
        
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 10;
        SetCommTimeouts(conn->handle, &timeouts);
        
        conn->isOpen = 1;
        return 0;
    }
    
    void serial_close(SerialConnection* conn) {
        if (conn && conn->handle != INVALID_HANDLE_VALUE) {
            CloseHandle(conn->handle);
            conn->handle = INVALID_HANDLE_VALUE;
            conn->isOpen = 0;
        }
    }
    
    int serial_is_open(SerialConnection* conn) {
        return conn && conn->isOpen && conn->handle != INVALID_HANDLE_VALUE;
    }
    
    int serial_send(SerialConnection* conn, const uint8_t* data, size_t len) {
        if (!serial_is_open(conn) || !data) return -1;
        
        DWORD bytesWritten;
        if (!WriteFile(conn->handle, data, (DWORD)len, &bytesWritten, NULL)) {
            return -1;
        }
        return (int)bytesWritten;
    }
    
    int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
        if (!serial_is_open(conn) || !buffer) return -1;
        
        DWORD bytesRead;
        if (!ReadFile(conn->handle, buffer, (DWORD)bufferSize, &bytesRead, NULL)) {
            return -1;
        }
        if (received) *received = bytesRead;
        return 0;
    }
    
    void serial_flush(SerialConnection* conn) {
        if (serial_is_open(conn)) {
            PurgeComm(conn->handle, PURGE_RXCLEAR | PURGE_TXCLEAR);
        }
    }

#else
    // Linux serial implementation
int serial_open(SerialConnection* conn, const char* port, int baudRate,
                    int dataBits, int stopBits, char parity) {
        if (!conn || !port) return -1;
        
        memset(conn, 0, sizeof(SerialConnection));
        strncpy(conn->portName, port, sizeof(conn->portName) - 1);
        conn->baudRate = baudRate;
        conn->dataBits = dataBits;    
        conn->stopBits = stopBits;    
        conn->parity = parity;      
        
        conn->fd = open(port, O_RDWR | O_NOCTTY | O_SYNC);
        if (conn->fd < 0) {
            return -1;
        }
        
        struct termios tty;
        memset(&tty, 0, sizeof(tty));
        
        if (tcgetattr(conn->fd, &tty) != 0) {
            serial_close(conn);
            return -1;
        }
        
        speed_t speed;
        switch (baudRate) {
            case 9600: speed = B9600; break;
            case 19200: speed = B19200; break;
            case 38400: speed = B38400; break;
            case 57600: speed = B57600; break;
            case 115200: speed = B115200; break;
            default: speed = B9600;
        }
        
        cfsetospeed(&tty, speed);
        cfsetispeed(&tty, speed);

        tty.c_cflag = (tty.c_cflag & ~CSIZE);
        if (dataBits == 7) {
            tty.c_cflag |= CS7;
        } else {
            tty.c_cflag |= CS8;
        }
        
        tty.c_iflag &= ~IGNBRK;
        tty.c_lflag = 0;
        tty.c_oflag = 0;
        tty.c_cc[VMIN] = 0;
        tty.c_cc[VTIME] = 5;
        
        tty.c_iflag &= ~(IXON | IXOFF | IXANY);
        tty.c_cflag |= (CLOCAL | CREAD);

        if (parity == 'E') {
            tty.c_cflag |= PARENB;
            tty.c_cflag &= ~PARODD;
        } else if (parity == 'O') {
            tty.c_cflag |= PARENB;
            tty.c_cflag |= PARODD;
        } else {
            tty.c_cflag &= ~PARENB;
        }
        
        if (stopBits == 2) {
            tty.c_cflag |= CSTOPB;
        } else {
            tty.c_cflag &= ~CSTOPB;
        }
        
        tty.c_cflag &= ~CRTSCTS;
        
        if (tcsetattr(conn->fd, TCSANOW, &tty) != 0) {
            serial_close(conn);
            return -1;
        }
        
        conn->isOpen = 1;
        return 0;
    }
    
    void serial_close(SerialConnection* conn) {
        if (conn && conn->fd >= 0) {
            close(conn->fd);
            conn->fd = -1;
            conn->isOpen = 0;
        }
    }
    
    int serial_is_open(SerialConnection* conn) {
        return conn && conn->isOpen && conn->fd >= 0;
    }
    
    int serial_send(SerialConnection* conn, const uint8_t* data, size_t len) {
        if (!serial_is_open(conn) || !data) return -1;
        
        ssize_t sent = write(conn->fd, data, len);
        if (sent < 0) return -1;
        return (int)sent;
    }
    
    int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
        if (!serial_is_open(conn) || !buffer) return -1;
        
        ssize_t bytesRead = read(conn->fd, buffer, bufferSize);
        if (bytesRead < 0) return -1;
        if (received) *received = bytesRead;
        return 0;
    }
    
    void serial_flush(SerialConnection* conn) {
        if (serial_is_open(conn)) {
            tcflush(conn->fd, TCIOFLUSH);
        }
    }
#endif