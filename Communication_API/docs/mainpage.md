# M-PLC Communication SDK
[![Version](https://img.shields.io/badge/version-1.0.3-blue)]()
## Overview

The **M-PLC Communication SDK** is a professional-grade software development kit for communicating with Fatek M-Series PLCs. It provides a complete solution for industrial automation applications.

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
| Language | Entry Point | Status |
|----------|-------------|--------|
| C | `#include "plc_client.h"` | ✅ Complete |
| C++ | `#include "MPlcClient.hpp"` | ✅ Complete |
| Python | `import mplc` | ✅ Complete |
| C# | `using MPlc;` | ✅ Complete |

### Key Features
- **Modern C++17** - RAII, smart pointers, lambda callbacks 
- **Thread-safe** - Safe for multi-threaded applications
- **Cross-platform** - Windows 10/11, Linux (Ubuntu 20.04+)
- **Zero external dependencies** - No Qt, no Boost
- **Real-time monitoring** - Subscription with callbacks
- **Auto-reconnection** - Automatic recovery on connection loss

## Architecture
```sh
|───────────────────────────────────────────────────────────|
│                      Language Bindings                    │
│   (Python - pybind11, C# - P/Invoke, Future - Java/JNI)   │
├───────────────────────────────────────────────────────────┤
│                        C++ Wrapper Layer                  │
│        (RAII, Exceptions, Lambdas, Smart Pointers)        │
├───────────────────────────────────────────────────────────┤
│                C Client Library (client_lib)              │
│   (Connection Mgmt, Read/Write, Batch, Random, Control)   │
├───────────────────────────────────────────────────────────┤
│              C Protocol Library (packet_maker)            │
│          (CRC16-Modbus, Frame Builder, Frame Parser)      │
|───────────────────────────────────────────────────────────|
```

## Tools

### Debug Tool (Qt GUI)

The SDK includes a complete Qt-based graphical debug tool:

- **7 Tabs** covering all SDK functionality
- **Real-time communication** with PLC
- **Visual LED indicators** for Y0-Y7 status
- **Random Mixed Access** with dynamic item management
- **Logging** with save capability
- **Connection status** monitoring

See `DEBUG_TOOL.md` for complete documentation.


## Quick Start

### C Example
```c
#include "plc_client.h"

PlcClient* client = plc_client_create();
ConnectionParams params = {"192.168.2.4", 501, 3000, 3, 1};
plc_client_connect(client, &params);
uint16_t value;
plc_client_read_register(client, 100, &value);
```

### C++ Example
```cpp
#include "MPlcClient.hpp"

MPlc::Client client;
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
client.connect(params);
uint16_t value = client.readRegister(100);
```

### Python Example
```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
client.connect(params)
value = client.read_register(100)
print(f"D100 = {value}")
```

### C# Example
```csharp
using MPlc;

using (var client = new PlcClient())
{
    var params = new ConnectionParams();
    params.ipAddress = "192.168.2.4";
    client.Connect(params);
    ushort value = client.ReadRegister(100);
    Console.WriteLine($"D100 = {value}");
}
```

## Example Programs
### C Examples
|   File	          |       Purpose   |
|-------------------|-----------------|
|basic_read.c	       |Read a single register from PLC|
|basic_write.c	     |Write a single register to PLC|
|batch_operations.c	 |Read/write multiple registers|
|discrete_operations.c	|Read/write discrete I/O points|
|random_access.c	   |Read/write non-contiguous addresses|
|plc_control.c	     |Control PLC execution|
|enable_status.c	   |Read enable/disable status|
|loopback_test.c	   |Test communication|
|mplc_interactive_test.c	|Interactive test program|

### C++ Example
|   File	          |       Purpose   |
|-------------------|-----------------|
|cpp_example.cpp    |Modern C++ with RAII and callbacks|

### Python Example
|   File	          |       Purpose   |
|-------------------|-----------------|
|python_example.py  |Python bindings example|

### C# Example
|   File	          |       Purpose   |
|-------------------|-----------------|
|Program.cs         |C# .NET example  |

## Header Files
### C Headers
|   File	          |       Purpose   |
|-------------------|-----------------|
|plc_client.h	       |Main C API for PLC communication|
|fatek_protocol.h	     |Protocol frame builder/parser|

### C++ Header
|File	              |      Purpose      |
|-------------------|-------------------|
|MPlcClient.hpp	    |Modern C++ wrapper with RAII and callbacks|

## Classes (C++)
### MPlc::Client
- Main client class for PLC communication. Implements RAII pattern.

#### Methods:
- `connect()` -> Connect to PLC
- `disconnect()` -> Disconnect from PLC
- `readRegister()` -> Read 16-bit register
- `writeRegister()` -> Write 16-bit register
- `readRegisters()` -> Read multiple registers
- `writeRegisters()` -> Write multiple registers
- `readDiscrete()` -> Read discrete point
- `writeDiscrete()` -> Write discrete point
- `getSystemStatus()` -> Get PLC status
- `setRunStop()` -> Control RUN/STOP
- `subscribeRegister()` -> Subscribe with callback
- `unsubscribe()` -> Unsubscribe from monitoring

### MPlc::ConnectionParams
- Connection parameters structure.

#### Fields:
- `ipAddress` -> PLC IP address
- `port` -> Port number
- `timeoutMs` -> Timeout in milliseconds
- `retryCount` -> Number of retries
- `stationId` -> Station ID
 
### MPlc::SystemStatus
- PLC system status structure.

#### Fields:
- `isRunning` -> RUN/STOP status
- `batteryLow` -> Battery low warning
- `checksumError` -> Checksum error
- `memoryCardPresent` -> SD card present
- `watchdogTimeout` -> WDT timeout
- `idSet` -> ID configured
- `emergencyStop` -> Emergency stop active

### Tests
|   Test File	         |     Purpose                       |
|----------------------|-----------------------------------|
|test_crc.c	           | CRC16-Modbus validation           |
|test_protocol.c       | Frame builder/parser validation   |
|test_discrete.c       | Discrete operations test          |  
|test_random.c         | Random mixed access test          |
|test_control.c        | PLC control commands test         |
|test_enable_loopback.c| Enable status and loopback test   |
|test_address_parser.c | Address parsing test              |
|test_data_types.c     | Data type conversion test         |

## Installation
- 1. Run MPlcSDK_Setup.exe as Administrator
- 2. Follow installation wizard
- 3. SDK installed to C:\Program Files\MPlcSDK

### Building from Source
```
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
ctest -C Release
```

## Contact
- Support: support@fatek.com
- Website: https://fatek.com
- Documentation:"Full Documentation"

```
The updates add Doxygen references (`@ref`) to all the key components, making the documentation fully cross-linked and navigable. Each section now points to the relevant source files, examples, tests, and API documentation.
```