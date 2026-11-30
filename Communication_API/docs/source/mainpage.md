# **Fatek Communication SDK**
[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()

## Overview

The **Fatek Communication SDK** is a professional-grade software development kit for communicating with Fatek PLCs. It provides a complete solution for industrial automation applications.

In simple terms: This SDK lets your software talk to Fatek PLCs.

The SDK supports **two protocols** with one unified API:

- **Binary protocol (M-Series)** — the FATEK binary wire format, implemented by `packet_maker`
- **ASCII protocol (FBs-Series)** — the FATEK text wire format, implemented by `ascii_protocol`

The protocol is fixed at compile time (`FATEK_PROTOCOL=BINARY`, `=ASCII`, `=COMBINED`) or selected at runtime (COMBINED builds). Every application-level API — C, C++, Python, C# — is protocol-agnostic.

| **Installed Structure** | [`installed_folder_structure`](installed_folder_structure.md) | SDK installation layout |

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

## Documentation Navigation

| Module | Documentation | Description |
|--------|---------------|-------------|
| **Packet Maker** | [`packet_maker`](packet_maker/packet_maker.md) | Binary protocol (CRC, frame builder/parser, address parser) |
| **ASCII Protocol** | [`ascii_protocol`](ascii_protocol/ascii_protocol.md) | ASCII protocol (LRC, frame builder/parser, address parser) |
| **Client Library** | [`client_lib`](client_lib/client_lib.md) | Protocol-aware C API for PLC communication |
| **C++ Wrapper** | [`MPlcClient`](cpp_wrapper/MPlcClient.md) | Modern C++ interface |
| **Python Bindings** | [`mplc`](python_binding/mplc_bindings.md) | Python interface |
| **C# Bindings** | [`MPlcClient`](csharp_binding/csharp_MPlcClient.md) | C# interface |
| **DLL Exports** | [`DLL_EXPORTS`](DLL_EXPORTS.md) | DLL export reference for `client_lib.dll`, `packet_maker.dll`, `ascii_protocol.dll` |

## Installation
1. Run `MPlc_Binary_Setup_V1.2.0.exe` or `FBsSDK_ASCII_Setup_V1.2.0.exe` as Administrator.
2. Follow the installation wizard. You can optionally check "Add to System Environment Variables".
3. SDK is installed to:
   - Binary SDK: `C:\Program Files\FATEK\PLC_SDK\Binary`
   - ASCII SDK: `C:\Program Files\FATEK\PLC_SDK\ASCII`

## Example Programs

> **💡 Note:** All example source files are installed with the SDK.
```text
Binary:   C:\Program Files\FATEK\PLC_SDK\Binary\MPLC_examples\
ASCII:    C:\Program Files\FATEK\PLC_SDK\ASCII\FBs_ASCII_examples\
```

## Build Modes

| CMake option | Protocols | DLLs built |
|---|---|---|
| `-DFATEK_PROTOCOL=BINARY` | Binary only (M-Series) | `client_lib.dll`, `packet_maker.dll` |
| `-DFATEK_PROTOCOL=ASCII` | ASCII only (FBs-Series) | `client_lib.dll`, `ascii_protocol.dll` |
| `-DFATEK_PROTOCOL=COMBINED` | Both, runtime selectable | `client_lib.dll`, `packet_maker.dll`, `ascii_protocol.dll` |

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

In COMBINED builds, `plc_client_set_protocol()` (C), `Client::setProtocol()` (C++), `Client.set_protocol()` (Python), and `PlcClient.SetProtocol()` (C#) select the protocol at runtime.

## Features

### Protocol Support — Binary (M-Series)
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

### Protocol Support — ASCII (FBs-Series)
| Command | Name | Description |
|---------|------|-------------|
| "40"    | System Status | Read PLC system status |
| "41"    | RUN/STOP | Control PLC execution |
| "42"    | Single Discrete | Control single discrete point |
| "43"    | Enable Status | Read enable/disable status |
| "44"    | Read Discrete | Read multiple discrete points |
| "45"    | Write Discrete | Write multiple discrete points |
| "46"    | Read Register | Read register values |
| "47"    | Write Register | Write register values |
| "48"    | Random Read | Mixed random read (per-item in ASCII) |
| "49"    | Random Write | Mixed random write (per-item in ASCII) |
| "4E"    | Loopback | Communication test (no ERR byte in echo) |
| "53"    | Detail Status | Extended PLC status |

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
- **Protocol dispatch** - Same API for both M-Series and FBs-Series
- **Alignment enforcement** - WX/WY/WM and DWX/DWY/DWM stride checks per protocol

## Architecture
```
┌─────────────────────────────────────────────────────────────────┐
│                    Language Bindings                            │
│       (Python - pybind11, C# - P/Invoke, Future - Java/JNI)     │
├─────────────────────────────────────────────────────────────────┤
│                    C++ Wrapper Layer                            │
│        (RAII, Exceptions, Lambdas, Smart Pointers)              │
├─────────────────────────────────────────────────────────────────┤
│                  C Client Library (client_lib)                  │
│  (Connection Mgmt, Read/Write, Batch, Random, Control,          │
│   Protocol Dispatch)                                            │
├─────────────────────────────────────────────────────────────────┤
│            Protocol Library (compile-time / runtime)            │
│                                                                 │
│   Binary (M-Series)         ASCII (FBs-Series)                  │
│   packet_maker              ascii_protocol                      │
│   (CRC16-Modbus,            (LRC sum-mod-256,                   │
│    Frame Builder/Parser)    Frame Builder/Parser)               │
└─────────────────────────────────────────────────────────────────┘
```

## Tools
### Debug Tool (Qt GUI)

The SDK includes a complete Qt-based graphical debug tool that auto-detects which protocol DLL is next to `client_lib.dll` at load time:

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
Location (binary): C:\Program Files\MPlcSDK_Binary_V1.2.0\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe
```
How to Launch: Start Menu → M-PLC SDK → Interactive Test
---

## Quick Start
### C Example (binary)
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

### C Example (ASCII over serial)
```c
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();

    /* FBs-Series defaults: COM7, 9600, 7E1, station 1 */
    plc_client_connect_serial(client, "COM7", 9600, 7, 1, 'E', 1, 3000);

    uint32_t value;
    plc_client_read_string(client, "D100", &value);
    printf("D100 = %u\n", value);

    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}
```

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
| `Packet Maker`    | [`packet_maker`](packet_maker/packet_maker.md)        | Binary protocol (M-Series)   |
| `CRC Module`      | [`fatek_crc`](packet_maker/fatek_crc.md)           | CRC16-Modbus                 |
| `Protocol Module` | [`fatek_protocol`](packet_maker/fatek_protocol.md)      | Binary frame builder/parser  |
| `Address Parser`  | [`address_parser`](packet_maker/address_parser.md)      | Binary address parser        |
| `ASCII Protocol`  | [`ascii_protocol`](ascii_protocol/ascii_protocol.md)     | ASCII protocol (FBs-Series)  |
| `LRC Module`      | [`fatek_lrc`](ascii_protocol/fatek_lrc.md)           | LRC sum-mod-256              |
| `ASCII Frame Builder` | [`fatek_ascii_protocol`](ascii_protocol/fatek_ascii_protocol.md) | ASCII frame builder/parser |
| `ASCII Address Parser` | [`fatek_ascii_address_parser`](ascii_protocol/fatek_ascii_address_parser.md) | ASCII address parser |
| `Client Library`  | [`client_lib`](client_lib/client_lib.md)          | Main protocol-aware C API    |
| `PLC Client`      | [`plc_client`](client_lib/plc_client.md)          | All C functions              |
| `Serial Transport`| [`serial_transport`](client_lib/serial_transport.md)    | Serial communication         |
| `TCP Transport`   | [`tcp_transport`](client_lib/tcp_transport.md)       | TCP/IP communication         |
| `C++ Wrapper`     | [`MPlcClient`](cpp_wrapper/MPlcClient.md)          | Modern C++ interface         |
| `Python Bindings` | [`mplc_bindings`](python_binding/mplc_bindings.md)       | Python interface             |
| `C# Bindings`     | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md)   | C# interface                 |

## Example Programs

> **💡 Note:** All example source files are installed with the SDK.
```text
Binary:   C:\Program Files\FATEK\PLC_SDK\Binary\MPLC_examples\
ASCII:    C:\Program Files\FATEK\PLC_SDK\ASCII\FBs_ASCII_examples\
Combined: C:\Program Files\FATEK\PLC_SDK\Combined  (both trees)[optional]
```

### C Examples — Binary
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

### C Examples — ASCII
| File                      | Purpose                               |
|---------------------------|---------------------------------------|
| `ascii_basic_read.c`      | Read a register over ASCII (FBs)      |
| `ascii_basic_write.c`     | Write a register over ASCII (FBs)     |
| `ascii_discrete.c`        | Discrete I/O over ASCII (FBs)         |
| `ascii_loopback.c`        | Loopback over ASCII (FBs)             |

### C++ Examples
| File              | Purpose                                |
|-------------------|----------------------------------------|
| `cpp_example.cpp` | Modern C++ with RAII and callbacks (binary) |
| `ascii_cpp_example.cpp` | Modern C++ with ASCII protocol   |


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
| `plc_client.h`   | Main C API (both protocols)          | [`plc_client`](client_lib/plc_client.md)      |
| `fatek_protocol.h` | Binary protocol frame builder/parser | [`fatek_protocol`](packet_maker/fatek_protocol.md)  |
| `fatek_lrc.h`    | ASCII LRC checksum                   | [`fatek_lrc`](ascii_protocol/fatek_lrc.md)  |
| `fatek_ascii_protocol.h` | ASCII frame builder/parser   | [`fatek_ascii_protocol`](ascii_protocol/fatek_ascii_protocol.md) |
| `fatek_ascii_address_parser.h` | ASCII address parser   | [`fatek_ascii_address_parser`](ascii_protocol/fatek_ascii_address_parser.md) |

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
- [`connectSerial()`](cpp_wrapper/MPlcClient.md#connectserial) / [`connectEthernet()`](cpp_wrapper/MPlcClient.md#connectethernet) - Primitive-argument connect
- [`setProtocol()`](cpp_wrapper/MPlcClient.md#setprotocol) - Runtime protocol selection (COMBINED only)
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
- `protocol` - `MPlc::ProtocolType` (COMBINED only)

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
1. Run `MPlcSDK_Binary_Setup_V1.2.0.exe` or `FBsSDK_ASCII_Setup_V1.2.0.exe` as Administrator
2. Follow the installation wizard
3. SDK installed to:
   - Binary SDK: `C:\Program Files\MPlcSDK_Binary_V1.2.0`
   - ASCII SDK: `C:\Program Files\MPlcSDK_ASCII_V1.2.0`
---

## Building from Source [FOR DEVELOPERS]
- open terminal in the Project folder: `Communication_API`
> 🛠️ This will just build the neccessary dll's, libary files and executable which are majorly needed.

### Build commands
```powershell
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

**Run unit tests (per build dir):**

```powershell
cd build-binary
ctest -C Release

cd ..\build-ascii
ctest -C Release

cd ..\build-combined
ctest -C Release
```

## Contact
- Website: https://fatek.com
- Documentation: [`Full Documentation`](https://www.fatek.com/en/download.php)


**Version:** 1.2.0 | **Last Updated:** 2026-11-28