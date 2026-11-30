# Main C API

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `plc_client.h` / `plc_client.c` | **Module:** [`client_lib`](client_lib.md)

## Overview

This is the **main C API** for M-PLC communication. It provides a complete interface for all PLC operations with thread-safe implementation.

The API works identically for both protocols — **Binary (M-Series)** and **ASCII (FBs-Series)** — with the protocol fixed at compile time (`FATEK_BUILD_BINARY` / `FATEK_BUILD_ASCII`) or selectable at runtime (`FATEK_BUILD_COMBINED`). Every public function dispatches to the correct backend (`packet_maker` or `ascii_protocol`) without exposing that choice to the caller. See [`client_lib`](client_lib.md#protocol-dispatch) for the dispatch architecture.

## Related Examples
> **💡 Note:** All example source files are installed with the SDK.
```
C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/ (binary examples)
C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/ (ASCII examples)
```

| Example | Description |
|---------|-------------|
| `basic_read.c` | Read registers from PLC (binary) |
| `basic_write.c` | Write registers to PLC (binary) |
| `batch_operations.c` | Batch operations (binary) |
| `discrete_operations.c`| Discrete operations (binary) |
| `discrete_write_verify.c` | Write-verify cycle for bits (binary) |
| `random_access.c` | Random mixed access (binary) |
| `plc_control.c` | PLC control commands (binary) |
| `enable_status.c` | Enable/disable status (binary) |
| `loopback_test.c` | Communication test (binary) |
| `register_write_verify.c` | Complete register write-verify (binary) |
| `full_test.c` | Complete hardware test (binary) |
| `test_real_plc.c` | Real PLC test suite (binary) |
| `mplc_interactive_test_CLI.c`| Interactive test program (binary) |
| `ascii_basic_read.c` | Read registers over ASCII (FBs-Series) |
| `ascii_basic_write.c` | Write registers over ASCII (FBs-Series) |
| `ascii_discrete.c` | Discrete I/O over ASCII (FBs-Series) |
| `ascii_loopback.c` | Loopback test over ASCII (FBs-Series) |

## Opaque Handle

```c
typedef struct PlcClient PlcClient;
```
- All functions operate on this opaque pointer. Do not access its members directly.

### Build Modes
- The header validates that exactly one build mode is set:

```c
#if !defined(FATEK_BUILD_BINARY) && !defined(FATEK_BUILD_ASCII)
    #error "FATEK protocol build mode not set. Define FATEK_BUILD_BINARY, FATEK_BUILD_ASCII, or FATEK_BUILD_COMBINED."
#endif
```

| Macro	                  |      Meaning|
|------------------|---------------------|
| FATEK_BUILD_BINARY	  |  Binary protocol only (M-Series)|
| FATEK_BUILD_ASCII	      |  ASCII protocol only (FBs-Series)|
| FATEK_BUILD_COMBINED	  |  Both protocols, runtime selectable|

- `FATEK_BUILD_COMBINED` implies both `FATEK_BUILD_BINARY` and `FATEK_BUILD_ASCII`, and additionally sets:

```c
#define FATEK_HAS_BOTH_PROTOCOLS 1
```

- Every API that depends on runtime protocol selection is guarded by `#if FATEK_HAS_BOTH_PROTOCOLS`.

### Compile-time build identification
```c
#if defined(FATEK_BUILD_COMBINED)
    #define FATEK_BUILD_NAME "Binary + ASCII (Combined)"
    #define FATEK_BUILD_ID   3
#elif defined(FATEK_BUILD_ASCII)
    #define FATEK_BUILD_NAME "ASCII (FBs Series)"
    #define FATEK_BUILD_ID   1
#else
    #define FATEK_BUILD_NAME "Binary (M Series)"
    #define FATEK_BUILD_ID   0
#endif
```

### Build commands
```ps
# BINARY (M-Series only)
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release

# ASCII (FBs-Series only)
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release

# COMBINED (both protocols, runtime selectable)
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```
---

### Connection Types
```c
typedef enum {
    CONNECTION_ETHERNET = 0,   // TCP/IP
    CONNECTION_SERIAL = 1,     // RS-232/RS-485
    CONNECTION_USB = 2         // USB-to-Serial
} ConnectionType;
```

### Data Structures
#### Serial Parameters
```c
typedef struct {
    char portName[16];   // COM1, COM2, /dev/ttyS0, etc.
    int baudRate;        // 9600, 19200, 38400, 57600, 115200
    int dataBits;        // 7 or 8
    int stopBits;        // 1 or 2
    char parity;         // 'N', 'E', 'O'
} SerialParams;
```
> **Note:** FBs-Series PLCs typically use 7 data bits, Even parity, 1 stop bit (7E1). M-Series PLCs typically use 8N1 (8 data bits, None parity, 1 stop bit). See [SERIAL_COMMUNICATION](../SERIAL_COMMUNICATION.md).

#### Extended Connection Parameters
```c
typedef struct {
    ConnectionType type;
    union {
        struct {
            char* ipAddress;
            int port;
        } ethernet;
        SerialParams serial;
    } connection;
    int timeoutMs;
    int retryCount;
    uint8_t stationId;
} ExtendedConnectionParams;
```
> **Note:** The `protocol` field is only present when the SDK is built with `-DFATEK_PROTOCOL=COMBINED` (`FATEK_HAS_BOTH_PROTOCOLS`). In single-protocol builds the protocol is compile-time fixed and this field does not exist.

#### Legacy Connection Parameters
```c
typedef struct {
    char* ipAddress;    // PLC IP address
    int port;           // Port number (default: 501)
    int timeoutMs;      // Timeout in milliseconds
    int retryCount;     // Number of retries
    uint8_t stationId;  // Station ID (1-254)
} ConnectionParams;
```

#### System Status
```c
typedef struct {
    uint8_t isRunning;          // 1=RUN, 0=STOP
    uint8_t batteryLow;         // 1=Battery low
    uint8_t checksumError;      // 1=Ladder checksum error
    uint8_t memoryCardPresent;  // 1=SD card present
    uint8_t watchdogTimeout;    // 1=WDT timeout
    uint8_t idSet;              // 1=ID configured
    uint8_t emergencyStop;      // 1=Emergency stop active
    uint8_t reserved;
} PlcSystemStatus;
```

#### Data Types for Typed Operations
```c
typedef enum {
    DATA_TYPE_BIT = 0,    // 1 bit
    DATA_TYPE_BYTE = 1,   // 8 bits
    DATA_TYPE_WORD = 2,   // 16-bit unsigned
    DATA_TYPE_INT = 3,    // 16-bit signed
    DATA_TYPE_DWORD = 4,  // 32-bit unsigned
    DATA_TYPE_DINT = 5,   // 32-bit signed
    DATA_TYPE_FLOAT = 6,  // 32-bit IEEE 754
    DATA_TYPE_BCD = 7,    // Binary Coded Decimal
    DATA_TYPE_AUTO = 255  // Auto-detect
} DataType;
```
#### Protocol Type (COMBINED only)
```c
#if FATEK_HAS_BOTH_PROTOCOLS
typedef enum {
    PROTOCOL_BINARY = 0,   // M-Series (packet_maker)
    PROTOCOL_ASCII  = 1    // FBs-Series (ascii_protocol)
} ProtocolType;
#endif
```

- Only present when the SDK is built with `-DFATEK_PROTOCOL=COMBINED` . See `plc_client_set_protocol` for runtime protocol selection.

---

## Function Reference
### Client Lifecycle
| Function	                    |Description	                        |Link|
|-------------------------------|---------------------------------------|----|
| `plc_client_create()`	        |Create client instance	                |[Details](plc_client.md#plc_client_create)|
| `plc_client_destroy()`	    |Destroy client and free resources	    |[Details](plc_client.md#plc_client_destroy)|
| `plc_client_connect()`	    |Connect via Ethernet (legacy)	        |[Details](plc_client.md#plc_client_connect)|
| `plc_client_connect_ex()`	    |Connect via Ethernet/Serial/USB	    |[Details](plc_client.md#plc_client_connect_ex)|
| `plc_client_disconnect()`	    |Disconnect from PLC	                |[Details](plc_client.md#plc_client_disconnect)|
| `plc_client_is_connected()`	|Check connection status	            |[Details](plc_client.md#plc_client_is_connected)|


### Primitive-Only Connect
|Function|	|Description	|Link|
|-----------|----------|----------|
`plc_client_connect_serial()`	|Connect via serial with primitive arguments	|[Details](plc_client.md/#plc_client_connect_serial)|
`plc_client_connect_ethernet()`	|Connect via Ethernet with primitive arguments	|[Details](plc_client.md/#plc_client_connect_ethernet)|


### Protocol Selection (COMBINED only)
| Function|	Description	|Link|
|------------|-----------|-------|
| `plc_client_set_protocol()`	|Select active protocol at runtime|	[Details](plc_client.md/#plc_client_set_protocol)|
| `plc_client_get_protocol()`	|Query active protocol|	[Details](plc_client.md/#plc_client_get_protocol)|
| `plc_client_protocol_name()`	|Protocol enum → human string|	[Details](plc_client.md/#plc_client_protocol_name)|


### Register Operations (Legacy - D only)
| Function                        | Description              | Link |
|---------------------------------|--------------------------|------|
| `plc_client_read_register()`    | Read 16-bit D register   | [Details](plc_client.md#plc_client_read_register) |
| `plc_client_write_register()`   | Write 16-bit D register  | [Details](plc_client.md#plc_client_write_register) |
| `plc_client_read_registers()`   | Batch read D registers   | [Details](plc_client.md#plc_client_read_registers) |
| `plc_client_write_registers()`  | Batch write D registers  | [Details](plc_client.md#plc_client_write_registers) |

### Extended Register Operations (All Device Types)
| Function                              | Description                     | Link |
|---------------------------------------|---------------------------------|------|
| `plc_client_read_register_ex()`       | Read 16-bit from any device     | [Details](plc_client.md#plc_client_read_register_ex) |
| `plc_client_write_register_ex()`      | Write 16-bit to any device      | [Details](plc_client.md#plc_client_write_register_ex) |
| `plc_client_read_registers_ex()`      | Batch read 16-bit from any device | [Details](plc_client.md#plc_client_read_registers_ex) |
| `plc_client_write_registers_ex()`     | Batch write 16-bit to any device | [Details](plc_client.md#plc_client_write_registers_ex) |

### 32-bit Register Operations
| Function                              | Description                     | Link |
|---------------------------------------|---------------------------------|------|
| `plc_client_read_register_32()`       | Read 32-bit from any device     | [Details](plc_client.md#plc_client_read_register_32) |
| `plc_client_write_register_32()`      | Write 32-bit to any device      | [Details](plc_client.md#plc_client_write_register_32) |
| `plc_client_read_registers_32()`      | Batch read 32-bit from any device | [Details](plc_client.md#plc_client_read_registers_32) |
| `plc_client_write_registers_32()`     | Batch write 32-bit from any device | [Details](plc_client.md#plc_client_write_registers_32) |

### Discrete Operations
| Function                                   | Description        | Link |
|--------------------------------------------|--------------------|------|
| `plc_client_read_discrete_single()`        | Read single bit    | [Details](plc_client.md#plc_client_read_discrete_single) |
| `plc_client_write_discrete_single()`       | Write single bit   | [Details](plc_client.md#plc_client_write_discrete_single) |
| `plc_client_read_discrete_batch()`         | Batch read bits    | [Details](plc_client.md#plc_client_read_discrete_batch) |
| `plc_client_write_discrete_batch()`        | Batch write bits   | [Details](plc_client.md#plc_client_write_discrete_batch) |

### PLC Control
| Function                              | Description          | Link |
|---------------------------------------|----------------------|------|
| `plc_client_get_system_status()`      | Get PLC status       | [Details](plc_client.md#plc_client_get_system_status) |
| `plc_client_set_run_stop()`           | Control RUN/STOP     | [Details](plc_client.md#plc_client_set_run_stop) |
| `plc_client_control_discrete()`       | Single point control | [Details](plc_client.md#plc_client_control_discrete) |

### Typed Operations (String Address)
| Function                        | Description                | Link |
|---------------------------------|----------------------------|------|
| `plc_client_read_typed()`       | Read with type conversion  | [Details](plc_client.md#plc_client_read_typed) |
| `plc_client_write_typed()`      | Write with type conversion | [Details](plc_client.md#plc_client_write_typed) |

### String Address Operations
| Function                                   | Description                  | Link |
|--------------------------------------------|------------------------------|------|
| `plc_client_read_string()`                 | Read via string address      | [Details](plc_client.md#plc_client_read_string) |
| `plc_client_write_string()`                | Write via string address     | [Details](plc_client.md#plc_client_write_string) |
| `plc_client_read_multiple_string()`        | Batch read via string addresses | [Details](plc_client.md#plc_client_read_multiple_string) |
| `plc_client_write_multiple_string()`       | Batch write via string addresses | [Details](plc_client.md#plc_client_write_multiple_string) |

### Random Mixed Access
| Function                        | Description          | Link |
|---------------------------------|----------------------|------|
| `plc_client_random_read()`      | Mixed random read    | [Details](plc_client.md#plc_client_random_read) |
| `plc_client_random_write()`     | Mixed random write   | [Details](plc_client.md#plc_client_random_write) |

### Diagnostics
| Function                              | Description                  | Link |
|---------------------------------------|------------------------------|------|
| `plc_client_read_enable_status()`     | Read enable/disable status   | [Details](plc_client.md#plc_client_read_enable_status) |
| `plc_client_loopback_test()`          | Communication test           | [Details](plc_client.md#plc_client_loopback_test) |

### Callbacks
| Function                                   | Description                | Link |
|--------------------------------------------|----------------------------|------|
| `plc_client_set_connection_callback()`     | Set connection callback    | [Details](plc_client.md#plc_client_set_connection_callback) |
| `plc_client_set_error_callback()`          | Set error callback         | [Details](plc_client.md#plc_client_set_error_callback) |

### Configuration
| Function                              | Description              | Link |
|---------------------------------------|--------------------------|------|
| `plc_client_set_timeout()`            | Set operation timeout    | [Details](plc_client.md#plc_client_set_timeout) |
| `plc_client_set_retry_count()`        | Set retry count          | [Details](plc_client.md#plc_client_set_retry_count) |

### Diagnostics (Error Handling)
| Function                                   | Description              | Link |
|--------------------------------------------|--------------------------|------|
| `plc_client_get_last_error()`              | Get last error code      | [Details](plc_client.md#plc_client_get_last_error) |
| `plc_client_get_last_error_string()`       | Get error description    | [Details](plc_client.md#plc_client_get_last_error_string) |

---
## Usage Example
```c
#include "plc_client.h"

int main() {
    // Create client
    PlcClient* client = plc_client_create();
    
    // Connect via Ethernet
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    if (plc_client_connect(client, &params) == 0) {
        // Read D100
        uint16_t value;
        if (plc_client_read_register(client, 100, &value) == 0) {
            printf("D100 = %d\n", value);
        }
        
        plc_client_disconnect(client);
    }
    
    plc_client_destroy(client);
    return 0;
}
```

### See Also
- [`Serial Transport`](serial_transport.md) - Serial communication implementation
- [`TCP Transport`](tcp_transport.md) - TCP/IP communication implementation
- [`Packet Maker`](../packet_maker/packet_maker.md) - Protocol frame builder
- [`ASCII Protocol`](../ascii_protocol/ascii_protocol.md) - ASCII protocol frame builder
---
## Alignment Rule
- Two device families — the word overlays (`WX, WY, WM`) and the double-word overlays (`DWX, DWY, DWM`) — require their addresses to be multiples of a stride. The stride differs per protocol:

|Overlay device	   |Binary stride (M-Series)	 | ASCII stride (FBs-Series)|
|-----------------|-------------|-----------|
|`WX, WY, WM`	          |multiple of 16	      | multiple of 8|
|`DWX, DWY, DWM`    |multiple of 32	      | multiple of 16|


The enforcement lives in `plc_client.c::validate_alignment()`, called before any frame is built. A misaligned call returns `-1` and stores:

```text
"Address not aligned for device 0x.. at address ..
 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"
```

**No alignment requirement**: all other devices (`X, Y, M, S, T, C, D, R, F, WS, WT, WC, RT, RC, DD, DR, DF, DWS, DWT, DWC, DRT, DRC`).

In COMBINED builds the stride is selected per call from `client->protocol`; single-protocol builds have the stride fixed at compile time.

---

## Detailed Function Documentation - ALL
### `plc_client_create()`

```c
PlcClient* plc_client_create(void){
    PlcClient* client = (PlcClient*)calloc(1, sizeof(PlcClient));
    if (client) {
        InitializeCriticalSection(&client->mutex);
        client->conn.sock = INVALID_SOCKET_VAL;
    }
}
```

### Purpose
- Creates a new PLC client instance. Allocates and initializes internal structures including the critical section mutex for thread safety.

### Parameters
None.

### Return Value
- Success: Pointer to `PlcClient` instance
- Error: `NULL` (memory allocation failure)

### Memory Management
- Caller must call plc_client_destroy() to free resources

### Example
```c
PlcClient* client = plc_client_create();
if (!client) {
    printf("Failed to create client\n");
    return 1;
}
// Use client...
plc_client_destroy(client);
```

### Related Functions
[`plc_client_destroy()`](plc_client.md#plc_client_destroy) - Destroy client

---

### `plc_client_destroy()`

```c
void plc_client_destroy(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        plc_client_disconnect(client);
        LeaveCriticalSection(&client->mutex);
        DeleteCriticalSection(&client->mutex);
        free(client);
    }
}
```

### Purpose
- Destroys a PLC client instance and frees all associated resources. Automatically disconnects if connected.

### Parameters
|Parameter	|Type	    |Description|
|-----------|-----------|-----------|
|client	    |PlcClient*	|Client instance to destroy|

### Return Value
None.

#### **Important Notes**
- Always call this for every client created with [`plc_client_create()`](plc_client.md#plc_client_create)
- Safe to call with `NULL` (does nothing)
- Automatically disconnects before freeing

### Example
```c
PlcClient* client = plc_client_create();
// Use client...
plc_client_destroy(client);  // Auto-disconnect and free

```

### Related Functions
- [`plc_client_create()`](plc_client.md#plc_client_create) - Create client
---

### `plc_client_connect()`
```c
int plc_client_connect(PlcClient* client, const ConnectionParams* params){
    client->params.type = CONNECTION_ETHERNET;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
    }
```

### Purpose
- Connects to a PLC via Ethernet (TCP/IP). This is the legacy connection method for backward compatibility.

### Parameters
|Parameter	    |Type	                    |Description|
|---------------|---------------------------|------------|
|`client`	    |`PlcClient*`                |Client instance|
|`params`	    |`const ConnectionParams*`	|Connection parameters|

### Return Value
- 0 - Success
- -1 - Connection failed

### Implementation Steps
| Step	| Operation| 
|-------|----------|
| 1	    | Validate parameters (client, params)| 
| 2	    | Lock critical section| 
| 3	    | Copy connection parameters| 
| 4	    | Call `tcp_connect()` with IP and port| 
| 5	    | Update connection state| 
| 6	    | Trigger connection callback if set| 
| 7	    | Unlock and return result| 

### Example
```c
PlcClient* client = plc_client_create();

ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

if (plc_client_connect(client, &params) == 0) {
    printf("Connected!\n");
} else {
    printf("Connection failed: %s\n", 
           plc_client_get_last_error_string(client));
}
```

### Related Functions
- [`plc_client_connect_ex()`](plc_client.md#plc_client_connect_ex) - Extended connection (Ethernet/Serial/USB)
- [`plc_client_disconnect()`](plc_client.md#plc_client_disconnect) - Disconnect

---
### `plc_client_connect_ex()`

```c
int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params){
    client->params.type = params->type;
    client->params.timeoutMs = params->timeoutMs;
    client->params.retryCount = params->retryCount;
    client->params.stationId = params->stationId;
}
```

### Purpose
- Connects to a PLC via Ethernet, Serial, or USB. This is the extended connection method supporting all transport types.

### Parameters
|Parameter	|Type	                            |Description|
|-----------|-----------------------------------|-----------|
|`client`	|`PlcClient*`	                    |Client instance|
|`params`	|`const ExtendedConnectionParams*`	|Extended connection parameters|

### Return Value
- 0 - Success
- -1 - Connection failed

### Connection Types
|Type	                    |Transport Function|
|---------------------------|----------------|
|`CONNECTION_ETHERNET`	    |[`tcp_connect()`](tcp_transport.md)|
|`CONNECTION_SERIAL`	    |[`serial_open()`](serial_transport.md)|
|`CONNECTION_USB`	        |[`serial_open()`](serial_transport.md)|

> **Notes — Protocol field (COMBINED builds)**
- In **single-protocol builds** (`FATEK_BUILD_BINARY` or `FATEK_BUILD_ASCII`), `ExtendedConnectionParams` has no `protocol` field. The protocol is compile-time fixed.

- In **COMBINED builds** (`FATEK_BUILD_COMBINED` / `FATEK_HAS_BOTH_PROTOCOLS`), `ExtendedConnectionParams.protocol` selects the protocol for this connection. The value is copied into `client->protocol` at connect time.
---

### Example: Ethernet
```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_ETHERNET;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.connection.ethernet.ipAddress = "192.168.2.4";
params.connection.ethernet.port = 501;
#if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = PROTOCOL_BINARY;
#endif

plc_client_connect_ex(client, &params);
```

### Example: Serial
```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM3");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';
#if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = PROTOCOL_BINARY;
#endif

plc_client_connect_ex(client, &params);
```

### Example: USB
```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_USB;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM5");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';
#if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = PROTOCOL_BINARY;
#endif

plc_client_connect_ex(client, &params);
```

### Example: ASCII over Serial (COMBINED build)
```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM7");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 7;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'E';
#if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = PROTOCOL_ASCII;
#endif

plc_client_connect_ex(client, &params);
```

### Related Functions
- [`plc_client_connect()`](plc_client.md#plc_client_connect) - Legacy Ethernet only
- [`plc_client_disconnect()`](plc_client.md#plc_client_disconnect) - Disconnect
- [`plc_client_set_protocol()`](plc_client.md/#plc_client_set_protocol) - Change protocol without reconnecting (COMBINED only)

---
### `plc_client_disconnect()`
```c
void plc_client_disconnect(PlcClient* client) {
    if (client) {
        EnterCriticalSection(&client->mutex);
        if (client->isSerial) {
            serial_close(&client->serial);
        } else {
            tcp_disconnect(&client->conn);
        }
        client->isConnected = 0;
        
        if (client->connectionCallback) {
            client->connectionCallback(0, "Disconnected", 
                                        client->callbackUserData);
        }
        // Free IP address string if allocated
        if (!client->isSerial && client->params.type == CONNECTION_ETHERNET && 
            client->params.connection.ethernet.ipAddress) {
            free(client->params.connection.ethernet.ipAddress);
            client->params.connection.ethernet.ipAddress = NULL;
        }
        LeaveCriticalSection(&client->mutex);
    }
}
```

### Purpose
- Disconnects from the PLC and closes the transport connection (TCP socket or serial port).

### Parameters
|Parameter	|    Type	        |Description|
|-----------|-------------------|-----------|
|`client`	|`PlcClient*`	    |Client instance|

### Return Value
None.

### Example
```c
// After successful connection
plc_client_disconnect(client);
```

### Related Functions
- [`plc_client_connect()`](plc_client.md#plc_client_connect) - Connect
- [`plc_client_connect_ex()`](plc_client.md#plc_client_connect_ex) - Extended connect
---

### `plc_client_connect_serial()`
```c
#if FATEK_HAS_BOTH_PROTOCOLS
int plc_client_connect_serial(PlcClient* client,
                              const char* portName,
                              int baudRate,
                              int dataBits,
                              int stopBits,
                              char parity,
                              uint8_t stationId,
                              int timeoutMs,
                              ProtocolType protocol);
#else
int plc_client_connect_serial(PlcClient* client,
                              const char* portName,
                              int baudRate,
                              int dataBits,
                              int stopBits,
                              char parity,
                              uint8_t stationId,
                              int timeoutMs);
#endif
```

### Purpose
- Primitive-argument serial connect. Builds an `ExtendedConnectionParams` internally and calls `plc_client_connect_ex()`. Convenient when every serial parameter is already at hand.

### Parameters
|Parameter	|   Type   |  Description |
|----------|-----------|--------------|
|`client`	    |PlcClient*	    |Client instance|
|`portName`	|`const char*`	   | COM port name (e.g. `"COM3"`, `"/dev/ttyUSB0"`)|
|`baudRate`	|`int`	            |9600, 19200, 38400, 57600, 115200|
|`dataBits`	|`int`	            |`7` or `8`|
|`stopBits`	|`int`	            |`1` or `2`|
|`parity`	    |`char`	        |'N', 'E', 'O'|
|`stationId`	|`uint8_t`     	|1–254|
|`timeoutMs`	|`int`	            |Timeout in milliseconds|
|`protocol`	|`ProtocolType`	|COMBINED builds only — `PROTOCOL_BINARY` or `PROTOCOL_ASCII`|

### Return Value
- `0`- Success
- `-1` - Connection failed

> Notes
- **COMBINED build**: 9 arguments — the extra trailing `ProtocolType` selects the protocol.
- **Single-protocol build**: 8 arguments — protocol is compile-time fixed.
- `retryCount` is fixed at 3 by this convenience function.

### Example (COMBINED build, ASCII / FBs defaults)
```c
if (plc_client_connect_serial(client, "COM7", 9600, 7, 1, 'E', 1, 3000,
                              PROTOCOL_ASCII) == 0) {
    printf("Connected to FBs via COM7 (ASCII)\n");
}
```

### Example (single-protocol build)
```c
if (plc_client_connect_serial(client, "COM3", 9600, 8, 1, 'N', 1, 3000) == 0) {
    printf("Connected via COM3\n");
}
```

### Related Functions
-[`plc_client_connect_ethernet()`](plc_client.md/#plc_client_connect_ethernet) - Primitive Ethernet connect
-[`plc_client_connect_ex()`](plc_client.md/#plc_client_connect_ex) - Generic connect

---

### `plc_client_connect_ethernet()`
```c
#if FATEK_HAS_BOTH_PROTOCOLS
int plc_client_connect_ethernet(PlcClient* client,
                                const char* ipAddress,
                                int port,
                                uint8_t stationId,
                                int timeoutMs,
                                ProtocolType protocol);
#else
int plc_client_connect_ethernet(PlcClient* client,
                                const char* ipAddress,
                                int port,
                                uint8_t stationId,
                                int timeoutMs);
#endif
```

### Purpose
- Primitive-argument Ethernet connect. Builds an `ExtendedConnectionParams` internally and calls `plc_client_connect_ex()`.

### Parameters
|Parameter	|     Type	   |Description|
|------------|-------------|------------|
|`client`	 |   `PlcClient*`	|    Client instance|
|`ipAddress`|	`const char*`	|    PLC IP address|
|`port`	|    `int`	      |      Port number (501 for M-Series, 500 for FBs with Ethernet)|
|`stationId`|	`uint8_t	`  |      1–254|
|`timeoutMs`|	`int`	    |        Timeout in milliseconds|
|`protocol`|	`ProtocolType`|	COMBINED builds only — `PROTOCOL_BINARY` or `PROTOCOL_ASCII`|

### Return Value
- `0`- Success
- `-1` - Connection failed

> **Notes**
- **COMBINED build**: 6 arguments — the extra trailing `ProtocolType` selects the protocol.
- **Single-protocol build**: 5 arguments — protocol is compile-time fixed.
- `retryCount` is fixed at 3 by this convenience function.

### Example
```c
if (plc_client_connect_ethernet(client, "192.168.2.4", 501, 1, 3000
#if FATEK_HAS_BOTH_PROTOCOLS
                                , PROTOCOL_BINARY
#endif
                                ) == 0) {
    printf("Connected!\n");
}
```

### Related Functions
- [`plc_client_connect_serial()`](plc_client.md/#plc_client_connect_serial) - Primitive serial connect
- [`plc_client_connect_ex()`](plc_client.md/#plc_client_connect_ex) - Generic connect

---

### `plc_client_set_protocol()`
```c
#if FATEK_HAS_BOTH_PROTOCOLS
int plc_client_set_protocol(PlcClient* client, ProtocolType protocol);
#endif
```

### Purpose
- Selects the active protocol for subsequent operations. **COMBINED builds only.**

### Parameters
|Parameter	  |Type	            |Description |
|------|------------|--------------|
|`client`	      |`PlcClient*`	    |Client instance|
|`protocol`	  |`ProtocolType`	    |`PROTOCOL_BINARY` (0) or `PROTOCOL_ASCII` (1)|

### Return Value
- `0` — Success
- `-1` — Error (NULL client, or invalid protocol enum value)

> Notes
- Recommended: call before `plc_client_connect()` / `plc_client_connect_ex()`so the first frame is emitted with the correct protocol.

- Can also be called while connected to switch protocols between operation groups.

- Thread-safe — protected by the client mutex.

- Not available in single-protocol builds (link error if called).

### Example
```c
#if FATEK_HAS_BOTH_PROTOCOLS
    plc_client_set_protocol(client, PROTOCOL_ASCII);
#endif
```

### Related Functions
- [`plc_client_get_protocol()'](plc_client.md/#plc_client_get_protocol) - Query current protocol
- [`plc_client_protocol_name()'](plc_client.md/#plc_client_protocol_name) - Enum → string
- [`plc_client_connect_ex()'](plc_client.md/#plc_client_connect_ex) - Set protocol during connect

---

### `plc_client_get_protocol()`

```c
#if FATEK_HAS_BOTH_PROTOCOLS
ProtocolType plc_client_get_protocol(PlcClient* client);
#endif
```

### Purpose
- Returns the currently selected protocol. `COMBINED builds only.`

### Parameters
|Parameter	|Type	|Description|
|-----------|---------|-------------|
|`client`	|`PlcClient*`	|Client instance|

### Return Value
- Active `ProtocolType` (`PROTOCOL_BINARY` or `PROTOCOL_ASCII`).
- Returns `PROTOCOL_BINARY` if `client` is NULL.

### Example
```c
#if FATEK_HAS_BOTH_PROTOCOLS
    ProtocolType p = plc_client_get_protocol(client);
    printf("Active protocol: %s\n", plc_client_protocol_name(p));
#endif
```

### Related Functions
- [`plc_client_set_protocol()`](plc_client.md/#plc_client_set_protocol) - Set protocol
- [`plc_client_protocol_name()`](plc_client.md/#plc_client_protocol_name) - Enum → string

---

### `plc_client_protocol_name()`
```c
#if FATEK_HAS_BOTH_PROTOCOLS
const char* plc_client_protocol_name(ProtocolType protocol);
#endif
```

### Purpose
- Converts a `ProtocolType` enum value into a human-readable string. **COMBINED builds only.**

### Parameters
|Parameter	|Type	|Description|
|------------|---------|-------------|
|`protocol`	|`ProtocolType`	|Protocol enum value|

### Return Value
- Static, read-only string (do not free).

### String mapping
|Enum	             |    Returned string    |
|-------------------|------------------------|
|`PROTOCOL_BINARY`	|`"Binary (M Series)"`|
|`PROTOCOL_ASCII`|`"ASCII (FBs Series)"`|
|other	|`"Unknown"`|

### Example
```c
#if FATEK_HAS_BOTH_PROTOCOLS
    printf("%s\n", plc_client_protocol_name(PROTOCOL_ASCII));
    // Output: "ASCII (FBs Series)"
#endif
```

### Related Functions
-[`plc_client_get_protocol()`](plc_client.md/#plc_client_get_protocol) - Query current protocol

---
### `plc_client_is_connected()`
```c
int plc_client_is_connected(PlcClient* client) {
    if (!client) return 0;
    EnterCriticalSection(&client->mutex);
    int result;
    if (client->isSerial) {
        result = client->isConnected && serial_is_open(&client->serial);
    } else {
        result = client->isConnected && tcp_is_connected(&client->conn);
    }
    LeaveCriticalSection(&client->mutex);
    return result;
}
```

### Purpose
- Checks if the client is currently connected to a PLC.

### Parameters
|Parameter	|Type	|Description|
|-----------|-------|-----------|
|`client`	|`PlcClient*`	|Client instance|

### Return Value
- `1` - Connected
- `0` - Not connected

#### Example
```c
if (plc_client_is_connected(client)) {
    printf("Connected to PLC\n");
} else {
    printf("Not connected\n");
}
```
---
### `plc_client_read_register()`
```c
int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value) {
    return plc_client_read_register_ex(client, 0x44, address, value);
}
```

### Purpose
- Reads a 16-bit value from a D register (Data Register). This is a legacy function for backward compatibility.

### Parameters
|Parameter	|Type	        |Description|
|-----------|---------------|-----------|
|`client`	|`PlcClient*`	|Client instance|
|`address`	|`uint16_t`	    |Register address (0-4095)|
|`value`	|`uint16_t*`    |Output: Read value|

### Return Value
- 0 - Success
- -1 - Error

**Note**: **This is a wrapper around [`plc_client_read_register_ex()`](plc_client.md#plc_client_read_register_ex) with device type 0x44 (D register).*

### Example
```c
uint16_t value;
if (plc_client_read_register(client, 100, &value) == 0) {
    printf("D100 = %d\n", value);
}
```

### Related Functions
- [`plc_client_read_register_ex()`](plc_client.md#plc_client_connect_ex) - Read any 16-bit device
- [`plc_client_read_register_32()`](plc_client.md#plc_client_read_register_32) - Read 32-bit value
- [`plc_client_write_register()`](plc_client.md#plc_client_write_register) - Write D register
---

### `plc_client_write_register`
```c
int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value) {
    return plc_client_write_register_ex(client, 0x44, address, value);
}
```

### Purpose
- Writes a 16-bit value to a D register (Data Register). This is a legacy function for backward compatibility.

### Parameters
|Parameter	|Type	        |Description|
|-----------|---------------|-----------|
|`client`	|`PlcClient*`	|Client instance|
|`address`	|`uint16_t`	    |Register address (0-4095)|
|`value`    |`uint16_t`	    |Value to write|

### Return Value
- 0 - Success
- -1 - Error


**Note**: **This is a wrapper around [`plc_client_write_register_ex()`](plc_client.md#plc_client_write_register_ex) with device type 0x44 (D register).*

### Example
```c
if (plc_client_write_register(client, 200, 12345) == 0) {
    printf("D200 = 12345 written\n");
}
```

### Related Functions
- [`plc_client_write_register_ex()`](plc_client.md#plc_client_write_register_ex) - Write any 16-bit device
- [`plc_client_write_register_32()`](plc_client.md#plc_client_write_register_32) - Write 32-bit value
- [`plc_client_read_register()`](plc_client.md#plc_client_read_register) - Read D register
---

### `plc_client_read_registers()`

```c
int plc_client_read_registers(PlcClient* client, uint16_t startAddress,
                               uint16_t count, uint16_t* values) {
    return plc_client_read_registers_ex(client, 0x44, startAddress, count, values);
}
```

### Purpose
- Batch reads multiple D registers (Data Registers) in a single request.

### Parameters
|Parameter	       |     Type	       | Description|
|------------------|-------------------|------------|
|`client`	       | `PlcClient*`	   | Client instance|
|`startAddress`	   |  `uint16_t`	   | Starting address|
|`count`	       |  `uint16_t`	   | Number of registers to read (1-64)|
|`values`	      |   `uint16_t*`	   | Output: Array of values|

### Return Value
- 0 - Success
- -1 - Error


**Note**: **This is a wrapper around [`plc_client_read_registers_ex()`](plc_client.md#plc_client_read_registers_ex) with device type 0x44 (D register).*

### Example
```c
uint16_t values[5];
if (plc_client_read_registers(client, 100, 5, values) == 0) {
    for (int i = 0; i < 5; i++) {
        printf("D%d = %d\n", 100 + i, values[i]);
    }
}
```

### Related Functions
- [`plc_client_read_registers_ex()`](plc_client.md#plc_client_read_registers_ex) - Batch read any 16-bit device
- [`plc_client_write_registers()`](plc_client.md#plc_client_write_registers) - Batch write D registers

---
### `plc_client_write_registers()`

```c
int plc_client_write_registers(PlcClient* client, uint16_t startAddress,
                                uint16_t count, const uint16_t* values) {
    return plc_client_write_registers_ex(client, 0x44, startAddress, count, values);
}
```

### Purpose
- Batch writes multiple D registers (Data Registers) in a single request.

### Parameters
|Parameter	        |Type	            |Description|
|-------------------|-------------------|-----------|
`client`	        |`PlcClient*`	    |Client instance|
|`startAddress`	    |`uint16_t`	        |Starting address|
|`count`	        |`uint16_t`	        |Number of registers to write (1-64)|
|`values`	        |`const uint16_t*` 	|Array of values to write|

### Return Value
- 0 - Success
- -1 - Error

**Note**: **This is a wrapper around [`plc_client_write_registers_ex()`](plc_client.md#plc_client_write_registers_ex) with device type 0x44 (D register).*

### Example
```c
uint16_t values[3] = {100, 200, 300};
if (plc_client_write_registers(client, 200, 3, values) == 0) {
    printf("D200-D202 written\n");
}
```

### Related Functions
- [`plc_client_write_registers_ex()`](plc_client.md#plc_client_write_registers_ex) - Batch write any 16-bit device
- [`plc_client_read_registers()`](plc_client.md#plc_client_read_registers) - Batch read D registers

---
### `plc_client_read_register_ex()`

```c
static int plc_client_read_register_ex_nolock(PlcClient* client, uint32_t deviceType,
                                               uint16_t address, uint16_t* value) {
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        return -1;
    }
    
    size_t payloadLen = 1 + typeLen + 2;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) return -1;
    
    payload[0] = 0x01;  // NUM = 1
    memcpy(payload + 1, typeBytes, typeLen);
    payload[1 + typeLen] = (address >> 8) & 0xFF;
    payload[1 + typeLen + 1] = address & 0xFF;
    
    // Build frame, send, receive, parse...
}
```

### Purpose
- Reads a 16-bit value from any device type `(D, R, F, WX, WY, WM, WS, WT, WC, RT, RC)`.

### Parameters
| Parameter   | Type         | Description       |
|-------------|--------------|-------------------|
| `client`    | `PlcClient*` | Client instance   |
| `deviceType`| `uint32_t`   | Device type code  |
| `address`   | `uint16_t`   | Device address    |
| `value`     | `uint16_t*`  | Output: Read value|


### Return Value
- 0 - Success
- -1 - Error

### Supported Device Types
| Device | Code    | Description        |
|--------|---------|--------------------|
| `D`    | `0x44`  | Data register      |
| `R`    | `0x52`  | General register   |
| `F`    | `0x46`  | File register      |
| `WX`   | `0x5758`| Word input         |
| `WY`   | `0x5759`| Word output        |
| `WM`   | `0x574D`| Word internal      |
| `WS`   | `0x5753`| Word step          |
| `WT`   | `0x5754`| Word timer         |
| `WC`   | `0x5743`| Word counter       |
| `RT`   | `0x5254`| Retentive timer    |
| `RC`   | `0x5243`| Retentive counter  |

### Alignment
- `WX, WY, WM` require address to be a multiple of **16** (binary) / **8** (ASCII). Other devices have no alignment requirement. See Alignment Rule.

### Example
```c
uint16_t value;

// Read WS100 (Word Step)
if (plc_client_read_register_ex(client, 0x5753, 100, &value) == 0) {
    printf("WS100 = %d\n", value);
}

// Read RT50 (Retentive Timer)
if (plc_client_read_register_ex(client, 0x5254, 50, &value) == 0) {
    printf("RT50 = %d\n", value);
}
```

### Related Functions
- [`plc_client_write_register_ex()`](plc_client.md#plc_client_write_register_ex) - Write 16-bit device
- [`plc_client_read_register_32()`](plc_client.md#plc_client_read_register_32)- Read 32-bit device
- [`plc_client_read_registers_ex()`](plc_client.md#plc_client_read_registers_ex) - Batch read 16-bit devices

---
### `plc_client_write_register_ex`
```c
int plc_client_write_register_ex(PlcClient* client, uint32_t deviceType,uint16_t address, uint16_t value){
    if (!client) return -1;

        // Guard against 32-bit types
        if (get_device_data_size(deviceType, 0) == 4) {
            client->lastError = -1;
            strcpy(client->errorString, "32-bit device type requires write_register_32");
            return -1;
        }
}
```

### Purpose
- Writes a 16-bit value to any device type `(D, R, F, WY, WM, WS, WT, WC, RT, RC)`.

### Parameters
| Parameter   | Type         | Description       |
|-------------|--------------|-------------------|
| `client`    | `PlcClient*` | Client instance   |
| `deviceType`| `uint32_t`   | Device type code  |
| `address`   | `uint16_t`   | Device address    |
| `value`     | `uint16_t`   | Value to write    |


### Return Value
- 0 - Success
- -1 - Error

### Supported Writable Device Types
| Device | Code    | Description        |
|--------|---------|--------------------|
| `D`    | `0x44`  | Data register      |
| `R`    | `0x52`  | General register   |
| `F`    | `0x46`  | File register      |
| `WY`   | `0x5759`| Word output        |
| `WM`   | `0x574D`| Word internal      |
| `WS`   | `0x5753`| Word step          |
| `WT`   | `0x5754`| Word timer         |
| `WC`   | `0x5743`| Word counter       |
| `RT`   | `0x5254`| Retentive timer    |
| `RC`   | `0x5243`| Retentive counter  |


**Note**: **WX (Word Input) is read-only.*

### Alignment
- `WY` and `WM` require aligned addresses (**16** binary / **8** ASCII). See Alignment Rule

### Example
```c
// Write to WS200
if (plc_client_write_register_ex(client, 0x5753, 200, 5678) == 0) {
    printf("WS200 = 5678 written\n");
}

// Write to RT50 (Retentive Timer)
if (plc_client_write_register_ex(client, 0x5254, 50, 1234) == 0) {
    printf("RT50 = 1234 written\n");
}
```

### Related Functions
- [`plc_client_read_register_ex()`](plc_client.md#plc_client_read_register_ex) - Read 16-bit device
- [`plc_client_write_register_32()`](plc_client.md#plc_client_write_register_32) - Write 32-bit device

---
### `plc_client_read_register_32`
- The function uses NUM = 0x02 (two 16-bit registers) and combines them into a 32-bit value:
    - High word first, then low word
    - Result: `(highReg << 16) | lowReg`

```c
int plc_client_read_register_32(PlcClient* client, uint32_t deviceType,uint16_t address, uint32_t* value){
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}
```

### Purpose
- Reads a 32-bit value from any 32-bit device type `(DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)`.

### Parameters
| Parameter   | Type         | Description       |
|-------------|--------------|-------------------|
| `client`    | `PlcClient*` | Client instance   |
| `deviceType`| `uint32_t`   | Device type code  |
| `address`   | `uint16_t`   | Device address    |
| `value`     | `uint32_t*`  | Output: Read value|


### Return Value
- 0 - Success
- -1 - Error

### Supported 32-bit Device Types
| Device | Code     | Description              |
|--------|----------|--------------------------|
| `DD`   | `0x4444` | Double data              |
| `DR`   | `0x4452` | Double register          |
| `DF`   | `0x4446` | Double file              |
| `DWX`  | `0x445758` | Double word input      |
| `DWY`  | `0x445759` | Double word output     |
| `DWM`  | `0x44574D` | Double word internal   |
| `DWS`  | `0x445753` | Double word step       |
| `DWT`  | `0x445754` | Double word timer      |
| `DWC`  | `0x445743` | Double word counter    |
| `DRT`  | `0x445254` | Double retentive timer |
| `DRC`  | `0x445243` | Double retentive counter|

### Behaviour note — ASCII wire semantics
- On the **ASCII build**, 32-bit reads use `CMD 46H` with `NUM=01` on the literal `DDn / DRn / DFn / DWXn` … address. NUM counts elements of the named type — one `DD` element is already 32 bits (8 hex chars). This differs from the binary build, which sends NUM=02 on the same DDn address (two 16-bit word reads, combined high-word-first). Both paths produce identical results — the difference is only on the wire and is handled transparently by `plc_client.c`.

### Alignment
- `DWX`, `DWY`, `DWM` require aligned addresses (32 binary / 16 ASCII). `DD`, `DR`, `DF`, `DWS`, `DWT`, `DWC`, `DRT`, `DRC` have no alignment requirement. See Alignment Rule.

### Example
```c
uint32_t value;

// Read DD100
if (plc_client_read_register_32(client, 0x4444, 100, &value) == 0) {
    printf("DD100 = %u (0x%08X)\n", value, value);
}

// Read DR200
if (plc_client_read_register_32(client, 0x4452, 200, &value) == 0) {
    printf("DR200 = %u (0x%08X)\n", value, value);
}
```

### Related Functions
- [`plc_client_write_register_32()`](plc_client.md#plc_client_write_register_32) - Write 32-bit device
- [`plc_client_read_register_ex()`](plc_client.md#plc_client_read_register_ex) - Read 16-bit device
- [`plc_client_read_registers_32()`](plc_client.md#plc_client_read_registers_32) - Batch read 32-bit devices

---
### `plc_client_write_register_32()`

- The function splits the 32-bit value into two 16-bit registers:
    - High word: (value >> 16) & 0xFFFF
    - Low word: value & 0xFFFF

```c
int plc_client_write_register_32(PlcClient* client, uint32_t deviceType,uint16_t address, uint32_t value){
    if (!client) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

}
```

### Purpose
- Writes a 32-bit value to any 32-bit device type `(DD, DR, DF, DWY, DWM, DWS, DWT, DWC, DRT, DRC)`.

### Parameters
| Parameter   | Type         | Description       |
|-------------|--------------|-------------------|
| `client`    | `PlcClient*` | Client instance   |
| `deviceType`| `uint32_t`   | Device type code  |
| `address`   | `uint16_t`   | Device address    |
| `value`     | `uint32_t`   | Value to write    |

### Return Value
- 0 - Success
- -1 - Error

### Supported Writable 32-bit Device Types
| Device | Code     | Description              |
|--------|----------|--------------------------|
| `DD`   | `0x4444` | Double data              |
| `DR`   | `0x4452` | Double register          |
| `DF`   | `0x4446` | Double file              |
| `DWY`  | `0x445759` | Double word output     |
| `DWM`  | `0x44574D` | Double word internal   |
| `DWS`  | `0x445753` | Double word step       |
| `DWT`  | `0x445754` | Double word timer      |
| `DWC`  | `0x445743` | Double word counter    |
| `DRT`  | `0x445254` | Double retentive timer |
| `DRC`  | `0x445243` | Double retentive counter|

**Note**: **DWX (Double Word Input) is read-only.*

### Behaviour note — ASCII wire semantics
- On the **ASCII build**, writes use `CMD 47H` with `NUM=01` + the literal `DDn / DRn / DFn` … address + 8 hex chars (high-word first, then low-word). On the binary build, NUM=02 + address + 4 bytes (low-word first, then high-word) is used. Both are handled internally — callers pass (`deviceType, address, uint32_t`) in both builds.

### Alignment
- `DWY` and `DWM` require aligned addresses (**32 binary** / **16 ASCII**). See Alignment Rule.

### Example
```c
// Write to DD300
if (plc_client_write_register_32(client, 0x4444, 300, 0x12345678) == 0) {
    printf("DD300 = 0x12345678 written\n");
}

// Write to DR400 (Double Register)
if (plc_client_write_register_32(client, 0x4452, 400, 0xAABBCCDD) == 0) {
    printf("DR400 = 0xAABBCCDD written\n");
}
```

### Related Functions
- [`plc_client_read_register_32()`](plc_client.md#plc_client_read_register_32) - Read 32-bit device
- [`plc_client_write_register_ex()`](plc_client.md#plc_client_write_register_ex) - Write 16-bit device
---

### `plc_client_read_registers_ex()`

```c
int plc_client_read_registers_ex(PlcClient* client, uint32_t deviceType,uint16_t startAddress, uint16_t count,uint16_t* values){
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}
```

### Purpose
- Batch reads multiple 16-bit values from any device type in a single request.

### Parameters
| Parameter     | Type         | Description                  |
|---------------|--------------|------------------------------|
| `client`      | `PlcClient*` | Client instance              |
| `deviceType`  | `uint32_t`   | Device type code             |
| `startAddress`| `uint16_t`   | Starting address             |
| `count`       | `uint16_t`   | Number of values to read (1-64) |
| `values`      | `uint16_t*`  | Output: Array of values      |

### Return Value
- 0 - Success
- -1 - Error

### Alignment
- `WX, WY, WM`: `startAddress` must be aligned. See Alignment Rule.

### Example
```c
uint16_t values[5];

// Batch read WS100-WS104
if (plc_client_read_registers_ex(client, 0x5753, 100, 5, values) == 0) {
    for (int i = 0; i < 5; i++) {
        printf("WS%d = %d\n", 100 + i, values[i]);
    }
}
```

### Related Functions
- [`plc_client_write_registers_ex()`](plc_client.md#plc_client_write_registers_ex) - Batch write 16-bit devices
- [`plc_client_read_registers_32()`](plc_client.md#plc_client_read_registers_32) - Batch read 32-bit devices
---

### `plc_client_write_registers_ex`

```c
int plc_client_write_registers_ex(PlcClient* client, uint32_t deviceType,uint16_t startAddress, uint16_tcount,const uint16_t* values){
    if (!client || !values || count == 0 || count > 64) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

}
```

### Purpose
- Batch writes multiple 16-bit values to any device type in a single request.

### Parameters
| Parameter     | Type            | Description                  |
|---------------|-----------------|------------------------------|
| `client`      | `PlcClient*`    | Client instance              |
| `deviceType`  | `uint32_t`      | Device type code             |
| `startAddress`| `uint16_t`      | Starting address             |
| `count`       | `uint16_t`      | Number of values to write (1-64)|
| `values`      | `const uint16_t*` | Array of values to write    |


### Return Value
- `0` - Success
- `-1` - Error

### Alignment
- `WY, WM`: `startAddress` must be aligned. See Alignment Rule.

### Example
```c
uint16_t values[3] = {111, 222, 333};

// Batch write to WS200-WS202
if (plc_client_write_registers_ex(client, 0x5753, 200, 3, values) == 0) {
    printf("WS200-WS202 written\n");
}
```

### Related Functions
- [`plc_client_read_registers_ex()`](plc_client.md#plc_client_read_registers_ex) - Batch read 16-bit devices
- [`plc_client_write_registers_32()`](plc_client.md#plc_client_write_registers_32) - Batch write 32-bit devices

---
### `plc_client_read_registers_32()`
- The function uses `NUM = count * 2` (each 32-bit value uses 2 registers).
```c
int plc_client_read_registers_32(PlcClient* client, uint32_t deviceType,uint16_t startAddress, uint16_t count, uint32_t* values){
    if (!client || !values || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}
```

### Purpose
- Batch reads multiple 32-bit values from any 32-bit device type in a single request.

### Parameters
| Parameter     | Type         | Description                     |
|---------------|--------------|---------------------------------|
| `client`      | `PlcClient*` | Client instance                 |
| `deviceType`  | `uint32_t`   | Device type code                |
| `startAddress`| `uint16_t`   | Starting address                |
| `count`       | `uint16_t`   | Number of values to read (1-32) |
| `values`      | `uint32_t*`  | Output: Array of values        

### Return Value
- 0 - Success
- -1 - Error

### Alignment
- `DWX, DWY, DWM`: `startAddress` must be aligned (**32** binary / **16** ASCII). See Alignment Rule.

### Example
```c
uint32_t values[4];

// Batch read DD100-DD103
if (plc_client_read_registers_32(client, 0x4444, 100, 4, values) == 0) {
    for (int i = 0; i < 4; i++) {
        printf("DD%d = %u (0x%08X)\n", 100 + i, values[i], values[i]);
    }
}
```

### Related Functions
- [`plc_client_write_registers_32()`](plc_client.md#plc_client_write_registers_32) - Batch write 32-bit devices
- [`plc_client_read_registers_ex()`](plc_client.md#plc_client_read_registers_ex) - Batch read 16-bit devices
- [`plc_client_read_register_32()`](plc_client.md/#plc_client_read_register_32) - Single 32-bit read
---

### `plc_client_write_registers_32()`

```c
int plc_client_write_registers_32(PlcClient* client, uint32_t deviceType,uint16_t startAddress, uint16_t count,const uint32_t* values){
    if (!client || !values || count == 0 || count > 32) return -1;
    
    EnterCriticalSection(&client->mutex);
    
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t typeBytes[4];
    int typeLen = get_device_type_bytes(deviceType, typeBytes);
    if (typeLen < 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Unknown device type");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }

}

```
### Purpose
- Batch writes multiple 32-bit values to any 32-bit device type in a single request.

### Parameters
| Parameter     | Type            | Description                     |
|---------------|-----------------|---------------------------------|
| `client`      | `PlcClient*`    | Client instance                 |
| `deviceType`  | `uint32_t`      | Device type code                |
| `startAddress`| `uint16_t`      | Starting address                |
| `count`       | `uint16_t`      | Number of values to write (1-32)|
| `values`      | `const uint32_t*` | Array of values to write       |


### Return Value
- 0 - Success
- -1 - Error


### Example
```c
uint32_t values[3] = {0x11111111, 0x22222222, 0x33333333};

// Batch write to DD200-DD202
if (plc_client_write_registers_32(client, 0x4444, 200, 3, values) == 0) {
    printf("DD200-DD202 written\n");
}
```

### Related Functions
- [`plc_client_read_registers_32()`](plc_client.md#plc_client_read_registers_32) - Batch read 32-bit devices
- [`plc_client_write_registers_ex()`](plc_client.md#plc_client_write_registers_ex) - Batch write 16-bit devices
- [`plc_client_write_register_32()`](plc_client.md/#plc_client_write_register_32) - Single 32-bit write

---
### `plc_client_read_discrete_single()`
```c
int plc_client_read_discrete_single(PlcClient* client, uint8_t deviceType,
                                     uint16_t address, uint8_t* value) {
    return plc_client_read_discrete_batch(client, deviceType, address, 1, value);
}
```

### Purpose
- Reads a single discrete (bit) value from any bit device type (X, Y, M, S, T, C).

### Parameters
| Parameter   | Type         | Description             |
|-------------|--------------|-------------------------|
| `client`    | `PlcClient*` | Client instance         |
| `deviceType`| `uint8_t`    | Device type code        |
| `address`   | `uint16_t`   | Device address          |
| `value`     | `uint8_t*`   | Output: 0 (OFF) or 1 (ON) |

### Return Value
- 0 - Success
- -1 - Error

### Supported Bit Device Types
| Device | Code   | Description      |
|--------|--------|------------------|
| `X`    | `0x58` | Input            |
| `Y`    | `0x59` | Output           |
| `M`    | `0x4D` | Internal relay   |
| `S`    | `0x53` | Step relay       |
| `T`    | `0x54` | Timer contact    |
| `C`    | `0x43` | Counter contact  |

### Example
```c
uint8_t value;

// Read X0 (Input)
if (plc_client_read_discrete_single(client, 0x58, 0, &value) == 0) {
    printf("X0 = %d (%s)\n", value, value ? "ON" : "OFF");
}

// Read Y10 (Output)
if (plc_client_read_discrete_single(client, 0x59, 10, &value) == 0) {
    printf("Y10 = %d (%s)\n", value, value ? "ON" : "OFF");
}
```

### Related Functions
- [`plc_client_write_discrete_single()`](plc_client.md#plc_client_write_discrete_single) - Write single bit
- [`plc_client_read_discrete_batch()`](plc_client.md#plc_client_read_discrete_batch) - Batch read bits

---
### `plc_client_write_discrete_single()`
```c
int plc_client_write_discrete_single(PlcClient* client, uint8_t deviceType,
                                      uint16_t address, uint8_t value) {
    return plc_client_write_discrete_batch(client, deviceType, address, 1, &value);
}
```

### Purpose
- Writes a single discrete (bit) value to any writable bit device type (Y, M, S, T, C).

### Parameters
| Parameter   | Type         | Description        |
|-------------|--------------|--------------------|
| `client`    | `PlcClient*` | Client instance    |
| `deviceType`| `uint8_t`    | Device type code   |
| `address`   | `uint16_t`   | Device address     |
| `value`     | `uint8_t`    | 0 (OFF) or 1 (ON)  |

### Return Value
- 0 - Success
- -1 - Error

### Supported Writable Bit Device Types
| Device | Code   | Description      |
|--------|--------|------------------|
| `Y`    | `0x59` | Output           |
| `M`    | `0x4D` | Internal relay   |
| `S`    | `0x53` | Step relay       |
| `T`    | `0x54` | Timer contact    |
| `C`    | `0x43` | Counter contact  |

**Note**: **X (Input) is read-only.*

### Example
```c
// Write Y10 = ON
if (plc_client_write_discrete_single(client, 0x59, 10, 1) == 0) {
    printf("Y10 = ON written\n");
}

// Write M100 = OFF
if (plc_client_write_discrete_single(client, 0x4D, 100, 0) == 0) {
    printf("M100 = OFF written\n");
}
```

### Related Functions
- [`plc_client_read_discrete_single()`](plc_client.md#plc_client_read_discrete_single) - Read single bit
- [`plc_client_write_discrete_batch()`](plc_client.md#plc_client_write_discrete_batch) - Batch write bits
---

### `plc_client_read_discrete_batch()`
```c
int plc_client_read_discrete_batch(PlcClient* client, uint8_t deviceType,uint16_t startAddress, uint16_t count, uint8_t* values){
    uint8_t payload[4];
    payload[0] = (uint8_t)count;
    payload[1] = deviceType;
    payload[2] = (startAddress >> 8) & 0xFF;
    payload[3] = startAddress & 0xFF;
    
    uint8_t* frame = NULL;

}
```

### Purpose
- Batch reads multiple discrete (bit) values from any bit device type in a single request.

### Parameters
| Parameter     | Type        | Description                          |
|---------------|-------------|--------------------------------------|
| client        | PlcClient*  | Client instance                      |
| deviceType    | uint8_t     | Device type code                     |
| startAddress  | uint16_t    | Starting address                     |
| count         | uint16_t    | Number of bits to read (1-256)       |
| values        | uint8_t*    | Output: Array of bit values (0 or 1) |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
uint8_t values[8];

// Read Y0-Y7
if (plc_client_read_discrete_batch(client, 0x59, 0, 8, values) == 0) {
    printf("Y0-Y7: ");
    for (int i = 0; i < 8; i++) {
        printf("%d", values[i]);
    }
    printf("\n");
}
```

### Related Functions
- [`plc_client_write_discrete_batch()`](plc_client.md#plc_client_write_discrete_batch) - Batch write bits
- [`plc_client_read_discrete_single()`](plc_client.md#plc_client_read_discrete_single) - Read single bit

---
### `plc_client_write_discrete_batch()`
```c
int plc_client_write_discrete_batch(PlcClient* client, uint8_t deviceType,uint16_t startAddress, uint16_t count,const uint8_t* values){
    size_t payloadLen = 4 + count;
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}

```

### Purpose
- Batch writes multiple discrete (bit) values to any writable bit device type in a single request.

### Parameters
| Parameter     | Type            | Description                          |
|---------------|-----------------|--------------------------------------|
| client        | PlcClient*      | Client instance                      |
| deviceType    | uint8_t         | Device type code                     |
| startAddress  | uint16_t        | Starting address                     |
| count         | uint16_t        | Number of bits to write (1-256)      |
| values        | const uint8_t*  | Array of bit values (0 or 1)         |


### Return Value
- 0 - Success
- -1 - Error

### Example
```c
uint8_t pattern[8] = {1, 0, 1, 0, 1, 0, 1, 0};

// Write pattern to Y0-Y7
if (plc_client_write_discrete_batch(client, 0x59, 0, 8, pattern) == 0) {
    printf("Pattern written to Y0-Y7\n");
}
```

### Related Functions
- [`plc_client_read_discrete_batch()`](plc_client.md#plc_client_read_discrete_batch) - Batch read bits
- [`plc_client_write_discrete_single()`](plc_client.md#plc_client_write_discrete_single) - Write single bit

---
### `plc_client_get_system_status()`
```c
int plc_client_get_system_status(PlcClient* client, PlcSystemStatus* status){
    if (!plc_client_is_connected(client)) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    uint8_t* frame = NULL;
}
```

### Purpose
- Reads the PLC system status using command 40H. Returns information about RUN/STOP state, battery, SD card, etc.

### Parameters
| Parameter | Type             | Description                  |
|-----------|------------------|------------------------------|
| client    | PlcClient*       | Client instance              |
| status    | PlcSystemStatus* | Output: System status structure |


### Return Value
- 0 - Success
- -1 - Error

### Protocol behaviour
- **Binary build**: sends `CMD 40H`; reads a 3-byte status payload — the first byte carries the flag bits listed below.

- **ASCII build**: sends `CMD 40H`; reads a 6-hex-char payload (`"290000"` etc.) — the first two hex chars are parsed as byte-0 and map to the same flag bits.

### Status Fields
| Field              | Bit | Description                  |
|--------------------|-----|------------------------------|
| isRunning          | 0   | 1=RUN, 0=STOP                |
| batteryLow         | 1   | 1=Battery low warning        |
| checksumError      | 2   | 1=Ladder checksum error      |
| memoryCardPresent  | 3   | 1=SD card present            |
| watchdogTimeout    | 4   | 1=WDT timeout                |
| idSet              | 5   | 1=ID configured              |
| emergencyStop      | 6   | 1=Emergency stop active      |
| reserved           | 7   | Reserved                     |

### Example
```c
PlcSystemStatus status;
if (plc_client_get_system_status(client, &status) == 0) {
    printf("RUN: %s\n", status.isRunning ? "RUNNING" : "STOPPED");
    printf("Battery Low: %s\n", status.batteryLow ? "WARNING" : "OK");
    printf("SD Card: %s\n", status.memoryCardPresent ? "Present" : "None");
    printf("WDT: %s\n", status.watchdogTimeout ? "TIMEOUT" : "OK");
}
```

### Related Functions
- [`plc_client_set_run_stop()`](plc_client.md#plc_client_set_run_stop) - Control RUN/STOP
---

### `plc_client_set_run_stop()`
```c
int plc_client_set_run_stop(PlcClient* client, uint8_t run){
    uint8_t payload[1];
    payload[0] = run ? 0x01 : 0x00;
    
    uint8_t* frame = NULL;
    int frameLen = fatek_build_query(client->params.stationId, 
                                      CMD_RUN_STOP, 
                                      payload, 1, &frame);
}
```

### Purpose
- Controls PLC execution state (RUN or STOP) using command `41H`.

### Parameters
| Parameter | Type       | Description           |
|-----------|------------|-----------------------|
| client    | PlcClient* | Client instance       |
| run       | uint8_t    | 1=RUN, 0=STOP         |


### Return Value
- 0 - Success
- -1 - Error

### ⚠️ Warning
- Use this function with caution! Stopping a PLC will halt program execution, which may affect connected machinery.

### Protocol behaviour
- `Binary`: payload is a single byte (`0x01` = RUN, `0x00` = STOP).
- `ASCII`: payload is the single character `"1"` (RUN) or `"0"`(STOP).

### Example
```c
// Stop PLC
if (plc_client_set_run_stop(client, 0) == 0) {
    printf("PLC STOPPED\n");
}

// Run PLC
if (plc_client_set_run_stop(client, 1) == 0) {
    printf("PLC RUNNING\n");
}
```

### Related Functions
- [`plc_client_get_system_status()`](plc_client.md#plc_client_get_system_status) - Read current state

---
### `plc_client_control_discrete()`
```c
int plc_client_control_discrete(PlcClient* client, uint8_t deviceType, uint16_t address, uint8_t action){
    uint8_t payload[4];
    payload[0] = action;
    payload[1] = deviceType;
    payload[2] = (address >> 8) & 0xFF;
    payload[3] = address & 0xFF;


    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}
```
### Purpose
- Performs single discrete control operations (ENABLE, DISABLE, SET, RESET) using command `42H`.

### Parameters
| Parameter   | Type       | Description       |
|-------------|------------|-------------------|
| client      | PlcClient* | Client instance   |
| deviceType  | uint8_t    | Device type code  |
| address     | uint16_t   | Device address    |
| action      | uint8_t    | Control action    |

### Return Value
- `0` - Success
- `-1` - Error

### Control Actions
| Action            | Value | Description            |
|-------------------|-------|------------------------|
| DISCRETE_DISABLE  | 0x01  | Force OFF (disabled)   |
| DISCRETE_ENABLE   | 0x02  | Force ON (enabled)     |
| DISCRETE_SET      | 0x03  | Set (toggle)           |
| DISCRETE_RESET    | 0x04  | Reset                  |

### Protocol behaviour
- `Binary`: 4-byte payload `[action][deviceType][addrH][addrL]`.

- `ASCII`: text payload `"%02X%s%04d"` — action byte in hex, then prefix string, then zero-padded 4-digit address.

### Example
```c
// Enable Y10 (Force ON)
if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_ENABLE) == 0) {
    printf("Y10 ENABLED\n");
}

// Disable Y10 (Force OFF)
if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_DISABLE) == 0) {
    printf("Y10 DISABLED\n");
}

// Set Y10 (Toggle)
if (plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET) == 0) {
    printf("Y10 SET\n");
}
```

### Related Functions
- [`plc_client_read_enable_status()`](plc_client.md#plc_client_read_enable_status) - Read enable/disable status

---
### `plc_client_read_enable_status()`
```c
int plc_client_read_enable_status(PlcClient* client, uint8_t deviceType,uint16_t startAddress, uint16_t count,uint8_t* enabled){

    if (error != ERR_NO_ERROR) {
        client->lastError = error;
        strcpy(client->errorString, fatek_error_string(error));
        if (data) free(data);
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    for (int i = 0; i < count && i < (int)dataLen; i++) {
        enabled[i] = (data[i] == 0x00) ? 1 : 0;
    }
}
```

### Purpose
- Reads the `ENABLE/DISABLE` status of discrete points using command 43H.

### Parameters
| Parameter    | Type       | Description                          |
|--------------|------------|--------------------------------------|
| client       | PlcClient* | Client instance                      |
| deviceType   | uint8_t    | Device type code                     |
| startAddress | uint16_t   | Starting address                     |
| count        | uint16_t   | Number of points to read (1-256)     |
| enabled      | uint8_t*   | Output: 1=ENABLED, 0=DISABLED        |

### Return Value
- 0 - Success
- -1 - Error

### ❗Important Note
- Enable status is different from ON/OFF status:
    - ENABLE (1): Point is active and controllable
    - DISABLE (0): Point is inactive (forced OFF)
    - ON/OFF (CMD 44H): Actual output state

### Protocol behaviour
- **Binary**: response is a byte array where `0x00` = ENABLED, non-zero = DISABLED.

- **ASCII**: response is a text array where '0' = ENABLED, '1' = DISABLED. The API normalises to `1=ENABLED / 0=DISABLED` in both builds.

### Example
```c
uint8_t enabled[8];

// Read enable status for Y0-Y7
if (plc_client_read_enable_status(client, 0x59, 0, 8, enabled) == 0) {
    for (int i = 0; i < 8; i++) {
        printf("Y%d: %s\n", i, enabled[i] ? "ENABLED" : "DISABLED");
    }
}
```

### Related Functions
- [`plc_client_control_discrete()`](plc_client.md#plc_client_control_discrete) - Control enable/disable

---
### `plc_client_loopback_test()`
```c
int plc_client_loopback_test(PlcClient* client, const uint8_t* testData,size_t dataLen, uint8_t* response, size_t* responseLen){
    
    uint8_t recvBuffer[512];
    size_t received = 0;
    if (transport_receive(client, recvBuffer, sizeof(recvBuffer), &received) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    if (received >= 6) {
        if (recvBuffer[0] != FATEK_RESPONSE_HEADER || recvBuffer[1] != FATEK_PROTOCOL_ID) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        
        uint16_t respPayloadLen = (recvBuffer[2] << 8) | recvBuffer[3];
        size_t dataOffset = 6;
        
        if (received > dataOffset && respPayloadLen >= 2) {
            size_t expectedDataLen = respPayloadLen - 2;
            size_t copyLen = (expectedDataLen < dataLen) ? expectedDataLen : dataLen;
            
            if (dataOffset + copyLen <= received) {
                memcpy(response, recvBuffer + dataOffset, copyLen);
                *responseLen = copyLen;
                
                if (copyLen == dataLen && memcmp(testData, response, copyLen) == 0) {
                    LeaveCriticalSection(&client->mutex);
                    return 0;
                }
            }
        }
    }
}
```

### Purpose
- Performs a loopback test using command `4EH`. The PLC echoes back the sent data for communication verification.

### Parameters
| Parameter   | Type           | Description                       |
|-------------|----------------|-----------------------------------|
| client      | PlcClient*     | Client instance                   |
| testData    | const uint8_t* | Data to send to PLC               |
| dataLen     | size_t         | Length of test data (1-256)       |
| response    | uint8_t*       | Output: Buffer for echoed data    |
| responseLen | size_t*        | Output: Length of received data   |

### Return Value
- 0 - Success (data matches)
- -1 - Error or data mismatch

### Example
```c
uint8_t sendData[] = "Hello PLC!";
uint8_t recvData[256];
size_t recvLen;

if (plc_client_loopback_test(client, sendData, sizeof(sendData), 
                              recvData, &recvLen) == 0) {
    printf("Loopback PASSED! Received: %.*s\n", (int)recvLen, recvData);
} else {
    printf("Loopback FAILED\n");
}
```

### Related Functions
- None (standalone diagnostic)

---
### `plc_client_random_read()`
```c
int plc_client_random_read(PlcClient* client, const RandomReadItem* items, uint16_t count, RandomReadResult* results){
    // Calculate payload size: NUM(1) + sum of (TYPE bytes + ADDR(2)) for each item
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random read");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        payloadLen += typeLen + 2;
    }
    
}
```
### Purpose
- Performs random mixed read using command 48H. Reads multiple non-contiguous items of different types in a single request.

### Parameters
| Parameter | Type                  | Description                |
|-----------|-----------------------|----------------------------|
| client    | PlcClient*            | Client instance            |
| items     | const RandomReadItem* | Array of items to read     |
| count     | uint16_t              | Number of items (1-64)     |
| results   | RandomReadResult*     | Output: Read results       |

### Data Structures
```c
typedef struct {
    uint32_t deviceType;  // Device type code
    uint16_t address;     // Device address
    uint8_t isBit;        // 1=bit, 0=register
} RandomReadItem;

typedef struct {
    uint8_t success;      // 1=success, 0=failed
    uint8_t errorCode;    // Error code if failed
    uint32_t value;       // Read value
} RandomReadResult;
```

> **Notes — ASCII build**
The FATEK ASCII protocol does not implement the binary `CMD 48H` "mixed random read in one frame" semantics identically. In the ASCII build, `plc_client_random_read()` iterates the item list and emits one `CMD 44H`(per bit) or `CMD 46H` (per register) per item. Result layout in `results[]` is identical — `success / errorCode / value` — so callers are unaffected. Only the wire traffic differs (multiple frames instead of one).

### Example
```c
RandomReadItem items[4];
items[0] = (RandomReadItem){0x44, 100, 0};     // D100
items[1] = (RandomReadItem){0x4D, 50, 1};      // M50
items[2] = (RandomReadItem){0x4444, 200, 0};   // DD200
items[3] = (RandomReadItem){0x59, 10, 1};      // Y10

RandomReadResult results[4];

if (plc_client_random_read(client, items, 4, results) == 0) {
    printf("D100 = %u\n", results[0].value);
    printf("M50 = %u (%s)\n", results[1].value, 
           results[1].value ? "ON" : "OFF");
    printf("DD200 = %u (0x%08X)\n", results[2].value, results[2].value);
    printf("Y10 = %u (%s)\n", results[3].value, 
           results[3].value ? "ON" : "OFF");
}
```
### Related Functions
- [`plc_client_random_write()`](plc_client.md#plc_client_random_write) - Random mixed write

---
### `plc_client_random_write()`
```c
int plc_client_random_write(PlcClient* client, const RandomWriteItem* items, uint16_t count){
    // Calculate payload size: NUM(1) + sum of (TYPE bytes + ADDR(2) + DATA size) for each item
    size_t payloadLen = 1;
    for (int i = 0; i < count; i++) {
        uint8_t typeBytes[4];
        int typeLen = get_device_type_bytes(items[i].deviceType, typeBytes);
        if (typeLen < 0) {
            client->lastError = -1;
            strcpy(client->errorString, "Unknown device type in random write");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        int dataSize = get_device_data_size(items[i].deviceType, items[i].isBit);
        payloadLen += typeLen + 2 + dataSize;
    }
    
    uint8_t* payload = (uint8_t*)malloc(payloadLen);
    if (!payload) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
}
```
### Purpose
- Performs random mixed write using command `49H`. Writes multiple non-contiguous items of different types in a single request.

### Parameters
| Parameter | Type                   | Description                |
|-----------|------------------------|----------------------------|
| client    | PlcClient*             | Client instance            |
| items     | const RandomWriteItem* | Array of items to write    |
| count     | uint16_t               | Number of items (1-32)     |

### Data Structure
```c
typedef struct {
    uint32_t deviceType;  // Device type code
    uint16_t address;     // Device address
    uint8_t isBit;        // 1=bit, 0=register
    uint32_t value;       // Value to write
} RandomWriteItem;
```

> **Notes — ASCII build**
Like `plc_client_random_read()`, the ASCII build emits one `CMD 45H` (per bit) or `CMD 47H`(per register) per item. The caller sees the same all-or-nothing semantics — the first failure aborts the call and returns `-1`.

### Example
```c
RandomWriteItem items[4];
items[0] = (RandomWriteItem){0x44, 300, 0, 12345};     // D300=12345
items[1] = (RandomWriteItem){0x4D, 100, 1, 1};         // M100=ON
items[2] = (RandomWriteItem){0x59, 20, 1, 0};          // Y20=OFF
items[3] = (RandomWriteItem){0x4444, 400, 0, 0x12345678}; // DD400

if (plc_client_random_write(client, items, 4) == 0) {
    printf("All items written in ONE request!\n");
}
```
### Related Functions
- [`plc_client_random_read()`](plc_client.md#plc_client_random_read) - Random mixed read

---

### `plc_client_read_typed()`

```c
int plc_client_read_typed(PlcClient* client, const char* address, DataType type, void* outValue){

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            if (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) {
                *(uint8_t*)outValue = bitValue;
            } else {
                *(uint16_t*)outValue = bitValue;
            }
        }
    }
}
```
### Purpose
- Reads a value from any device type with automatic type conversion.

### Parameters
| Parameter | Type       | Description                                |
|-----------|------------|--------------------------------------------|
| client    | PlcClient* | Client instance                            |
| address   | const char*| String address (e.g., "D100", "DD200")     |
| type      | DataType   | Data type for conversion                   |
| outValue  | void*      | Output: Converted value                    |

### Return Value
- 0 - Success
- -1 - Error

### Supported Data Types
| Type            | Size    | Description          |
|-----------------|---------|----------------------|
| DATA_TYPE_BIT   | 1 byte  | Boolean (0 or 1)     |
| DATA_TYPE_BYTE  |	1 byte	| 8-bit unsigned       |
| DATA_TYPE_WORD  | 2 bytes | 16-bit unsigned      |
| DATA_TYPE_INT   | 2 bytes | 16-bit signed        |
| DATA_TYPE_DWORD | 4 bytes | 32-bit unsigned      |
| DATA_TYPE_DINT  | 4 bytes | 32-bit signed        |
| DATA_TYPE_FLOAT | 4 bytes | IEEE 754 float       |
| DATA_TYPE_BCD	  | 2 bytes	|Binary Coded Decimal  |
| DATA_TYPE_AUTO  |  	—	|Auto-detect from the address |

### Alignment
- If the address refers to `WX, WY, WM, DWX, DWY, DWM,` it must be aligned. See Alignment Rule.

### Example
```c
// Read D100 as WORD
uint16_t wordVal;
plc_client_read_typed(client, "D100", DATA_TYPE_WORD, &wordVal);

// Read DD200 as DWORD
uint32_t dwordVal;
plc_client_read_typed(client, "DD200", DATA_TYPE_DWORD, &dwordVal);

// Read DR300 as FLOAT
float floatVal;
plc_client_read_typed(client, "DR300", DATA_TYPE_FLOAT, &floatVal);

// Read Y10 as BIT
uint8_t bitVal;
plc_client_read_typed(client, "Y10", DATA_TYPE_BIT, &bitVal);
```

### Related Functions
- [`plc_client_write_typed()`](plc_client.md#plc_client_write_typed) - Write with type conversion

---
### `plc_client_write_typed()`
```c
int plc_client_write_typed(PlcClient* client, const char* address, DataType type, const void* value){

    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue = (type == DATA_TYPE_BIT || type == DATA_TYPE_AUTO) ? 
                           *(uint8_t*)value : (*(uint16_t*)value != 0);
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, bitValue);
    }
}
```

### Purpose
- Writes a value to any device type with automatic type conversion.

### Parameters
| Parameter | Type       | Description                                |
|-----------|------------|--------------------------------------------|
| client    | PlcClient* | Client instance                            |
| address   | const char*| String address (e.g., "D100", "DD200")     |
| type      | DataType   | Data type for conversion                   |
| value     | const void*| Value to write                             |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
// Write WORD to D100
uint16_t wordVal = 12345;
plc_client_write_typed(client, "D100", DATA_TYPE_WORD, &wordVal);

// Write DWORD to DD200
uint32_t dwordVal = 0x12345678;
plc_client_write_typed(client, "DD200", DATA_TYPE_DWORD, &dwordVal);

// Write FLOAT to DR300
float floatVal = 3.14159f;
plc_client_write_typed(client, "DR300", DATA_TYPE_FLOAT, &floatVal);

// Write BIT to Y10
uint8_t bitVal = 1;
plc_client_write_typed(client, "Y10", DATA_TYPE_BIT, &bitVal);
```

### Related Functions
- [`plc_client_read_typed()`](plc_client.md#plc_client_read_typed) - Read with type conversion

---
### `plc_client_read_string()`
```c
int plc_client_read_string(PlcClient* client, const char* address, uint32_t* value){

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        uint8_t bitValue;
        result = plc_client_read_discrete_single(client, (uint8_t)deviceType, addr, &bitValue);
        if (result == 0) {
            *value = bitValue;
        }
    }
}
```
### Purpose
- Reads a value from any device type using a string address. Returns the value as a 32-bit unsigned integer.

### Parameters
| Parameter | Type       | Description                                |
|-----------|------------|--------------------------------------------|
| client    | PlcClient* | Client instance                            |
| address   | const char*| String address (e.g., "D100", "DD200")     |
| value     | uint32_t*  | Output: Read value                         |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
uint32_t value;

// Read D100
if (plc_client_read_string(client, "D100", &value) == 0) {
    printf("D100 = %u\n", value);
}

// Read DD200
if (plc_client_read_string(client, "DD200", &value) == 0) {
    printf("DD200 = %u (0x%08X)\n", value, value);
}

// Read WS100
if (plc_client_read_string(client, "WS100", &value) == 0) {
    printf("WS100 = %u\n", value);
}
```

### Related Functions
- [`plc_client_write_string()](plc_client.md#plc_client_write_string) - Write via string address

---
### `plc_client_write_string()`
```c
int plc_client_write_string(PlcClient* client, const char* address, uint32_t value){

    uint32_t deviceType;
    uint16_t addr;
    int isBit;
    
    if (parse_plc_address_string(address, &deviceType, &addr, &isBit) != 0) {
        client->lastError = -1;
        strcpy(client->errorString, "Invalid address format");
        LeaveCriticalSection(&client->mutex);
        return -1;
    }
    
    int result = -1;
    
    if (isBit) {
        if (value > 1) {
            client->lastError = -1;
            strcpy(client->errorString, "Bit device value must be 0 or 1");
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
        result = plc_client_write_discrete_single(client, (uint8_t)deviceType, addr, (uint8_t)value);
    }
}
```
### Purpose
- Writes a value to any device type using a string address.

### Parameters
| Parameter | Type       | Description                                |
|-----------|------------|--------------------------------------------|
| client    | PlcClient* | Client instance                            |
| address   | const char*| String address (e.g., "D100", "DD200")     |
| value     | uint32_t   | Value to write                             |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
// Write to D100
if (plc_client_write_string(client, "D100", 12345) == 0) {
    printf("D100 = 12345 written\n");
}

// Write to DD200
if (plc_client_write_string(client, "DD200", 0x12345678) == 0) {
    printf("DD200 = 0x12345678 written\n");
}
```

### Related Functions
- [`plc_client_read_string()`](plc_client.md#plc_client_read_string) - Read via string address

---
### `plc_client_read_multiple_string()`
```c
int plc_client_read_multiple_string(PlcClient* client, const char** addresses, int count, uint32_t* values){
    for (int i = 0; i < count; i++) {
        if (plc_client_read_string(client, addresses[i], &values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }
}
```

### Purpose
- Batch reads multiple values from different device types using string addresses.

### Parameters
| Parameter  | Type         | Description                          |
|------------|--------------|--------------------------------------|
| client     | PlcClient*   | Client instance                      |
| addresses  | const char** | Array of string addresses            |
| count      | int          | Number of addresses (1-64)           |
| values     | uint32_t*    | Output: Array of read values         |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
const char* addresses[] = {"D100", "D200", "WS100", "DD100"};
uint32_t values[4];

if (plc_client_read_multiple_string(client, addresses, 4, values) == 0) {
    for (int i = 0; i < 4; i++) {
        printf("%s = %u\n", addresses[i], values[i]);
    }
}
```

### Related Functions
- [`plc_client_write_multiple_string()`](plc_client.md#plc_client_write_multiple_string) - Batch write via string addresses

---
### `plc_client_write_multiple_string()`
```c
int plc_client_write_multiple_string(PlcClient* client, const char** addresses, const uint32_t* values, int count){
    for (int i = 0; i < count; i++) {
        if (plc_client_write_string(client, addresses[i], values[i]) != 0) {
            LeaveCriticalSection(&client->mutex);
            return -1;
        }
    }
}
```

### Purpose
- Batch writes multiple values to different device types using string addresses.

### Parameters
| Parameter  | Type           | Description                          |
|------------|----------------|--------------------------------------|
| client     | PlcClient*     | Client instance                      |
| addresses  | const char**   | Array of string addresses            |
| values     | const uint32_t*| Array of values to write             |
| count      | int            | Number of items (1-64)               |

### Return Value
- 0 - Success
- -1 - Error

### Example
```c
const char* addresses[] = {"D300", "D301", "D302"};
uint32_t values[] = {111, 222, 333};

if (plc_client_write_multiple_string(client, addresses, values, 3) == 0) {
    printf("All values written!\n");
}
```

### Related Functions
- [`plc_client_read_multiple_string()`](plc_client.md#plc_client_read_multiple_string) - Batch read via string addresses

---
### `plc_client_set_connection_callback()`
```c
void plc_client_set_connection_callback(PlcClient* client, ConnectionCallback callback,void* userData){
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->connectionCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }
}
```

### Purpose
- Sets a callback function that is called when the connection status changes.

### Parameters
| Parameter | Type                 | Description                       |
|-----------|----------------------|-----------------------------------|
| client    | PlcClient*           | Client instance                   |
| callback  | ConnectionCallback   | Callback function                 |
| userData  | void*                | User data passed to callback      |

### Callback Signature
```c
typedef void (*ConnectionCallback)(int connected, const char* message, void* userData);
```
| Parameter | Description                        |
|-----------|------------------------------------|
| connected | 1=connected, 0=disconnected        |
| message   | Status message                     |
| userData  | User data from registration        |

### Example
```c
void on_connection_change(int connected, const char* message, void* userData) {
    printf("[Connection] %s: %s\n", connected ? "Connected" : "Disconnected", message);
}

// Register callback
plc_client_set_connection_callback(client, on_connection_change, NULL);
```

### Related Functions
- [`plc_client_set_error_callback()`](plc_client.md#plc_client_set_error_callback) - Set error callback

---
### `plc_client_set_error_callback()`
```c
void plc_client_set_error_callback(PlcClient* client,ErrorCallback callback,void* userData){
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->errorCallback = callback;
        client->callbackUserData = userData;
        LeaveCriticalSection(&client->mutex);
    }

}
```
### Purpose
- Sets a callback function that is called when an error occurs.

### Parameters
| Parameter | Type           | Description                       |
|-----------|----------------|-----------------------------------|
| client    | PlcClient*     | Client instance                   |
| callback  | ErrorCallback  | Callback function                 |
| userData  | void*          | User data passed to callback      |

### Callback Signature
```c
typedef void (*ErrorCallback)(int errorCode, const char* message, void* userData);
```
| Parameter | Description                        |
|-----------|------------------------------------|
| errorCode | Error code                         |
| message   | Error description                  |
| userData  | User data from registration        |


### Example
```c
void on_error(int errorCode, const char* message, void* userData) {
    printf("[Error] Code %d: %s\n", errorCode, message);
}

// Register callback
plc_client_set_error_callback(client, on_error, NULL);
```

### Related Functions
- [`plc_client_set_connection_callback()`](plc_client.md#plc_client_set_connection_callback) - Set connection callback

---
### `plc_client_set_timeout()`
```c
void plc_client_set_timeout(PlcClient* client, int timeoutMs){
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.timeoutMs = timeoutMs;
        if (!client->isSerial) {
            client->conn.timeoutMs = timeoutMs;
        }
        LeaveCriticalSection(&client->mutex);
    }
}
```

### Purpose
- Sets the timeout for communication operations.

### Parameters
| Parameter | Type       | Description                  |
|-----------|------------|------------------------------|
| client    | PlcClient* | Client instance              |
| timeoutMs | int        | Timeout in milliseconds      |

### Example
```c
// Set timeout to 5 seconds
plc_client_set_timeout(client, 5000);
```

### Related Functions
- [`plc_client_set_retry_count()`](plc_client.md#plc_client_set_retry_count) - Set retry count

---
### `plc_client_set_retry_count()`
```c
void plc_client_set_retry_count(PlcClient* client, int retryCount){
    if (client) {
        EnterCriticalSection(&client->mutex);
        client->params.retryCount = retryCount;
        LeaveCriticalSection(&client->mutex);
    }
}
```

### Purpose
- Sets the number of retry attempts for failed operations.

### Parameters
| Parameter  | Type       | Description                  |
|------------|------------|------------------------------|
| client     | PlcClient* | Client instance              |
| retryCount | int        | Number of retries            |

### Example
```c
// Set 5 retry attempts
plc_client_set_retry_count(client, 5);
```

### Related Functions
- [`plc_client_set_timeout()`](plc_client.md#plc_client_set_timeout) - Set timeout

---
### `plc_client_get_last_error()`
```c
int plc_client_get_last_error(PlcClient* client){

    if (!client) return -1;
    EnterCriticalSection(&client->mutex);
    int error = client->lastError;
    LeaveCriticalSection(&client->mutex);
    return error;
}
```

### Purpose
- Returns the last error code from the client.

### Parameters
| Parameter | Type       | Description                  |
|-----------|------------|------------------------------|
| client    | PlcClient* | Client instance              |

### Return Value
- Error code (0 = no error)

> **Notes — ASCII build**
On the ASCII build the character error codes returned by the PLC ('0', '2', '4', '5', '6', '7', '9', 'A') are translated into the same numeric error codes the binary protocol uses:

| ASCII char	|Numeric code	|Meaning|
|---------------|---------------|---------|
| '0'	       | `0x00`	       | No error|
| '2'	       | `0x02`	       | Illegal value|
| '4'	       | `0x04`	       | Illegal format|
| '5'	       | `0x05`	       | Checksum error|
| '6'	       | `0x06`	       | ID mismatch|
| '7'	       | `0x07`	       | Syntax error|
| '9'	       | `0x09`	       | Function not supported|
| 'A'	       | `0x0A`	       | Illegal address|

- So `plc_client_get_last_error()` returns the same numeric range in both builds, letting application code that already branches on `ERR_ILLEGAL_ADDRESS` (for example) work unchanged.

### Example
```c
int error = plc_client_get_last_error(client);
if (error != 0) {
    printf("Error code: %d\n", error);
}
```

### Related Functions
- [`plc_client_get_last_error_string()`](plc_client.md#plc_client_get_last_error_string) - Get error description

---
### `plc_client_get_last_error_string()`
```c
const char* plc_client_get_last_error_string(PlcClient* client){
    if (!client) return "Invalid client";
    EnterCriticalSection(&client->mutex);
    const char* str = client->errorString;
    LeaveCriticalSection(&client->mutex);
    return str;

}
```

### Purpose
- Returns a human-readable description of the last error.

### Parameters
| Parameter | Type       | Description                  |
|-----------|------------|------------------------------|
| client    | PlcClient* | Client instance              |

### Return Value
- Error description string

###  Common error strings
|   Source	|            Example message|
|-----------|----------------------------|
| Alignment failure	|`"Address not aligned for device 0x5758 at address 1 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"`|
| Protocol error (binary or ASCII)|`"Illegal address" / "Illegal format" / "Illegal value"`|
| ASCII no response|	`"ASCII: no response from PLC (check RUN mode, station ID, baud rate, cable)"`|
| ASCII address too large|	`"Address not representable in ASCII protocol"`|
| Connection lost|	`"Connection failed" `|

### Example
```c
const char* error = plc_client_get_last_error_string(client);
printf("Error: %s\n", error);
```

### Related Functions
-[`plc_client_get_last_error()`](plc_client.md#plc_client_get_last_error) - Get error code

---
## Version 
Version: 1.2.0 | Last Updated: 2026-10-30