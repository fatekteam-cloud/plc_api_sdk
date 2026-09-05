# M-PLC Communication SDK

[![Tests](https://img.shields.io/badge/tests-8%2F8-brightgreen)]()
[![Version](https://img.shields.io/badge/version-1.0.11-blue)]()
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)]()
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue)]()
[![Qt](https://img.shields.io/badge/Qt-6.8.3-brightgreen)]()

Professional communication SDK for Fatek M-Series PLCs with multi-language support.

> **⚠️ Note:** This project is actively developed and tested with actual M-PLC hardware.

---

## 📚 Documentation

- **[User Manual](../Communication_API/docs/source/User_Manual.md)** - Complete user guide for installation and usage
- **[API Reference](../docs/API_DESIGN.md)** - Full API documentation
- **[Developer Guide](#prerequisites)** - Build instructions for developers

---

## ✨ Features

### Core Features
- ✅ **All 11 Fatek Protocol Commands** (40H-4EH)
- ✅ **Pure C/C++ Implementation** (no Qt dependencies in SDK core)
- ✅ **Cross-platform** - Windows 10/11, Linux (Ubuntu 20.04+)
- ✅ **Thread-safe** - Safe for multi-threaded SCADA/HMI applications
- ✅ **Modern C++17 Wrapper** - RAII, smart pointers, lambda callbacks
- ✅ **Zero External Dependencies** - Standard libraries only

### Multi-Language Support
| Language | Binding Technology | Entry Point |
|----------|-------------------|-------------|
| **C** | Native API | `#include "plc_client.h"` |
| **C++** | RAII Wrapper | `#include "MPlcClient.hpp"` |
| **Python** | pybind11 | `import mplc` |
| **C#/.NET** | P/Invoke | `using MPlc;` |

### Debug Tool (Qt GUI)
- ✅ **7 Fully Functional Tabs** - Connection, Registers, Discrete, Random Access, Control, Diagnostics, Log
- ✅ **Real-time LED Indicators** for Y0-Y7 status
- ✅ **Dynamic Random Mixed Access** - Add/remove items dynamically
- ✅ **Interactive Testing** - No coding required
- ✅ **Built-in Logging** with save capability

---

## 🚀 Quick Start

### C API
```c
#include "plc_client.h"

PlcClient* client = plc_client_create();
ConnectionParams params = {"192.168.2.4", 501, 3000, 3, 1};
plc_client_connect(client, &params);

uint32_t value;
plc_client_read_string(client, "D100", &value);
printf("D100 = %d\n", value);

plc_client_destroy(client);
```

### C++ API
```cpp
#include "MPlcClient.hpp"

MPlc::Client client;
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
client.connect(params);

uint16_t value = client.readUInt16("D100");
std::cout << "D100 = " << value << std::endl;
```

### C# API
```csharp
using MPlc;

using var client = new PlcClient();
var params = new ConnectionParams { ipAddress = "192.168.2.4" };
client.Connect(params);
ushort value = client.ReadUInt16("D100");
Console.WriteLine($"D100 = {value}");
```

### Python API
```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
client.connect(params)
value = client.read_uint16_str("D100")
print(f"D100 = {value}")
```

---

## 📦 Installation

### Option 1: Installer (Recommended)

1. Download `MPlcSDK_Setup_V1.0.11.exe`
2. Run as Administrator
3. Follow installation wizard
4. SDK installs to `C:\Program Files\MPlcSDK_V1.0.11`

Installer includes:

- Core SDK DLLs and headers
- C++ wrapper libraries
- Python bindings (.pyd)
- C# bindings (.dll)
- Debug Tool (Qt GUI)
- Complete examples
- Documentation

### Option 2: Manual Build (Developers Only)

```bash
git clone <repository-url>
cd Communication_API
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Environment Setup

After installation, the installer automatically:

- Adds `C:\Program Files\MPlcSDK_V1.0.11\bin` to system PATH
- Sets `MPLC_SDK_ROOT`, `MPLC_SDK_BIN`, `MPLC_SDK_TOOLS`, `MPLC_SDK_BINDINGS` environment variables

If Debug Tool doesn't open:

- Restart your computer (to refresh PATH)
- Or manually add `C:\Program Files\MPlcSDK_V1.0.11\bin` to PATH
- Or copy `client_lib.dll` and `packet_maker.dll` to the debug tool folder

---

## 🛠️ SDK Components

### [`Installed Directory Structure`](./Communication_API/docs/source/installed_folder_structure.md)

```
C:\Program Files\MPlcSDK_V1.0.11\
│\
├── bin\                                        # Runtime Binaries (DLLs)\
│ ├── client_lib.dll                            # Core C client library\
│ ├── packet_maker.dll                          # Protocol handling library\
│\
├── library\                                    # Static Libraries (.lib)\
│ ├── client_lib.lib                            # C client (dynamic import)\
│ ├── client_lib_static.lib                     # C client (static linking)\
│ ├── cpp_wrapper.lib                           # C++ wrapper library\
│ ├── packet_maker.lib                          # Protocol (dynamic import)\
│ ├── packet_maker_static.lib                   # Protocol (static linking)\
│ └── mplc.lib                                  # Combined library\
│\
├── include\                                    # Header Files (.h, .hpp)\
│ ├── plc_client.h                              # Main C API\
│ ├── fatek_protocol.h                          # Protocol constants\
│ ├── address_parser.h                          # Address parser\
│ └── MPlcClient.hpp                            # C++ wrapper\
│\
├── M_PLC_Debug_tools\                          # Executable Tools\
│ ├── mplc_interactive_test_CLI.exe                 # Interactive test utility\
│ ├── MPlcDebugTool.exe                         # Qt GUI Debug Tool\
│ ├── Qt6Core.dll                               # Qt runtime dependencies\
│ ├── Qt6Widgets.dll\
│ ├── Qt6Gui.dll\
│ ├── Qt6Network.dll\
│ ├── Qt6SerialPort.dll\
│ └── platforms\                                # Qt platform plugin\
│ └── qwindows.dll\
│\
├── library_bindings\                           # Language Bindings\
│ ├── python\                                       # Python bindings\
│ │ ├── mplc.pyd                                    # Python module\
│ └── csharp\                                   # C# bindings\
│ ├── MPlcSDK.dll                                   # C# assembly\
│ ├── MPlcClient.cs                                 # Source code\
│ ├── MPlcSDK.csproj                                # Project file\
│\
├── MPLC_examples\                              # Example Source Code\
│ ├── c\                                        # C examples\
│ │ ├── basic_read.c\
│ │ ├── basic_write.c\
│ │ ├── batch_operations.c\
│ │ ├── discrete_operations.c\
│ │ ├── discrete_write_verify.c\
│ │ ├── enable_disable_test.c\
│ │ ├── enable_status.c\
│ │ ├── full_test.c\
│ │ ├── loopback_test.c\
│ │ ├── mplc_interactive_test_CLI.c\
│ │ ├── plc_control.c\
│ │ ├── random_access.c\
│ │ ├── register_write_verify.c\
│ │ ├── test_real_plc.c\
│ │ ├── test_system_status.c\
│ │ └── CMakeLists.txt\
│ ├── cpp\                                      # C++ examples\
│ │ ├── cpp_example.cpp\
│ │ ├── cpp_callbacks_example.cpp\
│ │ └── CMakeLists.txt\
│ ├── python\                                   # Python examples\
│ │ ├── python_example.py\
│ │ └── CMakeLists.txt\
│ └── csharp\                                   # C# examples\
│ ├── Program.cs\
│ └── MPlcSDK.csproj\
│\
├── docs\                                            # Documentation (HTML)
│   ├── client_lib/                                     # Code detailed documentation
│   ├── cpp_wrapper/
│   ├── csharp_bindings/
│   ├── python_binding/
│   ├── packet_maker/
│   ├── user_manual/
│   ├── index.html                                   # Main documentation entry
│   ├── mainpage.html                                # SDK overview
│   ├── API_DESIGN.html                              # API design specification
│   ├── CLIENT_LIB_TEST.html                         # Client library test doc
│   ├── CPP_WRAPPER_TEST.html                        # C++ wrapper test doc
│   ├── DEBUG_TOOL.html                              # Debug tool doc
│   ├── MULTI_LANGUAGE_TEST.html                     # Multi-language bindings test
│   ├── SERIAL_COMMUNICATION.html                    # Serial communication guide
│   ├── USB_COMMUNICATION.html                       # USB communication guide
│   ├── genindex.html                                # Generated index
│   ├── search.html                                  # Search page
│   └── searchindex.js                               # Search index
│
└── Uninstall.exe                               # Uninstaller
```

---

## 🖥️ Debug Tool

The Debug Tool is a complete Qt-based GUI application for testing all SDK functionality without writing code.

### Launching the Debug Tool

**Method 1:** Start Menu → M-PLC SDK → Debug Tool

**Method 2:** Desktop shortcut "M-PLC SDK Debug Tool"

**Method 3:** Command line:

```bash
cd "C:\Program Files\MPlcSDK_V1.0.11\tools"
.\MPlcDebugTool.exe
```

### Debug Tool Tabs

| Tab | Features |
|-----|----------|
| Connection | Set IP, Port, Timeout, Connect/Disconnect |
| Registers | Read/Write single/batch registers (16-bit, 32-bit, Float) |
| Discrete | Read/Write single/batch discrete points with LED indicators |
| Random Access | Mixed read/write with dynamic item management |
| Control | PLC RUN/STOP, System Status |
| Diagnostics | Loopback test, Enable status read |
| Log | Real-time logging with save to file |

---

## 💻 Usage Examples

### C - Read Register (String Address)

```c
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    
    if (plc_client_connect(client, &params) == 0) {
        uint32_t value;
        plc_client_read_string(client, "D100", &value);
        printf("D100 = %u\n", value);
        plc_client_disconnect(client);
    }
    
    plc_client_destroy(client);
    return 0;
}
```

### C++ - Subscribe with Lambda

```cpp
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;
    MPlc::ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    client.connect(params);
    
    // Subscribe to D100 with callback
    auto handle = client.subscribeRegisterEx(0x44, 100, 
        [](const std::string& addr, uint32_t value) {
            std::cout << addr << " changed to: " << value << std::endl;
        }, 500);
    
    std::this_thread::sleep_for(std::chrono::seconds(10));
    client.unsubscribe(handle);
    client.disconnect();
    return 0;
}
```

### Python - Batch Read

```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
client.connect(params)

# Read 10 registers in one request
values = client.read_registers_ex(mplc.ExtendedDeviceType.D, 100, 10)
for i, v in enumerate(values):
    print(f"D{100+i} = {v}")

client.disconnect()
```

### C# - Read Float

```csharp
using MPlc;

using var client = new PlcClient();
var params = new ConnectionParams { ipAddress = "192.168.2.4" };
client.Connect(params);

float pressure = client.ReadFloat("DR100");
Console.WriteLine($"Pressure = {pressure:F2} kPa");

client.Disconnect();
```

---

## 🧪 Testing

### Run All Tests (Developer)

```bash
cd build
ctest -C Release --output-on-failure
```

### Run Individual Tests (Developer)

```bash
cd build/bin

.\test_crc.exe                 # CRC16-Modbus validation
.\test_protocol.exe            # Frame builder/parser
.\test_discrete.exe            # Discrete operations (CMD 44H/45H)
.\test_random.exe              # Random mixed access (CMD 48H/49H)
.\test_control.exe             # PLC control (CMD 40H/41H/42H)
.\test_enable_loopback.exe     # Enable status & loopback (CMD 43H/4EH)
.\test_address_parser.exe      # Address parsing
.\test_data_types.exe          # Data type conversion
.\test_multi_thread.exe        # thread-safe and multi threading
```

### Test Results

```
100% tests passed, 0 tests failed out of 9

Test #1: test_crc ..................... Passed
Test #2: test_protocol ................ Passed
Test #3: test_discrete ................ Passed
Test #4: test_random .................. Passed
Test #5: test_control ................. Passed
Test #6: test_enable_loopback ......... Passed
Test #7: test_address_parser .......... Passed
Test #8: test_data_types .............. Passed
Test #9: test_multi_thread ............ Passed
```

> NEW TEST:
### Full Coverage Test
```bash

cd Communication_API/tests_full_coverage/
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release --target full_coverage_test
cd Communication_API/tests_full_coverage/build/bin/Release

Run: .\full_coverage_test.exe
```

### Test Results
```bash
------------------------------------------------------------
  FULL RANGE: D (0 to 4095)
------------------------------------------------------------
  Testing 4096 addresses...
  Writable: YES
  Progress: 100% (4096/4096 addresses)
  Results: 11520 passed, 768 failed
  Time: 193534 ms

  ......R,F,X,Y.....

------------------------------------------------------------
  FULL RANGE: C (0 to 255)
------------------------------------------------------------
  Testing 256 addresses...
  Writable: NO (read-only)
  Progress: 100% (256/256 addresses)
  Results: 256 passed, 0 failed
  Time: 312 ms
Disconnected from PLC

================================================================================
FULL RANGE TEST SUMMARY REPORT
================================================================================
  Total Tests:     123136
  Passed:          117242
  Failed:          5894
  Success Rate:    95.21%
  Total Addresses: 123136
  Duration:        1937019 ms

``` 
---

## 🔧 Building from Source [FOR DEVELOPERS]

### Prerequisites

- CMake 3.16+
- C/C++ Compiler (MSVC 2019+ or GCC 9+)
- (Optional) Qt 6.8.3+ for Debug Tool
- (Optional) Python 3.8+ for Python bindings
- (Optional) .NET 8.0+ for C# bindings

### Build SDK Core

```bash
# Navigate to project root
cd Communication_API

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build the SDK
cmake --build . --config Release

# Run tests (optional)
ctest -C Release
```

### Build Debug Tool (Qt GUI)

```bash
# Navigate to tools directory
cd Communication_API/tools/MPlcDebugTool

# Create build directory
mkdir build && cd build

# Configure with CMake (enable debug tool)
cmake .. -DBUILD_DEBUG_TOOL=ON -DCMAKE_BUILD_TYPE=Release

# Build the debug tool
cmake --build . --config Release
```

### Build Python Bindings

```bash
# Python bindings are built with the core SDK
# Ensure Python is installed and pybind11 is available
cd build
cmake .. -DBUILD_PYTHON_BINDINGS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Build C# Bindings

```bash
# C# bindings are built separately using dotnet
cd Communication_API/csharp_bindings
dotnet build -c Release
dotnet run --no-build -c Release
```

---

## 📊 Supported Protocol Commands

| CMD | Name | Description | Status |
|-----|------|-------------|--------|
| 40H | System Status | Read PLC status | ✅ |
| 41H | RUN/STOP | Control PLC execution | ✅ |
| 42H | Single Discrete | Control single point | ✅ |
| 43H | Enable Status | Read enable/disable | ✅ |
| 44H | Read Discrete | Read multiple bits | ✅ |
| 45H | Write Discrete | Write multiple bits | ✅ |
| 46H | Read Register | Read register values | ✅ |
| 47H | Write Register | Write register values | ✅ |
| 48H | Random Read | Mixed random read | ✅ |
| 49H | Random Write | Mixed random write | ✅ |
| 4EH | Loopback | Communication test | ✅ |

---

## 🐛 Troubleshooting

### Debug Tool Won't Open

| Issue | Solution |
|-------|----------|
| DLL not found | Restart PC or add `C:\Program Files\MPlcSDK_V1.0.11\bin` to PATH |
| Platform plugin error | Ensure `platforms\qwindows.dll` exists |

### Python Import Error

```bash
# Add python folder to PYTHONPATH
set PYTHONPATH=%PYTHONPATH%;C:\Program Files\MPlcSDK_V1.0.11\bindings\python

# Or copy .pyd to your project folder
copy "C:\Program Files\MPlcSDK_V1.0.11\bindings\python\mplc.pyd" .
```

### C# Build Error

```bash
# Copy DLLs to project folder
copy "C:\Program Files\MPlcSDK_V1.0.11\bin\*.dll" .
dotnet build
```

### Connection Failed

| Issue | Check |
|-------|-------|
| Wrong IP | Verify PLC IP in UperLogic |
| Wrong port | Port 501 (Fatek default) |
| Cable | Ethernet connection |
| Firewall | Allow port in Windows Firewall |

---

## 📞 Support

- Website: https://fatek.com
- Documentation: [`MPLC SDK`](../Communication_API/docs/source/mainpage.md)
- User Manual: [User Manual](../Communication_API/docs/source/User_Manual.md)

---

**Version:** 1.0.11  
**Last Updated:** 2026-09-04
**Status:** Ready