#include "serial_transport.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef _WIN32
/* ============================================================================
 * Windows serial implementation
 * ========================================================================== */

static int baudrate_to_windows_constant(int baudRate) {
    switch (baudRate) {
        case 9600:   return CBR_9600;
        case 19200:  return CBR_19200;
        case 38400:  return CBR_38400;
        case 57600:  return CBR_57600;
        case 115200: return CBR_115200;
        default:     return CBR_9600;
    }
}

int serial_open(SerialConnection* conn, const char* port, int baudRate,
                int dataBits, int stopBits, char parity) {
    if (!conn || !port) return -1;

    memset(conn, 0, sizeof(SerialConnection));
    strncpy(conn->portName, port, sizeof(conn->portName) - 1);
    conn->baudRate = baudRate;
    conn->dataBits = dataBits;
    conn->stopBits = stopBits;
    conn->parity   = parity;
    conn->handle   = INVALID_HANDLE_VALUE;

    /* Path form: "\\.\COM7". The \\.\ prefix is required for COM10+
     * and is harmless for COM1..COM9. */
    char portPath[64];
    if (strncmp(port, "\\\\.\\", 4) == 0) {
        strncpy(portPath, port, sizeof(portPath) - 1);
    } else {
        snprintf(portPath, sizeof(portPath), "\\\\.\\%s", port);
    }
    portPath[sizeof(portPath) - 1] = '\0';

    conn->handle = CreateFileA(portPath,
        GENERIC_READ | GENERIC_WRITE,
        0,              /* no sharing */
        NULL,
        OPEN_EXISTING,
        0,              /* synchronous */
        NULL);

    if (conn->handle == INVALID_HANDLE_VALUE) {
        return -1;
    }

    /* Suggest buffer sizes to the driver. Non-fatal. */
    SetupComm(conn->handle, 4096, 4096);

    /* Clear stale bytes before we touch the DCB. */
    PurgeComm(conn->handle, PURGE_RXCLEAR | PURGE_TXCLEAR |
                            PURGE_RXABORT | PURGE_TXABORT);

    DCB dcb;
    memset(&dcb, 0, sizeof(DCB));
    dcb.DCBlength = sizeof(DCB);

    if (!GetCommState(conn->handle, &dcb)) {
        serial_close(conn);
        return -1;
    }

    dcb.BaudRate = (DWORD)baudrate_to_windows_constant(baudRate);
    dcb.ByteSize = (BYTE)dataBits;

    switch (stopBits) {
        case 2:  dcb.StopBits = TWOSTOPBITS; break;
        default: dcb.StopBits = ONESTOPBIT;  break;
    }

    switch (parity) {
        case 'E': case 'e': dcb.Parity = EVENPARITY; break;
        case 'O': case 'o': dcb.Parity = ODDPARITY;  break;
        case 'M': case 'm': dcb.Parity = MARKPARITY; break;
        case 'S': case 's': dcb.Parity = SPACEPARITY;break;
        default:            dcb.Parity = NOPARITY;   break;
    }
    dcb.fParity = (dcb.Parity == NOPARITY) ? FALSE : TRUE;

    dcb.fBinary          = TRUE;
    dcb.fOutxCtsFlow     = FALSE;
    dcb.fOutxDsrFlow     = FALSE;
    dcb.fDsrSensitivity  = FALSE;
    dcb.fOutX            = FALSE;   /* no software flow control */
    dcb.fInX             = FALSE;
    dcb.fErrorChar       = FALSE;
    dcb.fNull            = FALSE;
    dcb.fAbortOnError    = FALSE;

    /* ----------------------------------------------------------------
     * DTR / RTS — DISABLED.
     *
     * The FBs-U2C MD 180 cable (and many similar USB-RS232 adapters for
     * FATEK PLCs) require DTR and RTS to be DEASSERTED. If they are
     * asserted, the PLC's RS-232 transceiver stops transmitting.
     *
     * This matches the working .NET reference:
     *     $p.DtrEnable = $false
     *     $p.RtsEnable = $false
     * ---------------------------------------------------------------- */
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;

    if (!SetCommState(conn->handle, &dcb)) {
        serial_close(conn);
        return -1;
    }

    /* ----------------------------------------------------------------
     * Timeouts.
     *   ReadIntervalTimeout         : max gap between bytes (ms).
     *   ReadTotalTimeoutMultiplier  : per requested byte (ms/byte).
     *   ReadTotalTimeoutConstant    : hard cap per ReadFile call (ms).
     *
     * A FATEK reply at 9600 baud takes ~100 ms. 500 ms cap gives headroom.
     * ---------------------------------------------------------------- */
    COMMTIMEOUTS timeouts;
    memset(&timeouts, 0, sizeof(timeouts));
    timeouts.ReadIntervalTimeout         = 100;
    timeouts.ReadTotalTimeoutMultiplier  = 20;
    timeouts.ReadTotalTimeoutConstant    = 500;
    timeouts.WriteTotalTimeoutMultiplier = 20;
    timeouts.WriteTotalTimeoutConstant   = 500;

    if (!SetCommTimeouts(conn->handle, &timeouts)) {
        serial_close(conn);
        return -1;
    }

    /* Explicitly deassert DTR and RTS at the line level.
     * Some USB-serial drivers ignore the DCB bits until asked. */
    EscapeCommFunction(conn->handle, CLRDTR);
    EscapeCommFunction(conn->handle, CLRRTS);

    /* Clear any residual error state. */
    DWORD errors = 0;
    COMSTAT stat;
    ClearCommError(conn->handle, &errors, &stat);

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

    /* Purge any stale input so a leftover byte from a prior transaction
     * cannot pollute this response. */
    PurgeComm(conn->handle, PURGE_RXCLEAR);

    DWORD totalWritten = 0;
    DWORD remaining = (DWORD)len;
    const uint8_t* p = data;

    while (remaining > 0) {
        DWORD written = 0;
        if (!WriteFile(conn->handle, p, remaining, &written, NULL)) {
            return -1;
        }
        if (written == 0) break;
        totalWritten += written;
        p            += written;
        remaining    -= written;
    }

    FlushFileBuffers(conn->handle);
    return (int)totalWritten;
}

int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize,
                   size_t* received) {
    if (!serial_is_open(conn) || !buffer) return -1;
    if (received) *received = 0;

    DWORD totalRead = 0;
    DWORD errors = 0;
    COMSTAT stat;

    if (!ReadFile(conn->handle, buffer, (DWORD)bufferSize, &totalRead, NULL)) {
        ClearCommError(conn->handle, &errors, &stat);
        return -1;
    }

    if (received) *received = (size_t)totalRead;
    return 0;
}

void serial_flush(SerialConnection* conn) {
    if (serial_is_open(conn)) {
        PurgeComm(conn->handle, PURGE_RXCLEAR | PURGE_TXCLEAR);
    }
}

#else
/* ============================================================================
 * Linux serial implementation (unchanged)
 * ========================================================================== */

int serial_open(SerialConnection* conn, const char* port, int baudRate,
                int dataBits, int stopBits, char parity) {
    if (!conn || !port) return -1;

    memset(conn, 0, sizeof(SerialConnection));
    strncpy(conn->portName, port, sizeof(conn->portName) - 1);
    conn->baudRate = baudRate;
    conn->dataBits = dataBits;
    conn->stopBits = stopBits;
    conn->parity   = parity;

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
        case 9600:   speed = B9600;   break;
        case 19200:  speed = B19200;  break;
        case 38400:  speed = B38400;  break;
        case 57600:  speed = B57600;  break;
        case 115200: speed = B115200; break;
        default:     speed = B9600;
    }

    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);

    tty.c_cflag = (tty.c_cflag & ~CSIZE);
    tty.c_cflag |= (dataBits == 7) ? CS7 : CS8;

    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN]  = 0;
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

    if (stopBits == 2) tty.c_cflag |=  CSTOPB;
    else                tty.c_cflag &= ~CSTOPB;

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

int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize,
                   size_t* received) {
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