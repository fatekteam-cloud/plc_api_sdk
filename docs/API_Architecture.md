# M-PLC Communication SDK - API Architecture

## Architecture Overview
```
    ┌─────────────────────────────────────────────────────────────────────────────┐
    │                           USER APPLICATIONS                                 │
    ├─────────────┬─────────────┬─────────────┬─────────────┬─────────────────────┤
    │ C/C++ App   │ Python App  │    C# App   │      Other Languages              │
    └──────┬──────┴──────┬──────┴──────┬──────┴──────┬──────┴─────────┬───────────┘
           │             │             │             │                │
           ▼             ▼             ▼             ▼                ▼
    ┌─────────────────────────────────────────────────────────────────────────────┐
    │                        LANGUAGE BINDINGS LAYER                              │
    │ ┌──────────────┐ ┌──────────────┐ ┌──────────────┐ ┌────────────────────┐   │
    │ │     C API    │ │   pybind11   │ │   P/Invoke   │ │   C++ (Wrapper)    │   │
    │ │ (ABI Stable) │ │   (Python)   │ │  (C#/.NET)   │ │      (C++)         │   │
    │ └──────────────┘ └──────────────┘ └──────────────┘ └────────────────────┘   │
    └─────────────────────────────────────────────────────────────────────────────┘
                                        │
    ┌───────────────────────────────────▼─────────────────────────────────────────┐
    │                     C++ WRAPPER (MPlcClient.hpp)                            │
    │ ┌─────────────────────────────────────────────────────────────────────────┐ │
    │ │                 • RAII Pattern • Exception Handling                     │ │
    │ │                 • Smart Pointers • Lambda Callbacks                     │ │
    │ │                 • Type-safe Interfaces • Thread-safe Operations         │ │
    │ └─────────────────────────────────────────────────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────────────────────┘
                                       │
    ┌──────────────────────────────────▼──────────────────────────────────────────┐
    │                     C CLIENT LIBRARY (plc_client)                           │
    │ ┌─────────────────────────────────────────────────────────────────────────┐ │
    │ │              • Connection Management • Read/Write Operations            │ │
    │ │              • Batch Operations • Random Mixed Access                   │ │
    │ │              • PLC Control Commands • Subscription/Polling              │ │
    │ │              • Error Handling • Statistics Collection                   │ │
    │ └─────────────────────────────────────────────────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────────────────────┘
                                        │
    ┌───────────────────────────────────▼─────────────────────────────────────────┐
    │                       PROTOCOL LAYER (packet_maker)                         │
    │ ┌─────────────────────────────────────────────────────────────────────────┐ │
    │ │               • CRC16-Modbus Calculator • Frame Builder (Query)         │ │
    │ │               • Frame Parser (Response) • Address Parser                │ │
    │ │               • All 11 Fatek Commands (40H-4EH)                         │ │
    │ └─────────────────────────────────────────────────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────────────────────┘
                                        │
    ┌───────────────────────────────────▼─────────────────────────────────────────┐
    │                          TRANSPORT LAYER (TCP)                              │
    │ ┌─────────────────────────────────────────────────────────────────────────┐ │
    │ │                 • Cross-platform Socket (Windows/Linux)                 │ │
    │ │                 • Timeout Handling • Auto-reconnection                  │ │
    │ │                 • Thread-safe Operations • Non-blocking I/O             │ │
    │ └─────────────────────────────────────────────────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────────────────────┘
```
---
## 1.  Module Breakdown
### 1.1  Packet Maker Library (`packet_maker`)
- **Purpose:** Pure C library for building/parsing Fatek protocol frames
- **Components:**
- `fatek_protocol.h/c` - Frame builder and parser
- `fatek_crc.h/c`      - CRC16-Modbus implementation

- **Key Functions:**
```c
    int fatek_build_query(uint8_t stationId, uint8_t command, 
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame);

    int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                            uint8_t* outStationId, uint8_t* outCommand,
                            uint8_t* outError, uint8_t** outData, 
                            size_t* outDataLen);

    uint16_t fatek_calculate_crc(const uint8_t* data, size_t len);
```
---
### 1.2 Client Library (`client_lib`)
- **Purpose:** High-level C client for PLC communication
- **Components:**
- `plc_client.h/c`    - Main client API
- `tcp_transport.h/c` - Cross-platform TCP transport

- **Key Functions:**

```c
    // Lifecycle
    PlcClient* plc_client_create(void);
    void plc_client_destroy(PlcClient* client);
    int plc_client_connect(PlcClient* client, const ConnectionParams* params);

    // Data Operations
    int plc_client_read_register(PlcClient* client, uint16_t address, uint16_t* value);
    int plc_client_write_register(PlcClient* client, uint16_t address, uint16_t value);
    int plc_client_read_registers(PlcClient* client, uint16_t startAddress, 
                                uint16_t count, uint16_t* values);
```
---
### 1.3 C++ Wrapper (`cpp_wrapper`)
- **Purpose:** Modern C++ interface with RAII and exceptions
- **Components:**
-`MPlcClient.hpp/cpp` - C++ wrapper class

- **Key Features:**

```cpp
    class Client {
    public:
        Client();  // RAII - auto cleanup
        void connect(const ConnectionParams& params);
        uint16_t readRegister(uint16_t address);
        void writeRegister(uint16_t address, uint16_t value);
        
        // Lambda callbacks
        SubscriptionHandle subscribeRegister(uint16_t address, 
                                            DataChangeCallback callback, 
                                            int intervalMs = 1000);
    };
```
---
## Language Bindings

|Language	|   Technology	|   Entry Point   |
|-----------|---------------|-----------------|
|Python	    |   pybind11	|   import mplc   |
|C#/.NET	|   P/Invoke    |	using MPlc;   |

---
## Protocol Command Support

|CMD	|       Name	        |  Implemented  | Tested |
|-------|-----------------------|---------------|--------|
|40H	|    System Status	    |   ✅         |	   ✅  |
|41H	|   RUN/STOP Control	|   ✅         |	   ✅  |
|42H	|   Single Discrete	    |   ✅         |	   ✅  |
|43H	|   Read Enable Status	|   ✅         |	   ✅  |
|44H	|   Read Discrete	    |   ✅         |	   ✅  |
|45H	|   Write Discrete	    |   ✅         |	   ✅  |
|46H	|   Read Register	    |   ✅         |	   ✅  |
|47H	|   Write Register  	|   ✅         |	   ✅  |
|48H	|   Random Read	        |   ✅         |	   ✅  |
|49H	|   Random Write    	|   ✅         |	   ✅  |
|4EH	|   Loopback Test	    |   ✅         |	   ✅  |

---
## Data Flow Diagram

```text
                            User Code
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 1. Create Client: client = new PlcClient()                              │
    │ 2. Configure: params.ip = "192.168.1.100", params.port = 500            │
    │ 3. Connect: client.connect(params)                                      │
    └─────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 4. Build Request: fatek_build_query(stationId, CMD_READ_REGISTER, ...)  │
    │    Output: [0x51][0x10][Length][Payload][CRC][0x55AA]                   │
    └─────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 5. Send via TCP: tcp_send(frame, frameLen)                              │
    └─────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 6. Receive Response: tcp_receive(buffer, size)                          │
    └─────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 7. Parse Response: fatek_parse_response(frame, len, ...)                │
    │    Verify CRC, Extract payload, Check error code                        │
    └─────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────────────┐
    │ 8. Return to User: value = response_data                                │
    └─────────────────────────────────────────────────────────────────────────┘
```
---

## Thread Safety Model
``` text
    ┌─────────────────────────────────────────────────────────────────────────┐
    │                         USER APPLICATION                                │
    │          ┌─────────────────┐         ┌─────────────────┐                │
    │          │   Thread 1      │         │   Thread 2      │                │
    │          │ readRegister()  │         │ writeRegister() │                │
    │          └────────┬────────┘         └────────┬────────┘                │
    │                   │                           │                         │
    │                   └───────────┬───────────────┘                         │
    │                               ▼                                         │
    │  ┌────────────────────────────────────────────────────────────────────┐ │
    │  │                    MUTEX PROTECTED ZONE                            │ │
    │  │  ┌──────────────────────────────────────────────────────────────┐  │ │
    │  │  │              Transport Layer (Socket Operations)             │  │ │
    │  │  └──────────────────────────────────────────────────────────────┘  │ │
    │  └────────────────────────────────────────────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────────────────┘
```
---
## Error Handling Flow
``` text
            User Operation
                │
                ▼
        ┌─────────────────┐
        │ Execute Request │
        └────────┬────────┘
                 │
                 ▼
            ┌────────┐
            │ Success│────► Return Result
            └────────┘
                │
                ▼
            ┌─────────┐
            │  Error  │
            └────┬────┘
                 │
        ┌────────▼────────────────────────────────────────────────┐
        │                             │                           │
        ▼                             ▼                           ▼
    ┌──────────────┐          ┌──────────────┐  ┌──────────────────────────┐
    │ C Library    │          │ C++ Wrapper  │  │ Python/C# Bindings       │
    │ Return -1    │          │ Throw        │  │ Raise Exception          │
    │ + error code │          │ PlcException │  │                          │
    └──────────────┘          └──────────────┘  └──────────────────────────┘
```
---
## Multi-Language Architecture
``` text
    ┌─────────────────────────────────────────────────────────────────────────┐
    │                         CORE (C Library)                                │
    │                    client_lib.dll + packet_maker.dll                    │
    └─────────────────────────────────────────────────────────────────────────┘
                                        │
                ┌───────────────────────┼───────────────────────┐
                │                       │                       │
                ▼                       ▼                       ▼
    ┌───────────────────┐   ┌───────────────────┐   ┌───────────────────┐
    │   C++ Wrapper     │   │   Python Binding  │   │   C# Binding      │
    │   (Static Lib)    │   │   (pybind11)      │   │   (P/Invoke)      │
    ├───────────────────┤   ├───────────────────┤   ├───────────────────┤
    │ • RAII            │   │ • import mplc     │   │ • using MPlc      │
    │ • Exceptions      │   │ • Native types    │   │ • IDisposable     │
    │ • Lambdas         │   │ • Callbacks       │   │ • Events          │
    └───────────────────┘   └───────────────────┘   └───────────────────┘
```
---
### Build System (`CMake`)
```text
    Communication_API/
    ├── CMakeLists.txt              # Root configuration
    ├── packet_maker/               # Protocol library
    ├── client_lib/                 # Client library
    ├── cpp_wrapper/                # C++ wrapper
    ├── python_bindings/            # Python bindings
    ├── c#_bindings/                # Csharp bindings
    ├── tests/                      # Unit tests
    └── examples/                   # Example applications
```

#### Targets
|Platform      |	Library Type   |    	        Output                |
|--------------|-------------------|--------------------------------------|
|Windows       |	DLL	           |    client_lib.dll, packet_maker.dll  |
|Windows       |	Static LIB	   |    client_lib.lib, packet_maker.lib  |
|Python        |	PYD	           |    mplc.pyd (Windows)                |
|C#	           |   DLL Reference   |    MPlcSDK.dll                       |


