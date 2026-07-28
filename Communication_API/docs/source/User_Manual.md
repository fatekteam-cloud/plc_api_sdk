# **M-PLC SDK User Manual**

**Version:** 1.0.8  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-07-28

---

## Table of Contents

1. [Introduction](#introduction)
2. [System Requirements](#system-requirements)
3. [Installation](#installation)
4. [SDK Folder Structure](#sdk-folder-structure)
5. [Quick Start Guide](#quick-start-guide)
   - [C API](#quick-start-c-api)
   - [C++ API](#quick-start-cpp-api)
   - [Python API](#quick-start-python-api)
   - [C# API](#quick-start-csharp-api)
   - [Your First Program](#your-first-program)
6. [Understanding Device Types](#understanding-device-types)
7. [Connection Guide](#connection-guide)
   - [Ethernet Connection](#ethernet-connection)
   - [Serial Connection](#serial-connection)
   - [USB Connection](#usb-connection)
8. [API Reference](#api-reference)
   - [Register Operations](#register-operations)
   - [Discrete Operations](#discrete-operations)
   - [PLC Control](#plc-control)
   - [Random Access](#random-access)
9. [Tools & Utilities](#tools--utilities)
   - [Interactive Test Tool](#interactive-test-tool)
   - [Qt Debug Tool](#qt-debug-tool)
10. [Example Programs](#example-programs)
11. [Troubleshooting](#troubleshooting)
12. [FAQs](#faqs)
13. [Support & Resources](#support--resources)

---

## Introduction

Welcome to the **M-PLC Communication SDK**! This SDK provides a complete solution for communicating with Fatek M-Series PLCs.

### What is M-PLC SDK?

The M-PLC SDK is a professional-grade software development kit that allows you to:

- ✅ Read and write data from Fatek M-Series PLCs
- ✅ Control PLC execution (RUN/STOP)
- ✅ Monitor PLC status
- ✅ Support multiple programming languages (C, C++, Python, C#)
- ✅ Connect via Ethernet, Serial, or USB

### Key Features

| Feature | Description |
|---------|-------------|
| **11 Protocol Commands** | Full implementation of all Fatek binary protocol commands (40H-4EH) |
| **28 Device Types** | Support for all device types (X, Y, M, S, T, C, D, R, F, WX, WY, WM, WS, WT, WC, RT, RC, DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC) |
| **Multi-Language** | C, C++, Python, C# bindings |
| **Multiple Transports** | Ethernet (TCP/IP), Serial (RS-232/485), USB |
| **Thread-Safe** | Safe for multi-threaded SCADA/HMI applications |
| **Zero Dependencies** | No external libraries required |

---

## System Requirements

### Minimum Requirements

| Component | Requirement |
|-----------|------------|
| **Operating System** | Windows 10/11 (64-bit) or Linux (Ubuntu 20.04+) |
| **Processor** | x86_64 (64-bit) |
| **RAM** | 4 GB (minimum), 8 GB (recommended) |
| **Disk Space** | 500 MB |
| **Development Tools** | Visual Studio 2019/2022 or GCC 9+ |

### Optional Requirements

| Component | Requirement |
|-----------|------------|
| **Python** | Python 3.8+ (for Python bindings) |
| **.NET** | .NET 8.0+ (for C# bindings) |
| **Qt** | Qt 6.8.3+ (for Debug Tool) |

---

## Installation

### Installer Setup

#### Step 1: Run the Installer
Double-click `MPlcSDK_Setup_V1.0.8.exe` and click **Yes** if prompted by User Account Control.

**Tip:** Right-click and select "Run as Administrator" if you have permission issues.

#### Step 2: Accept the License Agreement
Read the license agreement and click **I Agree**.

#### Step 3: Select Components

```
☑ Core SDK (Required)        - DLLs, LIBs, Headers, Tools, Examples, Documentation
☑ Start Menu Shortcuts       - Start menu shortcuts
☑ Desktop Shortcuts          - Desktop shortcuts
```

#### Step 4: Choose Installation Directory
Default location: `C:\Program Files\MPlcSDK_V1.0.8`

**Tip:** You can change this if needed, but the default is recommended.
#### Step 5: Install
Click **Install** and wait for the installation to complete.

#### Step 6: Finish
Click **Finish** to close the installer.

### Manual Setup (Advanced Users)

If you prefer to install manually:

```bash
# Extract the SDK to your preferred location
# Example: C:\Program Files\MPlcSDK_V1.0.8

# Add bin folder to PATH
# Windows: Set Environment Variables
# Linux: export PATH=$PATH:/opt/mplc/bin
```

### Environment Variables

The installer automatically sets these environment variables:

| Variable | Value | Purpose |
|----------|-------|---------|
| **MPLC_SDK_ROOT** | `C:\Program Files\MPlcSDK_V1.0.8` | SDK root directory |
| **MPLC_SDK_BIN** | `C:\Program Files\MPlcSDK_V1.0.8\bin` | Runtime DLLs |
| **MPLC_SDK_LIB** | `C:\Program Files\MPlcSDK_V1.0.8\library` | Static libraries |
| **MPLC_SDK_INCLUDE** | `C:\Program Files\MPlcSDK_V1.0.8\include` | Header files |
| **MPLC_SDK_TOOLS** | `C:\Program Files\MPlcSDK_V1.0.8\M_PLC_Debug_tools` | Executable tools |
| **MPLC_SDK_BINDINGS** | `C:\Program Files\MPlcSDK_V1.0.8\library_bindings` | Language bindings |

**Manual Setup:**

```
Windows:
  System Properties → Advanced → Environment Variables → System Variables
  Add:
    MPLC_SDK_ROOT = C:\Program Files\MPlcSDK_V1.0.8

Linux:
  export MPLC_SDK_ROOT=/opt/mplc
  export PATH=$PATH:$MPLC_SDK_ROOT/bin
```

---

## SDK Folder Structure

After installation, you will see this folder structure:

```
C:\Program Files\MPlcSDK_V1.0.8\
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

## Quick Start Guide

### [`Quick Start C API`](client_lib/plc_client.md)

#### Step 1: Include the Header

```c
#include "plc_client.h"
```

#### Step 2: [`Create and Connect Client`](client_lib/plc_client.md#plc_client_create)

```c
PlcClient* client = plc_client_create();

ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

if (plc_client_connect(client, &params) == 0) {
    printf("Connected to PLC!\n");
}
```

#### Step 3: [`Read a Register (D100)`](client_lib/plc_client.md#plc_client_read_string)

```c
uint32_t value;
if (plc_client_read_string(client, "D100", &value) == 0) {
    printf("D100 = %u\n", value);
}
```

#### Step 4: [`Write a Register (D200)`](client_lib/plc_client.md#plc_client_write_string)

```c
if (plc_client_write_string(client, "D200", 12345) == 0) {
    printf("D200 = 12345 written\n");
}
```

#### Step 5: [`Disconnect and Cleanup`](client_lib/plc_client.md#plc_client_disconnect)

```c
plc_client_disconnect(client);
plc_client_destroy(client);
```

#### Complete C Example


```c
#include <stdio.h>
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

---

### [`Quick Start Cpp API`](cpp_wrapper/MPlcClient.md)

#### Step 1: Include the Header

```cpp
#include "MPlcClient.hpp"
```

#### Step 2: [`Create and Connect Client`](cpp_wrapper/MPlcClient.md#connect)

```cpp
MPlc::Client client;
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
client.connect(params);
```

#### Step 3: [`Read a Register`](cpp_wrapper/MPlcClient.md#readuint16)

```cpp
uint16_t value = client.readUInt16("D100");
std::cout << "D100 = " << value << std::endl;
```

#### Step 4: [`Write a Register`](cpp_wrapper/MPlcClient.md#writeuint16)

```cpp
client.writeUInt16("D200", 12345);
```

#### Step 5: [`Using Callbacks (Monitoring)`](cpp_wrapper/MPlcClient.md#subscriberegisterex)

```cpp
auto handle = client.subscribeRegisterEx(0x44, 100,
    [](const std::string& addr, uint32_t val) {
        std::cout << addr << " changed to: " << val << std::endl;
    }, 500);
```

#### Complete C++ Example

```cpp
#include <iostream>
#include "MPlcClient.hpp"

int main() {
    try {
        MPlc::Client client;
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.2.4";
        client.connect(params);
        
        uint16_t value = client.readUInt16("D100");
        std::cout << "D100 = " << value << std::endl;
        
        client.disconnect();
    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return 0;
}
```

---

### [`Quick Start Python API`](python_binding/mplc_bindings.md)

#### Step 1: Import the Module

```python
import mplc
```

#### Step 2: [`Create and Connect Client`](python_binding/mplc_bindings.md#connect)

```python
client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
client.connect(params)
```

#### Step 3: [`Read a Register`](python_binding/mplc_bindings.md#read-uint16-str)

```python
value = client.read_uint16_str("D100")
print(f"D100 = {value}")
```

#### Step 4: [`Write a Register`](python_binding/mplc_bindings.md#write-uint16-str)

```python
client.write_uint16_str("D200", 12345)
```

#### Complete Python Example

```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"

try:
    client.connect(params)
    value = client.read_uint16_str("D100")
    print(f"D100 = {value}")
    client.disconnect()
except mplc.PlcException as e:
    print(f"Error: {e}")
```

---

### [`Quick Start Csharp API`](csharp_binding/csharp_MPlcClient.md)

#### Step 1: Add Using Directive

```csharp
using MPlc;
```

#### Step 2: [`Create and Connect Client`](csharp_binding/csharp_MPlcClient.md#connect)

```csharp
var client = new PlcClient();
var params = new ConnectionParams();
params.ipAddress = "192.168.2.4";
params.port = 501;
client.Connect(params);
```

#### Step 3: [`Read a Register`](csharp_binding/csharp_MPlcClient.md#readuint16-str)

```csharp
ushort value = client.ReadUInt16("D100");
Console.WriteLine($"D100 = {value}");
```

#### Step 4: [`Write a Register`](csharp_binding/csharp_MPlcClient.md#writeuint16-str)

```csharp
client.WriteUInt16("D200", 12345);
```

#### Complete C# Example

```csharp
using MPlc;
using System;

class Program {
    static void Main() {
        using (var client = new PlcClient()) {
            var params = new ConnectionParams();
            params.ipAddress = "192.168.2.4";
            
            try {
                client.Connect(params);
                ushort value = client.ReadUInt16("D100");
                Console.WriteLine($"D100 = {value}");
                client.Disconnect();
            } catch (Exception ex) {
                Console.WriteLine($"Error: {ex.Message}");
            }
        }
    }
}
```

## Your First Program

### Scenario
You want to read the value of register **D100** from the PLC at IP **192.168.2.4** and print it.

### Step-by-Step

#### Step 1: Set Up Your Project

**Visual Studio (Windows):**
1. Create a new C++ Console Application
2. Project → Properties → C/C++ → General → Additional Include Directories
   - Add: `C:\Program Files\MPlcSDK_V1.0.8\include`
3. Project → Properties → Linker → General → Additional Library Directories
   - Add: `C:\Program Files\MPlcSDK_V1.0.8\library`
4. Project → Properties → Linker → Input → Additional Dependencies
   - Add: `client_lib.lib`

```c

#include <stdio.h>
#include "plc_client.h"

int main() {
    // Create client
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }

    // Configure connection
    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;

    // Connect to PLC
    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    printf("✅ Connected to PLC!\n");

    // Read D100
    uint32_t value;
    if (plc_client_read_string(client, "D100", &value) == 0) {
        printf("D100 = %u\n", value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(client));
    }

    // Cleanup
    plc_client_disconnect(client);
    plc_client_destroy(client);

    return 0;
}
```

#### Step 3: Build and Run
```
Build: Compile your program
Run: ./myapp
Output: D100 = 12345
```
---

## Understanding Device Types

### Device Type Reference Table

| Device | Type Code | Size | Description | Example |
|--------|-----------|------|-------------|---------|
| **X** | 0x58 | 1 bit | Input Bit | X0, X10, X255 |
| **Y** | 0x59 | 1 bit | Output Bit | Y0, Y20, Y377 |
| **M** | 0x4D | 1 bit | Internal Relay | M0, M100, M999 |
| **S** | 0x53 | 1 bit | Step Relay | S0, S10, S1023 |
| **T** | 0x54 | 1 bit | Timer Contact | T0, T255 |
| **C** | 0x43 | 1 bit | Counter Contact | C0, C255 |
| **D** | 0x44 | 16-bit | Data Register | D0, D100, D9999 |
| **R** | 0x52 | 16-bit | General Register | R0, R100, R4095 |
| **F** | 0x46 | 16-bit | File Register | F0, F100, F4095 |
| **WX** | 0x5758 | 16-bit | Word Input | WX0, WX100 |
| **WY** | 0x5759 | 16-bit | Word Output | WY0, WY100 |
| **WM** | 0x574D | 16-bit | Word Internal | WM0, WM100 |
| **WS** | 0x5753 | 16-bit | Word Step | WS0, WS100 |
| **WT** | 0x5754 | 16-bit | Word Timer | WT0, WT255 |
| **WC** | 0x5743 | 16-bit | Word Counter | WC0, WC255 |
| **RT** | 0x5254 | 16-bit | Retentive Timer | RT0, RT255 |
| **RC** | 0x5243 | 16-bit | Retentive Counter | RC0, RC255 |
| **DD** | 0x4444 | 32-bit | Double Data | DD0, DD100 |
| **DR** | 0x4452 | 32-bit | Double Register | DR0, DR100 |
| **DF** | 0x4446 | 32-bit | Double File | DF0, DF100 |
| **DWX** | 0x445758 | 32-bit | Double Word Input | DWX0, DWX100 |
| **DWY** | 0x445759 | 32-bit | Double Word Output | DWY0, DWY100 |
| **DWM** | 0x44574D | 32-bit | Double Word Internal | DWM0, DWM100 |
| **DWS** | 0x445753 | 32-bit | Double Word Step | DWS0, DWS100 |
| **DWT** | 0x445754 | 32-bit | Double Word Timer | DWT0, DWT255 |
| **DWC** | 0x445743 | 32-bit | Double Word Counter | DWC0, DWC255 |
| **DRT** | 0x445254 | 32-bit | Double Retentive Timer | DRT0, DRT255 |
| **DRC** | 0x445243 | 32-bit | Double Retentive Counter | DRC0, DRC255 |

### Using Device Types in Code

#### [`C API (String Address)`](client_lib/plc_client.md)

```c
plc_client_read_string(client, "D100", &value);   // Read D100
plc_client_read_string(client, "WS100", &value);  // Read WS100
plc_client_read_string(client, "DD200", &value);  // Read DD200
```

#### [`C++ API (String Address)`](cpp_wrapper/MPlcClient.md#convenience-string-methods)

```cpp
uint16_t d100 = client.readUInt16("D100");
uint16_t ws100 = client.readUInt16("WS100");
uint32_t dd100 = client.readUInt32("DD100");
```

#### C++ API (Explicit Type)

```cpp
uint16_t d100 = client.readUInt16(MPlc::ExtendedDeviceType::D, 100);
uint16_t ws100 = client.readUInt16(MPlc::ExtendedDeviceType::WS, 100);
uint32_t dd100 = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
```

---

## Connection Guide

### Ethernet Connection

#### Default Settings

- **IP Address:** 192.168.2.4 (set in PLC)
- **Port:** 501 (default Fatek port)
- **Timeout:** 3000ms

#### C API

```c
ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

plc_client_connect(client, &params);
```

#### C++ API

```cpp
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
client.connect(params);
```

#### Python API

```python
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
client.connect(params)
```

#### C# API

```csharp
var params = new ConnectionParams();
params.ipAddress = "192.168.2.4";
params.port = 501;
client.Connect(params);
```

---

### Serial Connection
- **When to use**: You have a serial (RS-232/485) connection to the PLC.
> ⚠️ IMPORTANT: Serial requires a USB-to-Serial adapter

#### Default Settings

- **Port:** COM3 (change to your COM port)
- **Baud Rate:** 9600
- **Data Bits:** 8
- **Stop Bits:** 1
- **Parity:** None

#### C API

```c
ExtendedConnectionParams params;
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM3");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';

plc_client_connect_ex(client, &params);
```

#### C++ API

```cpp
MPlc::ExtendedConnectionParams params;
params.type = MPlc::ConnectionType::SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM3";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';

client.connectEx(params);
```

#### Python API

```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.SERIAL
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'
client.connect_ex(params)
```

---

### USB Connection

USB uses the same connection as Serial but with `CONNECTION_USB` type and automatic device enumeration.

#### C API

```c
ExtendedConnectionParams params;
params.type = CONNECTION_USB;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM5");  // USB COM port
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';

plc_client_connect_ex(client, &params);
```

---

## API Reference

### Register Operations

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Read 16-bit** | `plc_client_read_string("D100", &value)` | `readUInt16("D100")` | `read_uint16_str("D100")` | `ReadUInt16("D100")` |
| **Write 16-bit** | `plc_client_write_string("D200", 12345)` | `writeUInt16("D200", 12345)` | `write_uint16_str("D200", 12345)` | `WriteUInt16("D200", 12345)` |
| **Read 32-bit** | `plc_client_read_string("DD100", &value)` | `readUInt32("DD100")` | `read_uint32_str("DD100")` | `ReadUInt32("DD100")` |
| **Write 32-bit** | `plc_client_write_string("DD200", 0x12345678)` | `writeUInt32("DD200", 0x12345678)` | `write_uint32_str("DD200", 0x12345678)` | `WriteUInt32("DD200", 0x12345678)` |
| **Read Float** | `plc_client_read_typed("DR100", DATA_TYPE_FLOAT, &value)` | `readFloat("DR100")` | `read_float_str("DR100")` | `ReadFloat("DR100")` |
| **Write Float** | `plc_client_write_typed("DR200", DATA_TYPE_FLOAT, &value)` | `writeFloat("DR200", 123.456)` | `write_float_str("DR200", 123.456)` | `WriteFloat("DR200", 123.456)` |

---

### Discrete Operations

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Read Bit** | `plc_client_read_discrete_single(0x58, 0, &value)` | `readBit("X0")` | `read_bit_str("X0")` | `ReadBit("X0")` |
| **Write Bit** | `plc_client_write_discrete_single(0x59, 10, 1)` | `writeBit("Y10", true)` | `write_bit_str("Y10", True)` | `WriteBit("Y10", true)` |

---

### PLC Control

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Get Status** | `plc_client_get_system_status(client, &status)` | `getSystemStatus()` | `get_system_status()` | `GetSystemStatus()` |
| **RUN PLC** | `plc_client_set_run_stop(client, 1)` | `setRunStop(true)` | `set_run_stop(True)` | `SetRunStop(true)` |
| **STOP PLC** | `plc_client_set_run_stop(client, 0)` | `setRunStop(false)` | `set_run_stop(False)` | `SetRunStop(false)` |

---

### Random Access

Read multiple types in one request.

#### C API

```c
RandomReadItem items[3];
items[0] = (RandomReadItem){0x44, 100, 0};    // D100
items[1] = (RandomReadItem){0x4D, 50, 1};     // M50
items[2] = (RandomReadItem){0x4444, 200, 0};  // DD200

RandomReadResult results[3];
plc_client_random_read(client, items, 3, results);
```

---

## Tools & Utilities

### Interactive Test Tool

The Interactive Test Tool (`mplc_interactive_test_CLI.exe`) is a command-line utility that lets you test all SDK functionality interactively.

**Location:** `C:\Program Files\MPlcSDK_V1.0.8\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe`

#### How to Use

1. Open Command Prompt
2. Navigate to the tools folder or run from Start Menu
3. Follow the on-screen menu

#### Features

- Connect via Ethernet, Serial, or USB
- Read/Write 16-bit and 32-bit registers
- Read/Write Float values (IEEE 754)
- Batch operations
- Discrete I/O operations
- PLC RUN/STOP control
- Random mixed access
- Loopback test
- Comprehensive test suite

#### Menu Overview

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    M-PLC SDK - COMPLETE INTERACTIVE TEST                    │
├─────────────────────────────────────────────────────────────────────────────┤
│  1. Connect to PLC               │  7. Read 32-bit Register                 │
│  2. Disconnect from PLC          │  8. Write 32-bit Register                │
│  3. Read 16-bit Register         │  9. Batch Read 32-bit                    │
│  4. Write 16-bit Register        │ 10. Batch Write 32-bit                   │
│  5. Batch Read 16-bit            │ 11. Read Float                           │
│  6. Batch Write 16-bit           │ 12. Write Float                          │
└─────────────────────────────────────────────────────────────────────────────┘
.... and more
```

---

### Qt Debug Tool

The Qt Debug Tool `(`MPlcDebugTool.exe`)` is a graphical utility with 7 tabs for testing all SDK functionality.

**Location:** `C:\Program Files\MPlcSDK_V1.0.8\M_PLC_Debug_tools\MPlcDebugTool.exe`

**Launch via:** Start Menu → M-PLC SDK → Debug Tool

#### Tabs Overview

| Tab | Features |
|-----|----------|
| **Connection** | Ethernet/Serial/USB connection configuration |
| **Registers** | Read/Write single/batch registers (16-bit, 32-bit, Float) |
| **Discrete** | Read/Write discrete I/O with LED indicators |
| **Control** | PLC RUN/STOP, System Status, Single Discrete Control |
| **Random** | Random mixed read/write with dynamic items |
| **Diagnostics** | Loopback test, Enable status read |
| **Log** | Real-time logging with save to file |

**Status Bar Feedback*:

-   ✅ Green: Operation successful
-   ❌ Red: Operation failed
-   ℹ️ Blue: Information message
-   Messages auto-clear after 1.5 seconds

#### Quick Test Guide

1. Launch `MPlcDebugTool.exe`
2. Go to **Connection** tab
3. Select connection type (Ethernet/Serial/USB)
4. Enter PLC IP (e.g., `192.168.2.4`) or COM port
5. Click **Connect**
6. Go to **Registers** tab
7. Enter address `100` and click **Read**
8. You should see the value!

---

## Example Programs

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.8/MPLC_examples/)
```

### C Examples

| Example | Description | Location |
|---------|-------------|----------|
| **basic_read.c** | Read registers from PLC | `MPLC_examples/c/` |
| **basic_write.c** | Write registers to PLC | `MPLC_examples/c/` |
| **batch_operations.c** | Batch operations | `MPLC_examples/c/` |
| **discrete_operations.c** | Discrete I/O operations | `MPLC_examples/c/` |
| **random_access.c** | Random mixed access | `MPLC_examples/c/` |
| **plc_control.c** | PLC control commands | `MPLC_examples/c/` |
| **loopback_test.c** | Communication test | `MPLC_examples/c/` |
| **mplc_interactive_test_CLI.c** | Interactive test program | `MPLC_examples/c/` |

### C++ Examples

| Example | Description | Location |
|---------|-------------|----------|
| **cpp_example.cpp** | Modern C++ with RAII | `MPLC_examples/cpp/` |
| **cpp_callbacks_example.cpp** | Lambda callbacks and subscriptions | `MPLC_examples/cpp/` |

### Python Examples

| Example | Description | Location |
|---------|-------------|----------|
| **python_example.py** | Python bindings example | `MPLC_examples/python/` |

### C# Examples

| Example | Description | Location |
|---------|-------------|----------|
| **Program.cs** | C# .NET example | `MPLC_examples/csharp/` |

---

## Troubleshooting

### Connection Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Connection timeout | Wrong IP address | Verify PLC IP in UperLogic |
| Connection timeout | Wrong port | Check PLC communication port (default 501) |
| Connection timeout | Cable disconnected | Check Ethernet connection |
| Connection timeout | Firewall blocking | Allow port in Windows Firewall |
| COM port not found | Wrong COM port | Check Device Manager |
| USB device not found | Driver issues | Install USB-to-Serial drivers |

### Read/Write Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Illegal address error | Address out of range | Check device type address range |
| Illegal value error | Value out of range | Check value range for device |
| No response | PLC in STOP mode | Set PLC to RUN |
| No response | Connection lost | Reconnect and retry |

### Common Error Codes

| Error Code | Description | Solution |
|------------|-------------|----------|
| **0x00** | No error | Success |
| **0x02** | Illegal value | Check value range |
| **0x04** | Illegal format | Check command format |
| **0x05** | Checksum error | Check CRC calculation |
| **0x06** | ID mismatch | Check PLC ID |
| **0x07** | Syntax error | Check PLC program |
| **0x09** | Function not supported | Check command support |
| **0x0A** | Illegal address | Check address range |


### Common Error Scenarios

#### Scenario 1: DD500 shows 0x1234AABB
```
Cause: You wrote DD500, DD501, DD502 individually (they overlap)
Solution: Use batch write: plc_client_write_registers_32(..., 500, 3, values)
```

#### Scenario 2: Serial shows "Connected" but no response

```
Cause: Your adapter is USB-to-Ethernet, not USB-to-Serial
Solution: Use Ethernet connection or get a USB-to-Serial adapter
```

#### Scenario 3: Y10 turns ON but immediately turns OFF

```
Cause: PLC ladder program is writing to Y10
Solution: Use M (internal) bit for testing, or STOP the PLC first
```
---

## FAQs

### Q1: What PLC models are supported?

**A:** The SDK supports all Fatek M-Series PLCs including:

- M Series
- FB's Series

---

### Q2: Do I need to install any additional software?

**A:** No. The SDK has **zero external dependencies**. Everything is included in the installer.

---

### Q3: Can I use this SDK in commercial applications?

**A:** Yes. The SDK is licensed for commercial use. See the license agreement for details.

---

### Q4: How do I find my PLC's IP address?

**A:** Use UperLogic software to check the PLC's communication settings. The default IP is `192.168.2.4` with port `501`.

---

### Q5: What is the default station ID?

**A:** The default station ID is `1`.

---

### Q6: How do I read a Float value?

**A:** Use the typed read functions:

```c
float value;
plc_client_read_typed(client, "DR100", DATA_TYPE_FLOAT, &value);
```

Or in C++:

```cpp
float value = client.readFloat("DR100");
```

---

### Q7: How do I convert a Float value to a DWord?

**A:** Float values are stored as IEEE 754 32-bit floats. You can read the raw value:

```cpp
uint32_t raw = client.readUInt32("DR100");  // Raw hex value
float value = client.readFloat("DR100");    // Interpreted as float
```

---

### Q8: Is the SDK thread-safe?

**A:** Yes. All API functions are **thread-safe** with internal mutex protection.

---

### Q9: Can I connect to multiple PLCs simultaneously?

**A:** Yes. Create a separate client instance for each PLC connection.

---

### Q10: Where can I find more examples?

**A:** All examples are installed to:

```
C:\Program Files\MPlcSDK_V1.0.8\MPLC_examples\
```

---

## Support & Resources

### Documentation

Full documentation is available at:
```
- `C:\Program Files\MPlcSDK_V1.0.8\docs\index.html`
- Start Menu → M-PLC SDK → Documentation
```

### Technical Support

- **Email:** support@fatek.com
- **Website:** https://fatek.com
- **Documentation:** [`Full Documentation`](https://www.fatek.com/en/download.php)

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| **1.0.8** | 2026-07-28 |Full range device testing for all 28 device types, Boundary/error condition tests, Error code verification, DLL exports documentation, Comprehensive test coverage expanded to 162 test cases|
| **1.0.7** | 2026-07-14 |Multi-thread test suite added, Auto-spaced 32-bit batch operations, USB COM port enumeration, Test reports folder, Documentation updates|
| **1.0.6** | 2026-07-09 | pattern limit, Enhanced error handling, Cleaner folder structure, Updated documentation |
| **1.0.5** | 2026-06-26 | Complete API cleanup, removed ambiguous APIs, updated examples, added version info to all binaries |
| **1.0.3** | 2026-06-15 | Added USB communication, extended 32-bit devices (RT/RC), complete documentation |
| **1.0.2** | 2026-05-20 | Added serial communication support |
| **1.0.1** | 2026-05-10 | Initial release |
---

## Copyright & License

**M-PLC Communication SDK - Version 1.0.8**

**Last Updated:** 2026-07-28 

Copyright © 2026 Fatek Automation Corporation. All rights reserved.
