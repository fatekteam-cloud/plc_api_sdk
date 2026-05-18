# M-PLC Communication API - Design Specification

## 1. Project Objective
Building a professional-grade communication SDK for Fatek M-Series PLCs that can be packaged as a complete solution (DLLs + Headers + Documentation + Examples).

## 2. Core Design Principles
- **Simple API** - Easy to learn and use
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
    │ (Connection Mgmt, Read/Write, Batch, Random, Control)    │
    ├──────────────────────────────────────────────────────────┤
    │               C Protocol Library (packet_maker)          │
    │          (CRC16-Modbus, Frame Builder, Frame Parser)     │
    └──────────────────────────────────────────────────────────┘
```
---
## 4. C API (Core Interface)
### 4.1 Client Lifecycle

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_create()` | Create client instance | `PlcClient* client = plc_client_create();` |
| `plc_client_destroy()` | Destroy client and free resources | `plc_client_destroy(client);` |
| `plc_client_connect()` | Connect to PLC | `plc_client_connect(client, &params);` |
| `plc_client_disconnect()` | Disconnect from PLC | `plc_client_disconnect(client);` |
| `plc_client_is_connected()` | Check connection status | `if(plc_client_is_connected(client))` |

### 4.2 Register Operations

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_read_register()` | Read 16-bit register | `plc_client_read_register(client, 100, &value);` |
| `plc_client_write_register()` | Write 16-bit register | `plc_client_write_register(client, 200, 12345);` |
| `plc_client_read_registers()` | Read multiple registers | `plc_client_read_registers(client, 100, 5, values);` |
| `plc_client_write_registers()` | Write multiple registers | `plc_client_write_registers(client, 200, 3, values);` |

### 4.3 Discrete Operations

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_read_discrete_single()` | Read single bit | `plc_client_read_discrete_single(client, 0x58, 0, &value);` |
| `plc_client_write_discrete_single()` | Write single bit | `plc_client_write_discrete_single(client, 0x59, 10, 1);` |
| `plc_client_read_discrete_batch()` | Read multiple bits | `plc_client_read_discrete_batch(client, 0x59, 0, 8, values);` |
| `plc_client_write_discrete_batch()` | Write multiple bits | `plc_client_write_discrete_batch(client, 0x59, 0, 8, values);` |

### 4.4 PLC Control Commands

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_get_system_status()` | Get PLC status | `plc_client_get_system_status(client, &status);` |
| `plc_client_set_run_stop()` | Control RUN/STOP | `plc_client_set_run_stop(client, 1);` |
| `plc_client_control_discrete()` | Single point control | `plc_client_control_discrete(client, 0x59, 10, 0x03);` |
| `plc_client_read_enable_status()` | Read enable/disable | `plc_client_read_enable_status(client, 0x59, 0, 8, enabled);` |
| `plc_client_loopback_test()` | Communication test | `plc_client_loopback_test(client, data, len, resp, &respLen);` |

### 4.5 Random Mixed Access

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_random_read()` | Read non-contiguous items | `plc_client_random_read(client, items, 3, results);` |
| `plc_client_random_write()` | Write non-contiguous items | `plc_client_random_write(client, items, 3);` |

### 4.6 Configuration & Diagnostics

| Function | Description | Example |
|----------|-------------|---------|
| `plc_client_set_timeout()` | Set operation timeout | `plc_client_set_timeout(client, 5000);` |
| `plc_client_set_retry_count()` | Set retry count | `plc_client_set_retry_count(client, 3);` |
| `plc_client_get_last_error()` | Get last error code | `int err = plc_client_get_last_error(client);` |
| `plc_client_get_last_error_string()` | Get error description | `const char* msg = plc_client_get_last_error_string(client);` |

-----

## 5. C++ API (Wrapper Interface)

```cpp
    namespace MPlc {

    class Client {
    public:
        Client();                              // RAII - auto cleanup
        ~Client();                             // Auto disconnect & destroy
        
        // Connection
        void connect(const ConnectionParams& params);
        void disconnect();
        bool isConnected() const;
        
        // Register Operations (Type-safe)
        uint16_t readRegister(uint16_t address);
        void writeRegister(uint16_t address, uint16_t value);
        std::vector<uint16_t> readRegisters(uint16_t startAddress, uint16_t count);
        void writeRegisters(uint16_t startAddress, const std::vector<uint16_t>& values);
        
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
## 6. Data Structures
### 6.1 Connection Parameters
```c
    typedef struct {
    char* ipAddress;      // PLC IP address (e.g., "192.168.1.100")
    int port;             // Port number (500 for Fatek, 502 for Modbus)
    int timeoutMs;        // Timeout in milliseconds (default 3000)
    int retryCount;       // Number of retries (default 3)
    uint8_t stationId;    // Station ID (1-254)
    } ConnectionParams;
```

### 6.2 System Status (CMD 40H Response)
```c
    typedef struct {
    uint8_t isRunning;           // 1=RUN, 0=STOP
    uint8_t batteryLow;          // 1=Battery Low Warning
    uint8_t checksumError;       // 1=Ladder Checksum Error
    uint8_t memoryCardPresent;   // 1=SD Card Present
    uint8_t watchdogTimeout;     // 1=WDT Timeout
    uint8_t idSet;               // 1=ID Configured
    uint8_t emergencyStop;       // 1=Emergency Stop Active
    } PlcSystemStatus;
```

### 6.3 Device Type Codes

|Device  |	Code	|       Description	              |    Example Address      |
|--------|----------|---------------------------------|-------------------------|
|X	     |   0x58	|       Input	                  |     X0, X10, X255       |
|Y	     |   0x59	|       Output	                  |     Y0, Y20, Y377       |
|M	     |   0x4D	|       Internal Relay	          |     M0, M100, M999      |
|S	     |   0x53	|       Step Relay	              |     S0, S10             |
|T	     |   0x54	|       Timer Contact	          |     T0, T255            |
|C	     |   0x43	|       Counter Contact           |     C0, C255            |
|D	     |   0x44	|       Data Register (16-bit)	  |     D0, D100, D9999     |
|DD	     |   0x4444	|       Double Word (32-bit)	  |     DD0, DD100          |

### 6.4 Error Codes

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

---
## 7. Complete Usage Examples
### Example 1: Basic Read/Write (C)
```c
    #include <stdio.h>
    #include "plc_client.h"

    int main() {
        PlcClient* client = plc_client_create();
        
        ConnectionParams params;
        params.ipAddress = "192.168.1.100";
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
### Example 2: Batch Operations (C)
```c
    // Read 10 registers
    uint16_t values[10];
    plc_client_read_registers(client, 100, 10, values);

    // Write 3 registers
    uint16_t writeValues[3] = {100, 200, 300};
    plc_client_write_registers(client, 200, 3, writeValues);
```
### Example 3: Discrete Operations (C)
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
### Example 4: C++ with Lambda Callbacks
```cpp
    #include <iostream>
    #include "MPlcClient.hpp"

    int main() {
        try {
            MPlc::Client client;
            
            MPlc::ConnectionParams params;
            params.ipAddress = "192.168.1.100";
            client.connect(params);
            
            // Subscribe with lambda
            auto handle = client.subscribeRegister(100, 
                [](const std::string& addr, uint32_t value) {
                    std::cout << addr << " changed to: " << value << std::endl;
                }, 500);
            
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
### Example 5: Python
```python
    import mplc
    import time

    def on_change(address, value):
        print(f"{address} changed to {value}")

    client = mplc.Client()
    params = mplc.ConnectionParams()
    params.ip_address = "192.168.1.100"
    client.connect(params)

    handle = client.subscribe_register(100, on_change, 500)
    status = client.get_system_status()
    print(f"PLC Running: {status.is_running}")

    time.sleep(10)
    client.unsubscribe(handle)
    client.disconnect()
```
### Example 6: C#
```csharp
    using MPlc;

    var client = new PlcClient();
    var params = new ConnectionParams();
    params.ipAddress = "192.168.1.100";
    client.Connect(params);

    ushort value = client.ReadRegister(100);
    Console.WriteLine($"D100 = {value}");

    var status = client.GetSystemStatus();
    Console.WriteLine($"PLC Running: {status.IsRunning}");

    client.Disconnect();
```
----

## 8. Comparison with Vendor APIs
### Siemens S7 API
- What they do well: Clear separation of connection and data operations
- What we can improve: Modern C++ features (smart pointers, lambdas)
---
### Rockwell Logix API
- What they do well: Comprehensive error handling
- What we can improve: Simpler subscription model
---
### Mitsubishi MC Protocol
- What they do well: Batch operations for performance
- What we can improve: Type-safe data access
---

## 9. Implementation Status (UPDATED)

| Phase | Component | Status |
|-------|-----------|--------|
| 1 | Core C Library (packet_maker + client_lib) | ✅ Complete |
| 2 | All 11 Fatek Protocol Commands (40H-4EH) | ✅ Complete |
| 3 | Modern C++ Wrapper (RAII + Callbacks) | ✅ Complete |
| 4 | Python Bindings (pybind11) | ✅ Complete |
| 5 | C# Bindings (P/Invoke) | ✅ Complete |
| 6 | Unit Tests (8/8 passing) | ✅ Complete |
| 7 | Qt GUI Debug Tool | ✅ Complete |
| 8 | Documentation (Sphinx) | ✅ Complete |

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

| Device | Code | Description |
|--------|------|-------------|
| D | 0x44 | 16-bit Data Register |
| DD | 0x4444 | 32-bit Double Word Register |
| R | 0x52 | 16-bit General Register |
| DR | 0x4452 | 32-bit Double Register |
| F | 0x46 | 16-bit File Register |
| DF | 0x4446 | 32-bit Double File |
| WX | 0x5758 | 16-bit Word Input |
| WY | 0x5759 | 16-bit Word Output |
| WM | 0x574D | 16-bit Word Internal |

### C API Typed Functions

```c
// Read with type conversion
int plc_client_read_typed(PlcClient* client, const char* address, 
                          DataType type, void* outValue);

// Write with type conversion
int plc_client_write_typed(PlcClient* client, const char* address,
                           DataType type, const void* value);
```
---

### C++ API Typed Functions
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

### Python API Typed Functions
```python
# Read typed values
value = client.read_typed("DD100")
float_val = client.read_float(ExtendedDeviceType.DD, 100)

# Write typed values
client.write_typed("DD200", PlcValue(123.456))
client.write_float(ExtendedDeviceType.DD, 200, 123.456)
```
---
### C# API Typed Functions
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
- **Connection** - Configure and connect to PLC
- **Registers** - Read/write single/batch registers
- **Discrete** - Read/write discrete I/O with LED indicators
- **Random Access** - Mixed read/write with dynamic items
- **Control** - PLC RUN/STOP, System Status
- **Diagnostics** - Loopback test, Enable status
- **Log** - Real-time logging with save capability

See `DEBUG_TOOL.md` for complete documentation.

---
# Proposed API Features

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

## 11. Version
**Version:** 1.0.1
**Last Updated:** 2026-05-18
**Status:** Ready