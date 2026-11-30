# **1. API - Design Overview**
[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()

## 1. Project Objective
Building a professional-grade communication SDK for Fatek M-Series (binary protocol) and FBs-Series (ASCII protocol) PLCs that can be packaged as a complete solution (DLLs + Headers + Documentation + Examples).

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

## 2. Core Design Principles
- **Simple API** - Easy to learn and use
- **Protocol-Aware** - The same public API serves both binary and ASCII protocols, with compile-time or runtime selection
- **Thread-safe** - Safe for multi-threaded applications  
- **Cross-platform** - Windows, Linux support
- **Well-documented** - Clear function descriptions with examples
- **Modern C++17** - RAII, smart pointers, lambdas
- **Multi-language Ready** - C API wrapper for Python/C# bindings

## 3. API Layers

```
    ┌──────────────────────────────────────────────────────────┐
    │                   Language Bindings                      │
    │ (Python - pybind11, C# - P/Invoke, Future - Java/JNI)    │
    ├──────────────────────────────────────────────────────────┤
    │                   C++ Wrapper Layer                      │
    │       (RAII, Exceptions, Lambdas, Smart Pointers)        │
    ├──────────────────────────────────────────────────────────┤
    │                C Client Library (client_lib)             │
    │ (Connection Mgmt, Read/Write, Batch, Random, Control,    │
    │  Protocol Dispatch)                                      │
    ├──────────────────────────────────────────────────────────┤
    │            Protocol Library (per build mode)             │
    │                                                          │
    │   packet_maker   (Binary, M-Series, CRC16-Modbus)        │
    │   ascii_protocol (ASCII, FBs-Series, LRC)                │
    └──────────────────────────────────────────────────────────┘
```
**Documentation:**
- [Packet Maker Module](packet_maker/packet_maker.md) — Binary protocol (M-Series)
- [ASCII Protocol Module](ascii_protocol/ascii_protocol.md) — ASCII protocol (FBs-Series)
- [Client Library Module](client_lib/client_lib.md) — Protocol-aware C API
- [C++ Wrapper Module](cpp_wrapper/MPlcClient.md)
- [Python Bindings](python_binding/mplc_bindings.md)
- [C# Bindings](csharp_binding/csharp_MPlcClient.md)
---

## 4. Build Modes and Protocol Dispatch

| CMake option | Effect | Macro defined |
|---|---|---|
| `-DFATEK_PROTOCOL=BINARY` | Binary protocol only. `packet_maker.dll` built. `ascii_protocol.dll` **not** built | `FATEK_BUILD_BINARY` |
| `-DFATEK_PROTOCOL=ASCII` | ASCII protocol only. `ascii_protocol.dll` built. `packet_maker.dll` **not** built | `FATEK_BUILD_ASCII` |
| `-DFATEK_PROTOCOL=COMBINED` | Both DLLs built. Runtime protocol selection via [`plc_client_set_protocol()`](client_lib/plc_client.md#plc_client_set_protocol) | `FATEK_BUILD_BINARY` + `FATEK_BUILD_ASCII` + `FATEK_BUILD_COMBINED` + `FATEK_HAS_BOTH_PROTOCOLS` |

```powershell
# BINARY
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release

# ASCII
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release

# COMBINED
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```

### 4.1 Compile-time Identification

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

The C++ wrapper exposes the same string as `MPLC_PROTOCOL_NAME`.

### 4.2 Runtime Selection (COMBINED only)

```c
#if FATEK_HAS_BOTH_PROTOCOLS
typedef enum {
    PROTOCOL_BINARY = 0,
    PROTOCOL_ASCII  = 1
} ProtocolType;

int          plc_client_set_protocol(PlcClient* client, ProtocolType protocol);
ProtocolType plc_client_get_protocol(PlcClient* client);
const char*  plc_client_protocol_name(ProtocolType protocol);
#endif
```

Dispatch inside `plc_client.c` is per-call: each register/discrete/control operation reads `client->protocol` and calls the `binary_*_nolock()` or `ascii_*_nolock()` backend. See [`client_lib`](client_lib/client_lib.md) for details, and [Protocol Selection](#52-protocol-selection-combined-only) for the function reference.

### 4.3 Alignment Rule

`WX/WY/WM` and `DWX/DWY/DWM` are word/double-word overlays. Their addresses must be multiples of a per-protocol stride:

| Overlay | Binary stride | ASCII stride |
|---|---|---|
| `WX, WY, WM` | 16 | 8 |
| `DWX, DWY, DWM` | 32 | 16 |

Enforced by `plc_client.c::validate_alignment()` before any frame is built. Misaligned calls return `-1` with the message `"Address not aligned for device 0x.. at address .."`. No other devices require alignment.

---

## 5. C API (Core Interface)
### 5.1 Client Lifecycle

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_create()`](client_lib/plc_client.md#plc_client_create) | Create client instance | [Details](client_lib/plc_client.md#plc_client_create) |
| [`plc_client_destroy()`](client_lib/plc_client.md#plc_client_destroy) | Destroy client and free resources | [Details](client_lib/plc_client.md#plc_client_destroy) |
| [`plc_client_connect()`](client_lib/plc_client.md#plc_client_connect) | Connect to PLC (Ethernet legacy) | [Details](client_lib/plc_client.md#plc_client_connect) |
| [`plc_client_connect_ex()`](client_lib/plc_client.md#plc_client_connect_ex) | Extended connect (Ethernet/Serial/USB) | [Details](client_lib/plc_client.md#plc_client_connect_ex) |
| [`plc_client_disconnect()`](client_lib/plc_client.md#plc_client_disconnect) | Disconnect from PLC | [Details](client_lib/plc_client.md#plc_client_disconnect) |
| [`plc_client_is_connected()`](client_lib/plc_client.md#plc_client_is_connected) | Check connection status | [Details](client_lib/plc_client.md#plc_client_is_connected) |

### 5.2 Protocol Selection (COMBINED only)

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_set_protocol()`](client_lib/plc_client.md#plc_client_set_protocol) | Select binary or ASCII | [Details](client_lib/plc_client.md#plc_client_set_protocol) |
| [`plc_client_get_protocol()`](client_lib/plc_client.md#plc_client_get_protocol) | Query current protocol | [Details](client_lib/plc_client.md#plc_client_get_protocol) |
| [`plc_client_protocol_name()`](client_lib/plc_client.md#plc_client_protocol_name) | Enum → string | [Details](client_lib/plc_client.md#plc_client_protocol_name) |

### 5.3 Register Operations

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_read_register()`](client_lib/plc_client.md#plc_client_read_register) | Read 16-bit register (D only) | [Details](client_lib/plc_client.md#plc_client_read_register) |
| [`plc_client_write_register()`](client_lib/plc_client.md#plc_client_write_register) | Write 16-bit register (D only) | [Details](client_lib/plc_client.md#plc_client_write_register) |
| [`plc_client_read_register_ex()`](client_lib/plc_client.md#plc_client_read_register_ex) | Read 16-bit from any device type | [Details](client_lib/plc_client.md#plc_client_read_register_ex) |
| [`plc_client_write_register_ex()`](client_lib/plc_client.md#plc_client_write_register_ex) | Write 16-bit to any device type | [Details](client_lib/plc_client.md#plc_client_write_register_ex) |
| [`plc_client_read_register_32()`](client_lib/plc_client.md#plc_client_read_register_32) | Read 32-bit atomic | [Details](client_lib/plc_client.md#plc_client_read_register_32) |
| [`plc_client_write_register_32()`](client_lib/plc_client.md#plc_client_write_register_32) | Write 32-bit atomic | [Details](client_lib/plc_client.md#plc_client_write_register_32) |
| [`plc_client_read_registers()`](client_lib/plc_client.md#plc_client_read_registers) | Read multiple D registers | [Details](client_lib/plc_client.md#plc_client_read_registers) |
| [`plc_client_write_registers()`](client_lib/plc_client.md#plc_client_write_registers) | Write multiple D registers | [Details](client_lib/plc_client.md#plc_client_write_registers) |
| [`plc_client_read_registers_ex()`](client_lib/plc_client.md#plc_client_read_registers_ex) | Batch read any 16-bit device | [Details](client_lib/plc_client.md#plc_client_read_registers_ex) |
| [`plc_client_write_registers_ex()`](client_lib/plc_client.md#plc_client_write_registers_ex) | Batch write any 16-bit device | [Details](client_lib/plc_client.md#plc_client_write_registers_ex) |
| [`plc_client_read_registers_32()`](client_lib/plc_client.md#plc_client_read_registers_32) | Batch read 32-bit registers | [Details](client_lib/plc_client.md#plc_client_read_registers_32) |
| [`plc_client_write_registers_32()`](client_lib/plc_client.md#plc_client_write_registers_32) | Batch write 32-bit registers | [Details](client_lib/plc_client.md#plc_client_write_registers_32) |

### 5.4 Discrete Operations

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_read_discrete_single()`](client_lib/plc_client.md#plc_client_read_discrete_single) | Read single bit | [Details](client_lib/plc_client.md#plc_client_read_discrete_single) |
| [`plc_client_write_discrete_single()`](client_lib/plc_client.md#plc_client_write_discrete_single) | Write single bit | [Details](client_lib/plc_client.md#plc_client_write_discrete_single) |
| [`plc_client_read_discrete_batch()`](client_lib/plc_client.md#plc_client_read_discrete_batch) | Read multiple bits | [Details](client_lib/plc_client.md#plc_client_read_discrete_batch) |
| [`plc_client_write_discrete_batch()`](client_lib/plc_client.md#plc_client_write_discrete_batch) | Write multiple bits | [Details](client_lib/plc_client.md#plc_client_write_discrete_batch) |

### 5.5 PLC Control Commands

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_get_system_status()`](client_lib/plc_client.md#plc_client_get_system_status) | Get PLC status | [Details](client_lib/plc_client.md#plc_client_get_system_status) |
| [`plc_client_set_run_stop()`](client_lib/plc_client.md#plc_client_set_run_stop) | Control RUN/STOP | [Details](client_lib/plc_client.md#plc_client_set_run_stop) |
| [`plc_client_control_discrete()`](client_lib/plc_client.md#plc_client_control_discrete) | Single point control | [Details](client_lib/plc_client.md#plc_client_control_discrete) |
| [`plc_client_read_enable_status()`](client_lib/plc_client.md#plc_client_read_enable_status) | Read enable/disable | [Details](client_lib/plc_client.md#plc_client_read_enable_status) |
| [`plc_client_loopback_test()`](client_lib/plc_client.md#plc_client_loopback_test) | Communication test | [Details](client_lib/plc_client.md#plc_client_loopback_test) |

### 5.6 Random Mixed Access

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_random_read()`](client_lib/plc_client.md#plc_client_random_read) | Read non-contiguous items | [Details](client_lib/plc_client.md#plc_client_random_read) |
| [`plc_client_random_write()`](client_lib/plc_client.md#plc_client_random_write) | Write non-contiguous items | [Details](client_lib/plc_client.md#plc_client_random_write) |

**Note on ASCII build:** the ASCII protocol does not implement CMD 48H/49H as one frame; `plc_client_random_read/write()` in ASCII builds emit one CMD 44H/45H/46H/47H frame per item. Result layout in `RandomReadResult[]` is unchanged.

### 5.7 Configuration & Diagnostics

| Function | Description | Documentation |
|----------|-------------|---------------|
| [`plc_client_set_timeout()`](client_lib/plc_client.md#plc_client_set_timeout) | Set operation timeout | [Details](client_lib/plc_client.md#plc_client_set_timeout) |
| [`plc_client_set_retry_count()`](client_lib/plc_client.md#plc_client_set_retry_count) | Set retry count | [Details](client_lib/plc_client.md#plc_client_set_retry_count) |
| [`plc_client_get_last_error()`](client_lib/plc_client.md#plc_client_get_last_error) | Get last error code | [Details](client_lib/plc_client.md#plc_client_get_last_error) |
| [`plc_client_get_last_error_string()`](client_lib/plc_client.md#plc_client_get_last_error_string) | Get error description | [Details](client_lib/plc_client.md#plc_client_get_last_error_string) |

-----

## 5. C++ API (Wrapper Interface)

**Full Documentation:** [`cpp_wrapper`](cpp_wrapper/MPlcClient.md)

```cpp
    namespace MPlc {

    class Client {
    public:
        Client();                              // RAII - auto cleanup
        ~Client();                             // Auto disconnect & destroy
        
        // Connection (supports Ethernet, Serial, USB)
        void connect(const ConnectionParams& params);
        void connectEx(const ExtendedConnectionParams& params);
        void connectSerial(const std::string& portName,
                           int baudRate = 9600,
                           int dataBits = 7,
                           int stopBits = 1,
                           char parity  = 'E',
                           uint8_t stationId = 1,
                           int timeoutMs = 3000
#if defined(FATEK_BUILD_COMBINED)
                           , ProtocolType protocol = ProtocolType::ASCII
#endif
                           );
        void connectEthernet(const std::string& ipAddress,
                             int port = 500,
                             uint8_t stationId = 1,
                             int timeoutMs = 3000
#if defined(FATEK_BUILD_COMBINED)
                             , ProtocolType protocol = ProtocolType::BINARY
#endif
                             );
        void disconnect();
        bool isConnected() const;
        
        // Protocol selection (COMBINED only)
#if defined(FATEK_BUILD_COMBINED)
        void setProtocol(ProtocolType protocol);
        ProtocolType getProtocol() const noexcept;
#endif
        std::string protocolName() const;   // always available
        
        // Register Operations (Type-safe)
        uint16_t readRegister(uint16_t address);
        void writeRegister(uint16_t address, uint16_t value);
        std::vector<uint16_t> readRegisters(uint16_t startAddress, uint16_t count);
        void writeRegisters(uint16_t startAddress, const std::vector<uint16_t>& values);
        
        // Extended Register Operations (all device types)
        uint16_t readWordDevice(ExtendedDeviceType type, uint16_t address);
        void writeWordDevice(ExtendedDeviceType type, uint16_t address, uint16_t value);
        uint32_t readUInt32(ExtendedDeviceType type, uint16_t address);
        void writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value);
        float readFloat(ExtendedDeviceType type, uint16_t address);
        void writeFloat(ExtendedDeviceType type, uint16_t address, float value);
        
        // Batch 32-bit operations
        std::vector<uint32_t> readRegisters32(ExtendedDeviceType type, uint16_t startAddress, uint16_t count);
        void writeRegisters32(ExtendedDeviceType type, uint16_t startAddress, const std::vector<uint32_t>& values);
        
        // Typed operations with string addresses
        uint32_t read(const std::string& address);
        void write(const std::string& address, uint32_t value);
        float readFloat(const std::string& address);
        void writeFloat(const std::string& address, float value);
        PlcValue readTyped(const std::string& address);
        void writeTyped(const std::string& address, const PlcValue& value);
        
        // Discrete Operations
        bool readDiscrete(uint8_t deviceType, uint16_t address);
        void writeDiscrete(uint8_t deviceType, uint16_t address, bool value);
        
        // PLC Control
        SystemStatus getSystemStatus();
        void setRunStop(bool run);
        void controlDiscrete(uint8_t deviceType, uint16_t address, uint8_t action);
        std::vector<bool> readEnableStatus(uint8_t deviceType, uint16_t startAddress, uint16_t count);
        
        // Diagnostics
        std::vector<uint8_t> loopbackTest(const std::vector<uint8_t>& data);
        std::string getLastError() const;
        
        // Configuration
        void setTimeout(int timeoutMs);
        void setRetryCount(int retryCount);
        
        // Subscription with Lambda Callbacks
        SubscriptionHandle subscribeRegister(uint16_t address, 
                                            DataChangeCallback callback, 
                                            int intervalMs = 1000);
        SubscriptionHandle subscribeRegisterEx(uint32_t deviceType,
                                              uint16_t address,
                                              DataChangeCallback callback,
                                              int intervalMs = 1000);
        SubscriptionHandle subscribeDiscrete(uint8_t deviceType, 
                                            uint16_t address, 
                                            DataChangeCallback callback, 
                                            int intervalMs = 1000);
        void unsubscribe(SubscriptionHandle handle);
        void unsubscribeAll();
        
        // Callbacks
        void setConnectionCallback(ConnectionStatusCallback callback);
        void setErrorCallback(ErrorCallback callback);
    };

    } // namespace MPlc
```
---

## 7. Data Structures
### 7.1 Connection Parameters

**Documentation**: [`client_library`](client_lib/plc_client.md)
```c
    // Legacy Ethernet connection
    typedef struct {
    char* ipAddress;      // PLC IP address (e.g., "192.168.2.4")
    int port;             // Port number (501 for M-Series, 500 for FBs)
    int timeoutMs;        // Timeout in milliseconds (default 3000)
    int retryCount;       // Number of retries (default 3)
    uint8_t stationId;    // Station ID (1-254)
    } ConnectionParams;

    // Extended connection (Ethernet, Serial, USB)
    typedef struct {
        ConnectionType type;          // 0=Ethernet, 1=Serial, 2=USB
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
#if FATEK_HAS_BOTH_PROTOCOLS
        ProtocolType protocol;        // COMBINED builds only
#endif
    } ExtendedConnectionParams;
```

### 7.2 System Status (CMD 40H Response)
**Documentation**: [`client_library`](client_lib/plc_client.md)
```c
    typedef struct {
    uint8_t isRunning;           // 1=RUN, 0=STOP
    uint8_t batteryLow;          // 1=Battery Low Warning
    uint8_t checksumError;       // 1=Ladder Checksum Error
    uint8_t memoryCardPresent;   // 1=SD Card Present
    uint8_t watchdogTimeout;     // 1=WDT Timeout
    uint8_t idSet;               // 1=ID Configured
    uint8_t emergencyStop;       // 1=Emergency Stop Active
    uint8_t reserved;
    } PlcSystemStatus;
```

### 7.3 Device Type Codes
**Full documentation**: [`packet maker`](packet_maker/address_parser.md) (binary) / [`ascii protocol`](ascii_protocol/fatek_ascii_address_parser.md) (ASCII)
|Device  |	Code	|       Description	              |    Example Address      |
|--------|----------|---------------------------------|-------------------------|
|X	     |   0x58   |	Input Bit	                  |  X0, X10, X255|
|Y	     |   0x59   |	Output Bit	                  |  Y0, Y20, Y377|
|M	     |   0x4D   |	Internal Relay Bit	          |  M0, M100, M999|
|S	     |   0x53   |	Step Relay Bit	              |  S0, S10, S1023|
|T	     |   0x54   |	Timer Contact	              |  T0, T255|
|C	     |   0x43   |	Counter Contact	              |  C0, C255|
|D	     |   0x44   |	Data Register (16-bit)	      |  D0, D100, D9999|
|R	     |   0x52   |	General Register (16-bit)	  |  R0, R100, R4095|
|F	     |   0x46   |	File Register (16-bit)	      |  F0, F100, F4095|
|WX      |	0x5758  |	Word Input (16-bit)	          |  WX0, WX100|
|WY      |	0x5759  |	Word Output (16-bit)	      |  WY0, WY100|
|WM      |	0x574D  |	Word Internal (16-bit)	      |  WM0, WM100|
|WS      |	0x5753  |	Word Step (16-bit)	          |  WS0, WS100|
|WT      |	0x5754  |	Word Timer (16-bit)	          |  WT0, WT255|
|WC      |	0x5743  |	Word Counter (16-bit)	      |  WC0, WC255|
|RT      |	0x5254  |	Retentive Timer (16-bit)	  |  RT0, RT255|
|RC      |	0x5243  |	Retentive Counter (16-bit)	  |  RC0, RC255|
|DD      |	0x4444  |	Double Word (32-bit)	      |  DD0, DD100|
|DR      |	0x4452  |	Double Register (32-bit)	  |  DR0, DR100|
|DF      |	0x4446  |	Double File (32-bit)	      |  DF0, DF100|
|DWX	 |  0x445758|	Double Word Input (32-bit)	   |     DWX0, DWX100|
|DWY	 |  0x445759|	Double Word Output (32-bit)	   |     DWY0, DWY100|
|DWM	 |  0x44574D|	Double Word Internal (32-bit)	|    DWM0, DWM100|
|DWS	 |  0x445753|	Double Word Step (32-bit)	    |    DWS0, DWS100|
|DWT	 |  0x445754|	Double Word Timer (32-bit)	    |    DWT0, DWT255|
|DWC	 |  0x445743|	Double Word Counter (32-bit)	|    DWC0, DWC255|
|DRT	 |  0x445254|	Double Retentive Timer (32-bit)	|    DRT0, DRT255|
|DRC	 |  0x445243|	Double Retentive Counter (32-bit)|	DRC0, DRC255|

### 7.4 Error Codes

|Code	|       Name	          |             Description                 | 
|-------|-------------------------|-----------------------------------------|
|0	    |      Success	          |  Operation completed successfully       |
|100	|   ConnectionFailed	  |  Failed to establish TCP connection     |
|101	|   ConnectionLost	      |  Connection was lost during operation   |
|200	|   InvalidAddress	      |  PLC address format is invalid          |
|300	|   DeviceNotResponding   |	PLC did not respond within timeout      |
|302	|   DeviceIllegalValue	  |  Value out of valid range               |
|310	|   DeviceIllegalAddress  |	Address out of bounds                   |
|400	|    NotConnected	      |   Operation requires active connection  |

In ASCII builds, the FATEK ASCII error characters (`'0'`, `'2'`, `'4'`, `'5'`, `'6'`, `'7'`, `'9'`, `'A'`) are translated internally into the same numeric codes above — application code that branches on `ERR_ILLEGAL_ADDRESS` works identically. See [`fatek_ascii_error_string()`](ascii_protocol/fatek_ascii_protocol.md#fatek_ascii_error_string).

---
## 8. Complete Usage Examples
### Example 1: Basic Read/Write (C, binary)
**Full Documentation**: [`client_library`](client_lib/plc_client.md)
```c
    #include <stdio.h>
    #include "plc_client.h"

    int main() {
        PlcClient* client = plc_client_create();
        
        ConnectionParams params;
        params.ipAddress = "192.168.1.100";           // update with your plc ip address
        params.port = 500;
        params.timeoutMs = 3000;
        params.retryCount = 3;
        params.stationId = 1;
        
        if (plc_client_connect(client, &params) == 0) {
            printf("Connected to PLC\n");
            
            uint16_t value;
            if (plc_client_read_register(client, 100, &value) == 0) {
                printf("D100 = %d\n", value);
            }
            
            if (plc_client_write_register(client, 200, 12345) == 0) {
                printf("D200 = 12345 written\n");
            }
            
            plc_client_disconnect(client);
        }
        
        plc_client_destroy(client);
        return 0;
    }
```
### Example 2: USB Connection (C)
**Documentation**: [`client_library`](client_lib/plc_client.md#plc_client_connect_ex)
```c
    // USB connection
    ExtendedConnectionParams usbParams;
    memset(&usbParams, 0, sizeof(usbParams));
    usbParams.type = CONNECTION_USB;
    usbParams.timeoutMs = 3000;
    usbParams.retryCount = 3;
    usbParams.stationId = 1;
    strcpy(usbParams.connection.serial.portName, "COM3");
    usbParams.connection.serial.baudRate = 9600;
    usbParams.connection.serial.dataBits = 8;
    usbParams.connection.serial.stopBits = 1;
    usbParams.connection.serial.parity = 'N';
#if FATEK_HAS_BOTH_PROTOCOLS
    usbParams.protocol = PROTOCOL_BINARY;
#endif
    
    if (plc_client_connect_ex(client, &usbParams) == 0) {
        printf("USB Connected!\n");
    }
```
### Example 3: ASCII Connection (C, COMBINED build)
**Documentation**: [`ascii_protocol`](ascii_protocol/ascii_protocol.md)
```c
    // ASCII connection to FBs-Series
    ExtendedConnectionParams asciiParams;
    memset(&asciiParams, 0, sizeof(asciiParams));
    asciiParams.type = CONNECTION_SERIAL;
    asciiParams.timeoutMs = 3000;
    asciiParams.retryCount = 3;
    asciiParams.stationId = 1;
    strcpy(asciiParams.connection.serial.portName, "COM7");
    asciiParams.connection.serial.baudRate = 9600;
    asciiParams.connection.serial.dataBits = 7;
    asciiParams.connection.serial.stopBits = 1;
    asciiParams.connection.serial.parity = 'E';
#if FATEK_HAS_BOTH_PROTOCOLS
    asciiParams.protocol = PROTOCOL_ASCII;
#endif

    if (plc_client_connect_ex(client, &asciiParams) == 0) {
        printf("Connected to FBs-Series via ASCII\n");
    }
```
### Example 4: Float Operations (C)
**Documentation**: [`client_library`](client_lib/plc_client.md#plc_client_read_typed)
```c
    // Write float to DD100
    float temp = 123.456f;
    plc_client_write_typed(client, "DD100", DATA_TYPE_FLOAT, &temp);
    
    // Read float from DR200 (most common use case)
    float pressure;
    plc_client_read_typed(client, "DR200", DATA_TYPE_FLOAT, &pressure);
    printf("Pressure = %.2f\n", pressure);

```

### Example 5: Batch Operations (C)
```c
    // Read 10 registers
    uint16_t values[10];
    plc_client_read_registers(client, 100, 10, values);

    // Write 3 registers
    uint16_t writeValues[3] = {100, 200, 300};
    plc_client_write_registers(client, 200, 3, writeValues);
```
### Example 6: Batch 32-bit Operations (C)
```c
    // Batch read 32-bit registers
    uint32_t values32[4];
    plc_client_read_registers_32(client, 0x4444, 100, 4, values32);
    
    // Batch write 32-bit registers
    uint32_t write32[3] = {0x11111111, 0x22222222, 0x33333333};
    plc_client_write_registers_32(client, 0x4444, 200, 3, write32);
```

### Example 7: Discrete Operations (C)
```c
    // Read input X0
    uint8_t x0;
    plc_client_read_discrete_single(client, 0x58, 0, &x0);

    // Write output Y10 ON
    plc_client_write_discrete_single(client, 0x59, 10, 1);

    // Read 8 outputs Y0-Y7
    uint8_t yStatus[8];
    plc_client_read_discrete_batch(client, 0x59, 0, 8, yStatus);
```

### Example 8: C++ with Lambda Callbacks
Full documentation for each method: [`cpp_wrapper`](cpp_wrapper/MPlcClient.md)
```cpp
    #include <iostream>
    #include "MPlcClient.hpp"

    int main() {
        try {
            MPlc::Client client;
            
            MPlc::ConnectionParams params;
            params.ipAddress = "192.168.1.100";             // update with your plc ip address
            client.connect(params);
            
            // Subscribe with lambda for D100
            auto handle = client.subscribeRegister(100, 
                [](const std::string& addr, uint32_t value) {
                    std::cout << addr << " changed to: " << value << std::endl;
                }, 500);
            
            // Read float from DR200
            float pressure = client.readFloat("DR200");
            std::cout << "Pressure = " << pressure << std::endl;
            
            // Write float to DD300
            client.writeFloat("DD300", 123.456f);
            
            // Get PLC status
            auto status = client.getSystemStatus();
            std::cout << "PLC Running: " << (status.isRunning ? "YES" : "NO") << std::endl;
            
            std::this_thread::sleep_for(std::chrono::seconds(10));
            client.unsubscribe(handle);
            client.disconnect();
            
        } catch (const MPlc::PlcException& e) {
            std::cerr << "Error: " << e.what() << std::endl;
        }
        return 0;
    }
```
### Example 9: Python
Full documentation for each method: [`python_bindings`](python_bindings/mplc_bindings.md)
```python
        import mplc
    import time

    def on_change(address, value):
        print(f"{address} changed to {value}")

    client = mplc.Client()
    
    # USB connection
    params = mplc.ExtendedConnectionParams()
    params.type = mplc.ConnectionType.USB
    params.serial.port_name = "COM3"
    params.serial.baud_rate = 9600
    client.connect_ex(params)

    # Subscribe to changes
    handle = client.subscribe_register(100, on_change, 500)
    
    # Read float from DR200
    pressure = client.read_float("DR200")
    print(f"Pressure = {pressure}")
    
    # Write float to DD300
    client.write_float("DD300", 123.456)
    
    status = client.get_system_status()
    print(f"PLC Running: {status.is_running}")

    time.sleep(10)
    client.unsubscribe(handle)
    client.disconnect()
```
### Example 10: C#
Full documentation for each method: [`csharp_bindings`](csharp_binding/csharp_MPlcClient.md)
```csharp
        using MPlc;

    var client = new PlcClient();
    
    // USB connection
    var params = new ExtendedConnectionParams();
    params.type = ConnectionType.USB;
    params.serial.portName = "COM3";
    params.serial.baudRate = 9600;
    client.ConnectEx(params);

    // Read float from DR200
    float pressure = client.ReadFloat("DR200");
    Console.WriteLine($"Pressure = {pressure}");

    // Write float to DD300
    client.WriteFloat("DD300", 123.456f);

    var status = client.GetSystemStatus();
    Console.WriteLine($"PLC Running: {status.IsRunning}");

    client.Disconnect();
```
----

## 9. Implementation Status

| Phase | Component | Status |
|-------|-----------|--------|
| 1 | Core C Library ([`packet_maker`](packet_maker/packet_maker.md) + [`client_lib`](client_lib/client_lib.md)) | ✅ Complete |
| 2 | [All 11 Fatek Binary Protocol Commands (40H-4EH)](mainpage.md#protocol-support) | ✅ Complete |
| 3 | [All 28 Device Types (including RT, RC)](API_DESIGN.md#73-device-type-codes) | ✅ Complete |
| 4 | [Modern C++ Wrapper (RAII + Callbacks)](cpp_wrapper/MPlcClient.md) | ✅ Complete |
| 5 | [Python Bindings (pybind11)](python_binding/mplc_bindings.md) | ✅ Complete |
| 6 | [C# Bindings (P/Invoke)](csharp_binding/csharp_MPlcClient.md) | ✅ Complete |
| 7 | [Qt GUI Debug Tool](DEBUG_TOOL.md) | ✅ Complete |
| 8 | [USB Communication Support](USB_COMMUNICATION.md) | ✅ Complete |
| 9 | [ASCII Protocol (FBs-Series) — LRC, frame builder/parser, address parser](ascii_protocol/ascii_protocol.md) | ✅ Complete |
| 10 | [Protocol dispatch (BINARY / ASCII / COMBINED)](API_DESIGN.md#4-build-modes-and-protocol-dispatch) | ✅ Complete |
| 11 | [Documentation (Sphinx)](installed_folder_structure.md#docs) | ✅ Complete |


---
## 10. Typed Operations (UperLogic Compatible)

### Data Types Supported

| Type | C Enum | C++ Enum | Python Constant | Size |
|------|--------|----------|-----------------|------|
| Bit | `DATA_TYPE_BIT` | `DataType::BIT` | `TYPE_BIT` | 1 bit |
| Byte | `DATA_TYPE_BYTE` | `DataType::BYTE` | `TYPE_BYTE` | 8 bits |
| Word (UINT16) | `DATA_TYPE_WORD` | `DataType::WORD` | `TYPE_WORD` | 16 bits |
| Int (INT16) | `DATA_TYPE_INT` | `DataType::INT` | `TYPE_INT` | 16 bits |
| DWord (UINT32) | `DATA_TYPE_DWORD` | `DataType::DWORD` | `TYPE_DWORD` | 32 bits |
| DInt (INT32) | `DATA_TYPE_DINT` | `DataType::DINT` | `TYPE_DINT` | 32 bits |
| Float | `DATA_TYPE_FLOAT` | `DataType::FLOAT` | `TYPE_FLOAT` | 32 bits |

### Extended Device Types

|Category	        |Device Types                      	       |Count |
|-------------------|------------------------------------------|------|
|Bit Devices	    |        `X, Y, M, S, T, C`	               |   6  |
|16-bit Registers	|        `D, R, F`	                       |   3  |
|16-bit Word Devices| 	`WX, WY, WM, WS, WT, WC, RT, RC`	       |   8  |
|32-bit Registers	|        `DD, DR, DF`	                       |   3  |
|Extended 32-bit	| `DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC`   |   8  |
|TOTAL		        |                                          |  28  |

### C API Typed Functions (Implementation)

```c
// Read with type conversion
int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue);

// Write with type conversion
int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value);
```
---

### C++ API Typed Functions (Implementation)
```cpp
// Read typed values
PlcValue readTyped(const std::string& address);
uint32_t readUInt32(ExtendedDeviceType type, uint16_t address);
float readFloat(ExtendedDeviceType type, uint16_t address);

// Write typed values
void writeTyped(const std::string& address, const PlcValue& value);
void writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value);
void writeFloat(ExtendedDeviceType type, uint16_t address, float value);
```

### Python API Typed Functions (Implementation)
```python
# Read typed values
value = client.read_typed("DD100")
float_val = client.read_float(ExtendedDeviceType.DD, 100)

# Write typed values
client.write_typed("DD200", PlcValue(123.456))
client.write_float(ExtendedDeviceType.DD, 200, 123.456)
```
---
### C# API Typed Functions (Implementation)
``` csharp
// Read typed values
uint dd100 = client.ReadUInt32("DD100");
float dd200 = client.ReadFloat("DD200");

// Write typed values
client.WriteUInt32("DD300", 0x12345678);
client.WriteFloat("DD400", 123.456f);
```
---
## 11. Debug Tool

The SDK includes a complete Qt-based GUI debug tool with 7 tabs:
- **Connection** - Configure and connect to PLC (auto-detects binary/ASCII at DLL load)
- **Registers** - Read/write single/batch registers
- **Discrete** - Read/write discrete I/O with LED indicators
- **Random Access** - Mixed read/write with dynamic items
- **Control** - PLC RUN/STOP, System Status
- **Diagnostics** - Loopback test, Enable status
- **Log** - Real-time logging with save capability

See [`DEBUG_TOOL.md`](DEBUG_TOOL.md) for complete documentation.

---
## 12. Proposed API Features

### 1. Modern C++ Design
    - RAII principles
    - Smart pointers
    - Lambda callbacks
    - Move semantics

### 2. Thread Safety
    - All public methods are thread-safe
    - Independent connection per thread option

### 3.Performance Optimizations
    - Batch operations
    - Connection pooling
    - Async operations support

### 4.Comprehensive Error Reporting
    - Detailed error codes
    - Exception or error code options
    - Logging integration

### Version
**Version:** 1.2.0
**Last Updated:** 2026-11-28
**Status:** Ready