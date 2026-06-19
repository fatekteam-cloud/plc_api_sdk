# serial_transport.h - Cross-Platform Serial Communication

[![Version](https://img.shields.io/badge/version-1.0.3-blue)]()
**File:** `serial_transport.h` / `serial_transport.c` | **Module:** [`client_lib`](client_lib.md)

## Overview
This module provides cross-platform serial (RS-232/RS-485) communication for Windows and Linux. It handles opening, closing, reading, and writing to serial ports.

## 📁 Related Examples
> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `basic_read.c` | Read via serial connection |
| `basic_write.c`| Write via serial connection |
| `mplc_interactive_test.c`| Interactive test with serial support |

## Platform Support

| Platform | Implementation | Header |
|----------|----------------|--------|
| Windows | Windows API (`CreateFile`, `ReadFile`, `WriteFile`) | `windows.h` |
| Linux | POSIX (`open`, `read`, `write`, `termios`) | `termios.h`, `unistd.h`, `fcntl.h` |

## Data Structure

### `SerialConnection`

```c
typedef struct {
#ifdef _WIN32
    HANDLE handle;          // Windows file handle
#else
    int fd;                 // Linux file descriptor
#endif
    char portName[50];      // Port name (COM1, /dev/ttyS0, etc.)
    int baudRate;           // Baud rate
    int isOpen;             // 1=open, 0=closed
} SerialConnection;
```

## Function Reference
### Serial Transport Functions
| Function          | Description           | Link                                                |
|-------------------|-----------------------|-----------------------------------------------------|
| `serial_open()`   | Open a serial port    | [`Details`](serial_transport.md#serial_open)        |
| `serial_close()`  | Close a serial port   | [`Details`](serial_transport.md#serial_close)       |
| `serial_is_open()`| Check if port is open | [`Details`](serial_transport.md#serial_is_open)     |
| `serial_send()`   | Send data             | [`Details`](serial_transport.md#serial_send)        |
| `serial_receive()`| Receive data          | [`Details`](serial_transport.md#serial_receive)     |
| `serial_flush()`  | Flush buffers         | [`Details`](serial_transport.md#serial_flush)       |
---

## Supported Baud Rates
| Baud Rate | Windows Constant | Linux Constant |
|-----------|------------------|----------------|
| 9600      | CBR_9600         | B9600          |
| 19200     | CBR_19200        | B19200         |
| 38400     | CBR_38400        | B38400         |
| 57600     | CBR_57600        | B57600         |
| 115200    | CBR_115200       | B115200        |

---
### Default Serial Parameters
| Parameter     | Default Value |
|---------------|---------------|
| Data Bits     | 8             |
| Stop Bits     | 1             |
| Parity        | None ('N')    |
| Flow Control  | None          |
---

### Usage Example
```c
#include "serial_transport.h"

SerialConnection conn;

// Open COM3 at 9600 baud
if (serial_open(&conn, "COM3", 9600) == 0) {
    printf("Serial port opened\n");
    
    // Send data
    uint8_t data[] = {0x51, 0x10, 0x00, 0x02, 0x01, 0x40};
    serial_send(&conn, data, sizeof(data));
    
    // Receive response
    uint8_t buffer[256];
    size_t received;
    serial_receive(&conn, buffer, sizeof(buffer), &received);
    
    serial_close(&conn);
}
```

## See Also
- [`TCP Transport`](tcp_transport.md) - TCP/IP communication
- [`Client Library`](plc_client.md) - High-level C API
---
---

## Detailed Function Documentation
### `serial_open()`
```c
int serial_open(SerialConnection* conn, const char* port, int baudRate) {
    if (!conn || !port) return -1;
    
    memset(conn, 0, sizeof(SerialConnection));
    strncpy(conn->portName, port, sizeof(conn->portName) - 1);
    conn->baudRate = baudRate;
    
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
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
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
```

### Purpose
- Opens a serial port with the specified baud rate. Configures the port with standard settings (8N1: 8 data bits, No parity, 1 stop bit).

### Parameters
| Parameter  | Type              | Description                                      |
|------------|-------------------|--------------------------------------------------|
| conn       | SerialConnection* | Connection structure                              |
| port       | const char*       | Port name (e.g., "COM1", "/dev/ttyS0")           |
| baudRate   | int               | Baud rate (9600, 19200, 38400, 57600, 115200)    |

### Return Value
- 0 - Success
- -1 - Error (port not found, access denied, invalid parameters)
---

### Linux Implementation
```c
int serial_open(SerialConnection* conn, const char* port, int baudRate) {
    if (!conn || !port) return -1;
    
    memset(conn, 0, sizeof(SerialConnection));
    strncpy(conn->portName, port, sizeof(conn->portName) - 1);
    conn->baudRate = baudRate;
    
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
    
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 5;
    
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;
    
    if (tcsetattr(conn->fd, TCSANOW, &tty) != 0) {
        serial_close(conn);
        return -1;
    }
    
    conn->isOpen = 1;
    return 0;
}
```
### Platform Differences
| Aspect       | Windows          | Linux                  |
|--------------|------------------|------------------------|
| Port Naming  | COM1, COM2, etc. | /dev/ttyS0, /dev/ttyUSB0 |
| Handle Type  | HANDLE           | int                    |
| Timeout      | COMMTIMEOUTS     | VMIN/VTIME             |
| Baud Rate    | CBR_* constants  | B* constants           |

### Common Port Names
| Platform | Port Names                                      |
|----------|-------------------------------------------------|
| Windows  | COM1, COM2, COM3, COM4, COM5                    |
| Linux    | /dev/ttyS0, /dev/ttyS1, /dev/ttyUSB0, /dev/ttyACM0 |

### Error Handling
| Error              | Cause              | Solution                                |
|--------------------|--------------------|-----------------------------------------|
| Port not found     | Wrong port name    | Check Device Manager or `ls /dev/tty*`  |
| Access denied      | Port in use        | Close other applications using the port |
| Invalid baud rate  | Unsupported value  | Use supported baud rates                |

### Related Functions
- [`serial_close()`](serial_transport.md#serial_close) - Close the port
- [`serial_is_open()`](serial_transport.md#serial_is_open) - Check if open

---

### `serial_close()`
```c
void serial_close(SerialConnection* conn) {
    if (conn && conn->handle != INVALID_HANDLE_VALUE) {
        CloseHandle(conn->handle);
        conn->handle = INVALID_HANDLE_VALUE;
        conn->isOpen = 0;
    }
}
```
### Purpose
- Closes a serial port and releases associated resources.

### Parameters
| Parameter | Type              | Description           |
|-----------|-------------------|-----------------------|
| conn      | SerialConnection* | Connection structure  |

### Return Value
- None.

---
### Linux Implementation
```c
void serial_close(SerialConnection* conn) {
    if (conn && conn->fd >= 0) {
        close(conn->fd);
        conn->fd = -1;
        conn->isOpen = 0;
    }
}
```

### Example
```c
SerialConnection conn;
if (serial_open(&conn, "COM3", 9600) == 0) {
    // Use the port...
    serial_close(&conn);  // Always close when done
}
```

### Related Functions
- [`serial_open()`](serial_transport.md#serial_open) - Open the port

----------

### `serial_is_open()`
```c
int serial_is_open(SerialConnection* conn) {
    return conn && conn->isOpen && 
#ifdef _WIN32
           conn->handle != INVALID_HANDLE_VALUE;
#else
           conn->fd >= 0;
#endif
}
```
### Purpose
- Checks if a serial port is currently open.

### Parameters
| Parameter | Type              | Description           |
|-----------|-------------------|-----------------------|
| conn      | SerialConnection* | Connection structure  |

### Return Value
- 1 - Port is open
- 0 - Port is closed

### Example
```c
if (serial_is_open(&conn)) {
    printf("Port is open\n");
} else {
    printf("Port is closed\n");
}
```

### Related Functions
- [`serial_open()`](serial_transport.md#serial_open) - Open the port
- [`serial_close()`](serial_transport.md#serial_close) - Close the port

----

### `serial_send()`
```c
int serial_send(SerialConnection* conn, const uint8_t* data, size_t len) {
    if (!serial_is_open(conn) || !data) return -1;
    
    DWORD bytesWritten;
    if (!WriteFile(conn->handle, data, (DWORD)len, &bytesWritten, NULL)) {
        return -1;
    }
    return (int)bytesWritten;
}
```

### Purpose
- Sends data over the serial port.

### Parameters
| Parameter | Type              | Description           |
|-----------|-------------------|-----------------------|
| conn      | SerialConnection* | Connection structure  |
| data      | const uint8_t*    | Data to send          |
| len       | size_t            | Number of bytes to send |

### Return Value
- Success: Number of bytes sent
- Error: -1
----

### Linux Implementation
```c
int serial_send(SerialConnection* conn, const uint8_t* data, size_t len) {
    if (!serial_is_open(conn) || !data) return -1;
    
    ssize_t sent = write(conn->fd, data, len);
    if (sent < 0) return -1;
    return (int)sent;
}
```

### Example
```c
uint8_t frame[] = {0x51, 0x10, 0x00, 0x02, 0x01, 0x40};
int sent = serial_send(&conn, frame, sizeof(frame));
if (sent == sizeof(frame)) {
    printf("Sent %d bytes\n", sent);
} else {
    printf("Send failed\n");
}
```

### Related Functions
- [`serial_receive()`](serial_transport.md#serial_receive) - Receive data

-----

### `serial_receive()`
```c
int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
    if (!serial_is_open(conn) || !buffer) return -1;
    
    DWORD bytesRead;
    if (!ReadFile(conn->handle, buffer, (DWORD)bufferSize, &bytesRead, NULL)) {
        return -1;
    }
    if (received) *received = bytesRead;
    return 0;
}
```

### Purpose
- Receives data from the serial port.

### Parameters
| Parameter   | Type              | Description                       |
|-------------|-------------------|-----------------------------------|
| conn        | SerialConnection* | Connection structure              |
| buffer      | uint8_t*          | Buffer for received data          |
| bufferSize  | size_t            | Maximum bytes to receive          |
| received    | size_t*           | Output: Actual bytes received     |

### Return Value
- 0 - Success
- -1 - Error
---

### Linux Implementation
```c
int serial_receive(SerialConnection* conn, uint8_t* buffer, size_t bufferSize, size_t* received) {
    if (!serial_is_open(conn) || !buffer) return -1;
    
    ssize_t bytesRead = read(conn->fd, buffer, bufferSize);
    if (bytesRead < 0) return -1;
    if (received) *received = bytesRead;
    return 0;
}
```

### Timeout Behavior
| Setting       | Windows                          | Linux                  |
|---------------|----------------------------------|------------------------|
| Timeout       | ReadTotalTimeoutConstant = 50ms  | VTIME = 5 (500ms)      |
| Read Mode     | Blocking with timeout            | Blocking with timeout  |
| Minimum Bytes | 0                                | VMIN = 0               |

### Example
```c
uint8_t response[256];
size_t received;

if (serial_receive(&conn, response, sizeof(response), &received) == 0) {
    printf("Received %zu bytes\n", received);
    for (size_t i = 0; i < received; i++) {
        printf("%02X ", response[i]);
    }
    printf("\n");
}
```

### Related Functions
- [`serial_send()`](serial_transport.md#serial_send) - Send data
- [`serial_flush()`](serial_transport.md#serial_flush) - Flush buffers
----

### `serial_flush()`
```c
void serial_flush(SerialConnection* conn) {
    if (serial_is_open(conn)) {
        PurgeComm(conn->handle, PURGE_RXCLEAR | PURGE_TXCLEAR);
    }
}
```

### Purpose
- Flushes the serial port buffers (clears pending read/write data).

### Parameters
| Parameter | Type              | Description           |
|-----------|-------------------|-----------------------|
| conn      | SerialConnection* | Connection structure  |

### Return Value
- None.
----

### Linux Implementation
```c
void serial_flush(SerialConnection* conn) {
    if (serial_is_open(conn)) {
        tcflush(conn->fd, TCIOFLUSH);
    }
}
```

### Example
```c
// Flush before sending to clear any stale data
serial_flush(&conn);
serial_send(&conn, data, len);
```

### Related Functions
- [`serial_receive()`](serial_transport.md#serial_receive) - Receive data
---

## Error Handling
### Common Serial Errors
| Error             | Windows                | Linux     | Description                        |
|-------------------|------------------------|-----------|------------------------------------|
| Port not found    | `ERROR_FILE_NOT_FOUND`   | ENOENT    | Port does not exist                |
| Access denied     | `ERROR_ACCESS_DENIED`    | EACCES    | Port is in use or no permission    |
| Timeout           | `ERROR_TIMEOUT`        | ETIMEDOUT | Operation timed out                |
| Device not ready  | `ERROR_DEV_NOT_EXIST`    | ENXIO     | Device is not ready                |

### Example Error Handling
```c
SerialConnection conn;
if (serial_open(&conn, "COM3", 9600) != 0) {
    // Try alternative COM port
    if (serial_open(&conn, "COM4", 9600) != 0) {
        printf("Failed to open any COM port\n");
        return -1;
    }
}
```

## Testing
### Simple Loopback Test
```c
// Connect TX to RX (loopback cable)
SerialConnection conn;
serial_open(&conn, "COM3", 9600);

uint8_t testData[] = "Hello Serial!";
uint8_t buffer[256];
size_t received;

serial_send(&conn, testData, sizeof(testData));
serial_receive(&conn, buffer, sizeof(buffer), &received);

if (received == sizeof(testData) && 
    memcmp(testData, buffer, received) == 0) {
    printf("Loopback test PASSED\n");
} else {
    printf("Loopback test FAILED\n");
}

serial_close(&conn);
```

### Version History
|Version	|Date	    |Changes|
|-----------|-----------|---------|
|1.0.3	    |2026-06-15	|Complete documentation|
|1.0.0	    |2024-12-23	|Initial implementation|