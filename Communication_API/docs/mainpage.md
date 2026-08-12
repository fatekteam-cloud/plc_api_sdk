# **M-PLC Communication SDK**
[![Version](https://img.shields.io/badge/version-1.0.10-blue)]()

## Overview

The **M-PLC Communication SDK** is a professional-grade software development kit for communicating with Fatek M-Series PLCs. It provides a complete solution for industrial automation applications.

In simple terms: This SDK lets your software talk to Fatek PLCs.

| **Installed Structure** | [`installed_folder_structure`](installed_folder_structure.md) | SDK installation layout |

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)
## Documentation Navigation

| Module | Documentation | Description |
|--------|---------------|-------------|
| **Packet Maker** | [`packet_maker`](packet_maker/packet_maker.md) | CRC, Protocol, Address Parser |
| **Client Library** | [`client_lib`](client_lib/client_lib.md) | C API for PLC communication |
| **C++ Wrapper** | [`MPlcClient`](cpp_wrapper/MPlcClient.md) | Modern C++ interface |
| **Python Bindings** | [`mplc`](python_binding/mplc_bindings.md) | Python interface |
| **C# Bindings** | [`MPlcClient`](csharp_binding/csharp_MPlcClient.md) | C# interface |
| **DLL Exports** | [`DLL_EXPORTS`](DLL_EXPORTS.md) | **NEW: DLL export reference** |

## Features

### Protocol Support
| Command | Name | Description |
|---------|------|-------------|
| 40H     | System Status | Read PLC system status |
| 41H     | RUN/STOP | Control PLC execution |
| 42H     | Single Discrete | Control single discrete point |
| 43H     | Enable Status | Read enable/disable status |
| 44H     | Read Discrete | Read multiple discrete points |
| 45H     | Write Discrete | Write multiple discrete points |
| 46H     | Read Register | Read register values |
| 47H     | Write Register | Write register values |
| 48H     | Random Read | Mixed random read |
| 49H     | Random Write | Mixed random write |
| 4EH     | Loopback | Communication test |

### Multi-Language Support
| Language | Entry Point | Documentation |
|----------|-------------|---------------|
| C | `#include "plc_client.h"` | [`plc_client`](client_lib/plc_client.md) |
| C++ | `#include "MPlcClient.hpp"` | [`MPlcClient`](cpp_wrapper/MPlcClient.md) |
| Python | `import mplc` | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| C# | `using MPlc;` | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md) |

### Key Features
- **Modern C++17** - RAII, smart pointers, lambda callbacks 
- **Thread-safe** - Safe for multi-threaded applications
- **Cross-platform** - Windows 10/11, Linux (Ubuntu 20.04+)
- **Zero external dependencies** - No Qt, no Boost
- **Real-time monitoring** - Subscription with callbacks
- **Auto-reconnection** - Automatic recovery on connection loss

## Architecture
```
┌─────────────────────────────────────────────────────────────────┐
│                    Language Bindings                            │
│       (Python - pybind11, C# - P/Invoke, Future - Java/JNI)     │
├─────────────────────────────────────────────────────────────────┤
│                    C++ Wrapper Layer                            │
│        (RAII, Exceptions, Lambdas, Smart Pointers)              │
├─────────────────────────────────────────────────────────────────┤
│               C Client Library (client_lib)                     │
│       (Connection Mgmt, Read/Write, Batch, Random, Control)     │
├─────────────────────────────────────────────────────────────────┤
│               C Protocol Library (packet_maker)                 │
│           (CRC16-Modbus, Frame Builder, Frame Parser)           │
└─────────────────────────────────────────────────────────────────┘
```

## Tools
### Debug Tool (Qt GUI)

The SDK includes a complete Qt-based graphical debug tool:

| Tab | What You Can Do |
| --- | --- |
| Connection | Connect via Ethernet, Serial, or USB |
| Registers | Read/write 16-bit, 32-bit, and Float values |
| Discrete | Read/write discrete I/O with LED indicators |
| Control | PLC RUN/STOP, System Status, Single Discrete Control |
| Random | Random mixed read/write with dynamic items |
| Diagnostics | Loopback test, Enable status |
| Log | Real-time logging with save to file |

**Features:*
-   ✅ Real-time communication with PLC
-   ✅ Visual LED indicators for Y0-Y7 status
-   ✅ Status bar with color-coded feedback
-   ✅ Auto-update between tabs

See [`DEBUG_TOOL.md`](DEBUG_TOOL.md) for complete documentation.

### Interactive Test Tool (CLI)

A command-line utility to test all SDK functionality interactively.
```
Location:  `C:\Program Files\MPlcSDK_V1.0.10\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe`
```
How to Launch: Start Menu → M-PLC SDK → Interactive Test
---

## Quick Start
### C Example 
```c
#include "plc_client.h"

int main() {
    // 1. Create client
    PlcClient* client = plc_client_create();

    // 2. Set connection parameters
    ConnectionParams params = {"192.168.2.4", 501, 3000, 3, 1};

    // 3. Connect
    plc_client_connect(client, &params);

    // 4. Read D100
    uint16_t value;
    plc_client_read_register(client, 100, &value);
    printf("D100 = %d\n", value);

    // 5. Cleanup
    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}
```
[`Full C API Documentation`](client_lib/plc_client.md) →

### C++ Example
```cpp
#include "MPlcClient.hpp"
#include <iostream>

int main() {
    try {
        MPlc::Client client;
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.2.4";
        client.connect(params);

        uint16_t value = client.readRegister(100);
        std::cout << "D100 = " << value << std::endl;

    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return 0;
}
```

[`Full C++ Documentation`](cpp_wrapper/MPlcClient.md) →


### Python Example
```python
import mplc

# 1. Create client
client = mplc.Client()

# 2. Set connection parameters
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"

# 3. Connect
client.connect(params)

# 4. Read D100
value = client.read_register(100)
print(f"D100 = {value}")

# 5. Cleanup
client.disconnect()
```

[`Full Python Documentation`](python_binding/mplc_bindings.md) →

### C# Example
```csharp
using MPlc;

class Program {
    static void Main() {
        using (var client = new PlcClient()) {
            var params = new ConnectionParams();
            params.ipAddress = "192.168.2.4";

            client.Connect(params);
            ushort value = client.ReadRegister(100);
            Console.WriteLine($"D100 = {value}");
        }
    }
}
```

[`Full C# Documentation`](csharp_binding/csharp_MPlcClient.md) →

---

## Module Documentation
| Module            | File                     | Description                  |
|-------------------|--------------------------|------------------------------|
| `Packet Maker`    | [`packet_maker`](packet_maker/packet_maker.md)        | Protocol frame building      |
| `CRC Module`      | [`fatek_crc`](packet_maker/fatek_crc.md)           | CRC16-Modbus calculation     |
| `Protocol Module` | [`fatek_protocol`](packet_maker/fatek_protocol.md)      | Frame builder/parser         |
| `Address Parser`  | [`address_parser`](packet_maker/address_parser.md)      | Address string parser        |
| `Client Library`  | [`client_lib`](client_lib/client_lib.md)          | Main C API                   |
| `PLC Client`      | [`plc_client`](client_lib/plc_client.md)          | All C functions              |
| `Serial Transport`| [`serial_transport`](client_lib/serial_transport.md)    | Serial communication         |
| `TCP Transport`   | [`tcp_transport`](client_lib/tcp_transport.md)       | TCP/IP communication         |
| `C++ Wrapper`     | [`MPlcClient`](cpp_wrapper/MPlcClient.md)          | Modern C++ interface         |
| `Python Bindings` | [`mplc_bindings`](python_binding/mplc_bindings.md)       | Python interface             |
| `C# Bindings`     | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md)   | C# interface                 |

## Example Programs

> **💡 Note:** All example source files are installed with the SDK.
```
(C:\Program Files\MPlcSDK_V1.0.10\MPLC_examples\)
```

### C Examples
| File                      | Purpose                               |
|---------------------------|---------------------------------------|
| `basic_read.c`            | Read a single register from PLC       |
| `basic_write.c`           | Write a single register to PLC        |
| `batch_operations.c`      | Read/write multiple registers         |
| `discrete_operations.c`   | Read/write discrete I/O points        |
| `random_access.c`         | Read/write non-contiguous addresses   |
| `plc_control.c`           | Control PLC execution                 |
| `enable_status.c`         | Read enable/disable status            |
| `loopback_test.c`         | Test communication                    |
| `mplc_interactive_test_CLI.c` | Interactive test program              |

### C++ Examples
| File              | Purpose                                |
|-------------------|----------------------------------------|
| `cpp_example.cpp` | Modern C++ with RAII and callbacks     |


### Python Example
| File                | Purpose                   |
|---------------------|---------------------------|
| `python_example.py` | Python bindings example   |

### C# Example
| File          | Purpose              |
|---------------|----------------------|
| `Program.cs`  | C# .NET example      |


---
## Header Files
### C Headers
| File             | Purpose                              | Documentation        |
|------------------|--------------------------------------|----------------------|
| `plc_client.h`   | Main C API for PLC communication     | [`plc_client`](client_lib/plc_client.md)      |
| `fatek_protocol.h` | Protocol frame builder/parser       | [`fatek_protocol`](packet_maker/fatek_protocol.md)  |

### C++ Header
| File              | Purpose                                         | Documentation     |
|-------------------|-------------------------------------------------|-------------------|
| `MPlcClient.hpp`  | Modern C++ wrapper with RAII and callbacks      | [`MPlcClient`](cpp_wrapper/MPlcClient.md)   |

---
---
## Classes (C++)
### `MPlc::Client`
- Main client class for PLC communication. Implements RAII pattern.

#### **Documentation** : [`cpp_wrapper`](cpp_wrapper/MPlcClient.md)

### Methods:
- [`connect()`](cpp_wrapper/MPlcClient.md#connect) - Connect to PLC
- [`connectEx()`](cpp_wrapper/MPlcClient.md#connectex) - Extended connect
- [`disconnect()`](cpp_wrapper/MPlcClient.md#disconnect) - Disconnect from PLC
- [`readRegister()`](cpp_wrapper/MPlcClient.md#readregister) - Read 16-bit register
- [`writeRegister()`](cpp_wrapper/MPlcClient.md#writeregister) - Write 16-bit register
- [`readRegisters()`](cpp_wrapper/MPlcClient.md#readregisters) - Read multiple registers
- [`writeRegisters()`](cpp_wrapper/MPlcClient.md#writeregisters) - Write multiple registers
- [`readDiscrete()`](cpp_wrapper/MPlcClient.md#readdiscrete) - Read discrete point
- [`writeDiscrete()`](cpp_wrapper/MPlcClient.md#writediscrete) - Write discrete point
- [`getSystemStatus()`](cpp_wrapper/MPlcClient.md#getsystemstatus) - Get PLC status
- [`setRunStop()`](cpp_wrapper/MPlcClient.md#setrunstop) - Control RUN/STOP
- [`subscribeRegister()`](cpp_wrapper/MPlcClient.md#subscriberegister) - Subscribe with callback
- [`unsubscribe()`](cpp_wrapper/MPlcClient.md#unsubscribe) - Unsubscribe from monitoring

### `MPlc::ConnectionParams`
- Connection parameters structure.

#### **Documentation** : [`cpp_wrapper`](cpp_wrapper/MPlcClient.md)

### Fields:
- `ipAddress` - PLC IP address
- `port` - Port number
- `timeoutMs` - Timeout in milliseconds
- `retryCount` - Number of retries
- `stationId` - Station ID

### `MPlc::SystemStatus`
- PLC system status structure.

#### **Documentation** : [`cpp_wrapper`](cpp_wrapper/MPlcClient.md)

### Fields:
- `isRunning` - RUN/STOP status
- `batteryLow` - Battery low warning
- `checksumError` - Checksum error
- `memoryCardPresent` - SD card present
- `watchdogTimeout` - WDT timeout
- `idSet` - ID configured
- `emergencyStop` - Emergency stop active


## Installation
1. Run `MPlcSDK_Setup.exe` as Administrator
2. Follow installation wizard
3. SDK installed to `C:\Program Files\MPlcSDK_V1.0.10`
---

## Building from Source [FOR DEVELOPERS]
- open terminal in the Project folder: `Communication_API`
> 🛠️ This will just build the neccessary dll's, libary files and executable which are majorly needed.

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
ctest -C Release
```

## Contact
- Support: support@fatek.com
- Website: https://fatek.com
- Documentation: [`Full Documentation`](https://www.fatek.com/en/download.php)


**Version:** 1.0.10 | **Last Updated:** 2026-08-12

