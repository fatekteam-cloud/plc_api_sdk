# Fatek Communication SDK

[![Tests](https://img.shields.io/badge/tests-8%2F8-brightgreen)]()
[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)]()
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue)]()
[![Qt](https://img.shields.io/badge/Qt-6.8.3-brightgreen)]()

Professional communication SDK for Fatek PLCs with multi-language support. Supports both **Binary (M-Series)** and **ASCII (FBs-Series)** protocols with a unified API.

> **ℹ️ Note:** This project is actively developed and tested with actual Fatek PLC hardware.

---

## 📚 Documentation

- **[User Manual](../Communication_API/docs/source/user_manual/User_Manual.md)** - Complete user guide for installation and usage
- **[API Reference](../Communication_API/docs/source/API_DESIGN.md)** - Full API documentation
- **[Developer Guide](#-building-from-source-for-developers)** - Build instructions for developers

---

## ✨ Features

### Core Features
- ✅ **Dual Protocol Support** - Binary (M-Series) and ASCII (FBs-Series)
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

1. Download `MPlc_Binary_Setup_V1.2.0.exe` or `FBsSDK_ASCII_Setup_V1.2.0.exe`
2. Run as Administrator
3. Follow the installation wizard (you can optionally check "Add to System Environment Variables")
4. SDK installs to:
   - Binary: `C:\Program Files\FATEK\PLC_SDK\Binary`
   - ASCII: `C:\Program Files\FATEK\PLC_SDK\ASCII`

Installer includes:

- Core SDK DLLs and headers
- C++ wrapper libraries (`cpp_wrapper.lib`)
- Python bindings (.pyd)
- C# bindings (.dll)
- Debug Tool (Qt GUI)
- Complete examples
- Documentation
- CMake Package Config (`MPlcSDKConfig.cmake`)

### Option 2: Manual Build (Developers Only)

```bash
git clone <repository-url>
cd Communication_API
mkdir build-binary && cd build-binary
cmake .. -DFATEK_PROTOCOL=BINARY -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Environment Setup

During installation, you can optionally check "Add to System Environment Variables". If checked, it adds the SDK `bin` folder to your system PATH and sets the SDK root environment variables.

**CMake Integration (Recommended):**
The SDK installs a CMake Package Config file (`MPlcSDKConfig.cmake`). You don't need environment variables to compile. Just pass the prefix path:

```cmake
cmake .. -DCMAKE_PREFIX_PATH="C:/Program Files/FATEK/PLC_SDK/Binary"
```

Then in your `CMakeLists.txt`:

```cmake
find_package(MPlcSDK REQUIRED)
target_link_libraries(your_target MPlcSDK::Client MPlcSDK::Binary)
```

---

## 🛠️ SDK Components

### [`Installed Directory Structure`](./Communication_API/docs/source/installed_folder_structure.md)
(See `docs/source/installed_folder_structure.md` for complete layout)

```text
C:\Program Files\FATEK\PLC_SDK\Binary\
│
├── bin\                                        # Runtime Binaries (DLLs)
│   ├── client_lib.dll                          # Core C client library
│   └── packet_maker.dll                        # Binary protocol handling library
│
├── library\                                    # Static Libraries (.lib)
│   ├── client_lib.lib
│   ├── cpp_wrapper.lib                         # C++ wrapper (Static)
│   └── packet_maker.lib
│
├── include\                                    # Header Files (.h, .hpp)
│   ├── plc_client.h                            # Main C API
│   ├── fatek_protocol.h                        # Binary Protocol constants
│   ├── address_parser.h                        # Binary Address parser
│   └── MPlcClient.hpp                          # C++ wrapper
│
├── lib\cmake\MPlcSDK\                          # CMake find_package configs
│
├── MPLC_Debug_tools\                           # GUI Debug Tools & CLI
├── library_bindings\                           # Python & C# bindings
├── MPLC_examples\                              # Example Source Code (C, C++, Python, C#)
├── docs\                                       # Documentation (HTML)
└── Uninstall.exe                               # Uninstaller
```

The ASCII SDK (`PLC_SDK\ASCII`) has the same layout with `ascii_protocol.dll` / `ascii_protocol.lib`, `FBs_ASCII_Debug_tools\` and `FBs_ASCII_examples\`.

---

## 🖥️ Debug Tool

The Debug Tool is a complete Qt-based GUI application for testing all SDK functionality without writing code.

### Launching the Debug Tool

**Method 1:** Start Menu → Fatek SDK → Debug Tool

**Method 2:** Desktop shortcut "Fatek SDK Debug Tool"

**Method 3:** Command line: `C:\Program Files\FATEK\PLC_SDK\Binary\MPLC_Debug_tools\MPlcDebugTool.exe`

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
cd build-binary
ctest -C Release --output-on-failure
```

### Run Individual Tests (Developer)

```bash
cd build-binary/bin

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

### Full Coverage Test (Hardware Required)
```bash
cd Communication_API/tests_full_coverage/
mkdir build && cd build

# M-Series (binary)
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=BINARY
cmake --build . --config Release --target full_coverage_test

# FBs-Series (ASCII)
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=ASCII
cmake --build . --config Release --target ascii_full_coverage_test

# Run the test
cd bin/Release
.\full_coverage_test.exe
.\ascii_full_coverage_test.exe
```

### Test Results Output (M-Series, last run)
```text
================================================================================
FULL RANGE TEST SUMMARY REPORT
================================================================================
  Total Tests:     178067
  Passed:          167827
  Failed:          13
  Skipped:         10227
  Reserved:        0
  Pass Rate:       99.99%
  Actual Success:  94.25%
  Duration:        169m 52s
```

Skipped = addresses the PLC rejects (not allocated); Failed = write accepted but read back as 0. See `tests_full_coverage/TEST_DESCRIPTION.md` for the full analysis. The FBs-Series run (43,086 addresses) finished with 0 failed.

**Note:** Full test reports are now automatically saved to the `tests_full_coverage/reports/` folder.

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

# Build Binary Protocol
cmake -S . -B build-binary -DFATEK_PROTOCOL=BINARY
cmake --build build-binary --config Release

# Build ASCII Protocol
cmake -S . -B build-ascii -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii --config Release
```

### Run Tests (Optional)

```bash
ctest --test-dir build-binary -C Release
ctest --test-dir build-ascii -C Release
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
cd build-binary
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
| DLL not found | Restart PC (if you checked PATH during install) or copy `client_lib.dll` to the Debug Tool folder |
| Platform plugin error | Ensure `platforms\qwindows.dll` exists |

### Python Import Error

```bash
# Add python folder to PYTHONPATH
set PYTHONPATH=%PYTHONPATH%;C:\Program Files\FATEK\PLC_SDK\Binary\library_bindings\python

# Or copy .pyd to your project folder
copy "C:\Program Files\FATEK\PLC_SDK\Binary\library_bindings\python\mplc.pyd" .
```

### C# Build Error

```bash
# Copy DLLs to project folder
copy "C:\Program Files\FATEK\PLC_SDK\Binary\bin\*.dll" .
dotnet build
```

### Connection Failed

| Issue | Check |
|-------|-------|
| Wrong IP | Verify PLC IP in UperLogic/WinProladder |
| Wrong port | Port 501 (Fatek default) |
| Cable | Ethernet connection |
| Firewall | Allow port in Windows Firewall |

---

## 📞 Support

- Website: https://fatek.com
- Documentation: [`MPLC SDK`](../Communication_API/docs/source/mainpage.md)
- User Manual: [User Manual](../Communication_API/docs/source/user_manual/User_Manual.md)

---

**Version:** 1.2.0  
**Last Updated:** 2026-11-30
**Status:** Ready