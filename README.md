# M-PLC Communication SDK

[![Tests](https://img.shields.io/badge/tests-8%2F8-brightgreen)]()
[![Version](https://img.shields.io/badge/version-1.0.0-blue)]()
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)]()
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue)]()
[![Qt](https://img.shields.io/badge/Qt-6.8.3-brightgreen)]()

Professional communication SDK for Fatek M-Series PLCs with multi-language support.

> **⚠️ Note:** This project is actively developed and tested with actual M-PLC hardware.

## 📋 Table of Contents

- [Features](#features)
- [Quick Start](#quick-start)
- [Installation](#installation)
- [SDK Components](#sdk-components)
- [Debug Tool](#debug-tool)
- [Usage Examples](#usage-examples)
- [Testing](#testing)
- [Documentation](#documentation)
- [Troubleshooting](#troubleshooting)
- [Building from Source](#building-from-source)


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

uint16_t value;
plc_client_read_register(client, 100, &value);
printf("D100 = %d\n", value);

plc_client_destroy(client);
```
---
### C++ API
```cpp
#include "MPlcClient.hpp"

MPlc::Client client;
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
client.connect(params);

uint16_t value = client.readRegister(100);
std::cout << "D100 = " << value << std::endl;
```

### C# API
```csharp
using MPlc;

using var client = new PlcClient();
var params = new ConnectionParams { ipAddress = "192.168.2.4" };
client.Connect(params);
ushort value = client.ReadRegister(100);
Console.WriteLine($"D100 = {value}");
```
---
### Python API
```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
client.connect(params)
value = client.read_register(100)
print(f"D100 = {value}")
```
---

## 📦 Installation

### Option 1: Installer (Recommended)

1. Download `MPlcSDK_Setup.exe`
2. Run as Administrator
3. Follow installation wizard
4. SDK installs to `C:\Program Files\MPlcSDK`

**Installer includes:**
- Core SDK DLLs and headers
- C++ wrapper libraries
- Python bindings (`.pyd`)
- C# bindings (`.dll`)
- Debug Tool (Qt GUI)
- Complete examples
- Documentation

### Option 2: Manual Build

```bash
git clone <repository-url>
cd Communication_API
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Environment Setup

After installation, the installer automatically:
- Adds `C:\Program Files\MPlcSDK\bin` to system PATH
- Sets `MPLC_SDK_ROOT` and `MPLC_SDK_BIN` environment variables

**If Debug Tool doesn't open:**
1. Restart your computer (to refresh PATH)
2. Or manually add `C:\Program Files\MPlcSDK\bin` to PATH
3. Or copy `client_lib.dll` and `packet_maker.dll` to the debug tool folder

---

## 🛠️ SDK Components

### Installed Directory Structure

```
C:\Program Files\MPlcSDK\
├── bin\                          # DLLs and executables
│   ├── client_lib.dll
│   ├── packet_maker.dll
│   └── mplc_interactive_test.exe
├── lib\                          # Static libraries
│   ├── client_lib.lib
│   ├── packet_maker.lib
│   └── cpp_wrapper.lib
├── include\                      # Header files
│   ├── plc_client.h
│   ├── fatek_protocol.h
│   └── MPlcClient.hpp
├── python\                       # Python bindings
│   └── mplc.pyd
├── csharp\                       # C# bindings
│   └── MPlcSDK.dll
├── tools\debug_tool\             # Qt GUI Debug Tool
│   ├── MPlcDebugTool.exe
│   ├── Qt6Core.dll
│   ├── Qt6Widgets.dll
│   ├── platforms\qwindows.dll
│   └── run_debug_tool.bat
├── examples\                     # Example source code
│   ├── c\
│   ├── cpp\
│   ├── python\
│   └── csharp\
├── docs\                         # Documentation
│   └── index.html
└── Uninstall.exe
```

---

## 🖥️ Debug Tool

The Debug Tool is a complete Qt-based GUI application for testing all SDK functionality without writing code.

### Launching the Debug Tool

**Method 1:** Start Menu → M-PLC SDK → Debug Tool

**Method 2:** Desktop shortcut "M-PLC SDK Debug Tool"

**Method 3:** Command line:
```bash
cd "C:\Program Files\MPlcSDK\tools\debug_tool"
.\MPlcDebugTool.exe
```

### Debug Tool Tabs

| Tab | Features |
|-----|----------|
| **Connection** | Set IP, Port, Timeout, Connect/Disconnect |
| **Registers** | Read/Write single/batch registers |
| **Discrete** | Read/Write single/batch discrete points with LED indicators |
| **Random Access** | Mixed read/write with dynamic item management |
| **Control** | PLC RUN/STOP, System Status |
| **Diagnostics** | Loopback test, Enable status read |
| **Log** | Real-time logging with save to file |

### Random Access Tab Features

The Random Access tab supports reading/writing different data types in ONE request:

| Type | Code | Size | Description |
|------|------|------|-------------|
| D | 0x44 | 2 bytes | 16-bit Data Register |
| R | 0x52 | 2 bytes | 16-bit Register |
| DD | 0x4444 | 4 bytes | 32-bit Double Word |
| X | 0x58 | 1 byte | Input Bit |
| Y | 0x59 | 1 byte | Output Bit |
| M | 0x4D | 1 byte | Internal Relay Bit |

**Features:**
- Add/Remove items dynamically
- Predefined templates (Load Default Read/Write)
- Clear all items
- Results displayed in the same table

---

## 💻 Usage Examples

### C - Read Register
```c
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();
    
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    
    if (plc_client_connect(client, &params) == 0) {
        uint16_t value;
        plc_client_read_register(client, 100, &value);
        printf("D100 = %d\n", value);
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
    
    // Subscribe with callback
    auto handle = client.subscribeRegister(100, 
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
values = client.read_registers(100, 10)
for i, v in enumerate(values):
    print(f"D{100+i} = {v}")

client.disconnect()
```

### C# - Random Mixed Access
```csharp
using MPlc;

using var client = new PlcClient();
var params = new ConnectionParams { ipAddress = "192.168.2.4" };
client.Connect(params);

// Read different types in one request
ushort d100 = client.ReadRegister(100);
bool m50 = client.ReadDiscrete(DeviceType.M, 50);
ushort d200 = client.ReadRegister(200);
bool y10 = client.ReadDiscrete(DeviceType.Y, 10);

Console.WriteLine($"D100={d100}, M50={m50}, D200={d200}, Y10={y10}");
```
---

## 🧪 Testing

### Run All Tests [Locally In Project development]
```bash
cd build
ctest -C Release --output-on-failure
```

### Run Individual Tests [Locally In Project development]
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
```

### Test Results 
```
100% tests passed, 0 tests failed out of 8

Test #1: test_crc ..................... Passed
Test #2: test_protocol ................ Passed
Test #3: test_discrete ................ Passed
Test #4: test_random .................. Passed
Test #5: test_control ................. Passed
Test #6: test_enable_loopback ......... Passed
Test #7: test_address_parser .......... Passed
Test #8: test_data_types .............. Passed
```
 
### Run Examples  [Locally In Project development]
```bash
cd build/bin

# C Examples
.\basic_read.exe
.\basic_write.exe
.\batch_operations.exe
.\discrete_operations.exe
.\plc_control.exe
.\loopback_test.exe
.\mplc_interactive_test.exe

# C++ Example
.\cpp_example.exe

# === The commands for Testing Python === 
    @ref (#building-from-source)

    inside build folder run 
    - "cd bin"
    run:  python -c "import mplc; print('Python module loaded successfully')" 
    python python_example.py


# === The command for Testing Csharp and setup ====
    @ref (#building-from-source)

    cd ../..
    mkdir csharp_bindings\lib -Force
    copy build\bin\*.dll csharp_bindings\lib\

    cd csharp_bindings
    dotnet build -c Release
    dotnet run --no-build -c Release
```

# 📚 Documentation

### Generate Documentation
```bash
# Using Sphinx (for integrated documentation)
cd docs
sphinx-build -b html source build/html
start build/html/index.html
```

### Documentation Includes
- API Reference (C, C++, Python, C#)
- Architecture Overview
- Test Documentation
- Debug Tool Guide
- Multi-Language Examples

---

## 🔧 Building from Source
### Build Commands
```bash
# Clone repository
git clone <repository-url>
cd Communication_API

# Configure and build
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release

# Run tests
ctest -C Release

# Build Debug Tool (requires Qt)
cmake .. -DBUILD_DEBUG_TOOL=ON
cmake --build . --config Release
```

---

## 🐛 Troubleshooting

### Debug Tool Won't Open

| Issue | Solution |
|-------|----------|
| DLL not found | Restart PC or add `C:\Program Files\MPlcSDK\bin` to PATH |
| Platform plugin error | Ensure `platforms\qwindows.dll` exists |

### Python Import Error
```bash
# Add python folder to PYTHONPATH
set PYTHONPATH=%PYTHONPATH%;C:\Program Files\MPlcSDK\python

# Or copy .pyd to your project folder
copy "C:\Program Files\MPlcSDK\python\mplc.pyd" .
```

### C# Build Error
```bash
# Copy DLLs to project folder
copy "C:\Program Files\MPlcSDK\bin\*.dll" .
dotnet build
```

### Connection Failed
| Issue | Check |
|-------|-------|
| Wrong IP | Verify PLC IP in UperLogic |
| Wrong port | Port 500 (Fatek) or 502 (Modbus) |
| Cable | Ethernet connection |
| Firewall | Allow port in Windows Firewall |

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

## 📞 Support

- **Website:** https://fatek.com
- **Documentation:** `C:\Program Files\MPlcSDK\docs\index.html`

---

---

**Version:** 1.0.0  
**Last Updated:** 2026-05-11  
**Status:** Ready


