# **Installed SDK Folder Structure**

[![Version](https://img.shields.io/badge/version-1.0.6-blue)]()

SDK User Manual:[` User_Manual`](User_Manual.md)

## Overview
- After installing the M-PLC SDK using `MPlcSDK_Setup_V1.0.6.exe`, the SDK is installed to: 

```
C:\Program Files\MPlcSDK_V1.0.6\
```

> **💡 Note:** All example source files are installed with the SDK.
```
(C:\Program Files\MPlcSDK_V1.0.6\MPLC_examples\)
```

**This document describes the complete folder structure and explains the purpose of each component.* 

## Folder Layout

```
C:\Program Files\MPlcSDK_V1.0.6\
│\
├── bin\                                        # Runtime Binaries (DLLs)\
│ ├── client_lib.dll                            # Core C client library\
│ ├── packet_maker.dll                          # Protocol handling library\
│ ├── Qt6Core.dll                               # Qt runtime dependencies\
│ ├── Qt6Widgets.dll\
│ ├── Qt6Gui.dll\
│ ├── Qt6Network.dll\
│ ├── Qt6SerialPort.dll\
│ └── platforms\                                # Qt platform plugin\
│ └── qwindows.dll\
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
│ ├── mplc_interactive_test.exe                 # Interactive test utility\
│ ├── MPlcDebugTool.exe                         # Qt GUI Debug Tool\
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
│ │ ├── mplc_interactive_test.c\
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


## Detailed Descriptions

### `bin\` - Runtime Binaries
Purpose: All runtime DLLs required for the SDK and Debug Tool.

| File | Description | Documentation |
|------|-------------|---------------|
| `client_lib.dll` | Core C client library containing all PLC communication functions | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` | Protocol handling library for CRC, frame building, and parsing | [`packet_maker`](packet_maker/packet_maker.md) |


**Usage:** Add this folder to your system `PATH` or copy DLLs to your executable directory.

---

### `library\` - Static Libraries
Purpose: Static libraries for linking with your application.

| File | Description | Documentation |
|------|-------------|---------------|
| `client_lib.lib` | Import library for `client_lib.dll` (dynamic linking) | [`plc_client`](client_lib/plc_client.md) |
| `client_lib_static.lib` | Static library for C client (no DLL required) | [`plc_client`](client_lib/plc_client.md) |
| `cpp_wrapper.lib` | Modern C++ wrapper library | [`MPlcClient`](cpp_wrapper/MPlcClient.md) |
| `mplc.lib` | Python binding stub library for pybind11 | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| `packet_maker.lib` | Import library for `packet_maker.dll` | [`packet_maker`](packet_maker/packet_maker.md) |
| `packet_maker_static.lib` | Static library for protocol handling | [`packet_maker`](packet_maker/packet_maker.md) |

**Usage:** Add this folder to your linker path in Visual Studio or CMake.

---

### `include\` - Header Files

| File | Description | Documentation |
|------|-------------|---------------|
| `plc_client.h` | Main C API for all PLC operations | [`plc_client`](client_lib/plc_client.md) |
| `fatek_protocol.h` | Protocol constants, command codes, frame builder/parser | [`fatek_protocol`](packet_maker/fatek_protocol.md) |
| `address_parser.h` | Address string parser for 28 device types | [`address_parser`](packet_maker/address_parser.md) |
| `MPlcClient.hpp` | Modern C++ wrapper with RAII, exceptions, callbacks | [`MPlcClient`](cpp_wrapper/MPlcClient.md) |

**Usage:** Add this folder to your compiler's include path.

---
### `library_bindings\` - Language Bindings
Purpose: Language bindings for Python and C#.

#### `python\` - Python Bindings

| File | Description | Documentation |
|------|-------------|---------------|
| `mplc.pyd` | Python module (import using `import mplc`) | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| `client_lib.dll` | Required DLL for Python bindings | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` | Required DLL for Python bindings | [`packet_maker`](packet_maker\packet_maker.md) |

**Usage:**
```python
import sys
sys.path.append(r"C:\Program Files\MPlcSDK_V1.0.6\python")
import mplc
```

---
#### `csharp\` - C# Bindings

| File              | Description                        | Documentation            |
|-------------------|------------------------------------|--------------------------|
| `MPlcSDK.dll`     | C# wrapper assembly                | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md)   |
| `MPlcSDK.exe`     | C# example executable              | [`examples`](examples)            |
| `MPlcClient.cs`   | C# source file for the wrapper     | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md) |
| `MPlcSDK.proj`    | C# project file                    | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md) |
| `Program.cs`      | C# example source                  | `examples`      |
| `client_lib.dll`  | Required DLL for C# bindings       | [`plc_client`]( client_lib/plc_client.md)      |
| `packet_maker.dll`| Required DLL for C# bindings       | [`packet_maker`](packet_maker/packet_maker.md)     |


**Usage:**
```csharp
// Add reference to MPlcSDK.dll
using MPlc;

```

---

### `M_PLC_Debug_tools\` - Executable Tools
Purpose: End-user tools for testing and debugging.

| File/Category        | Description                                | Documentation     |
|----------------------|--------------------------------------------|-------------------|
| `MPlcDebugTool.exe`  | Main debug tool with 7 tabs for all SDK functionality | [`DEBUG_TOOL`](DEBUG_TOOL.md)   |
| `mplc_interactive_test.exe` | Command-line interactive test utility | [`CLIENT_LIB_TEST`](CLIENT_LIB_TEST.md) |

**Usage**: Run `MPlcDebugTool.exe` directly from this folder.

---

### `MPLC_examples\` - Example Source Code

Purpose: Example code for all supported languages.

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.6/MPLC_examples/)
```

| Category   | Description                          |
|------------|--------------------------------------|
| `c\`       | C examples with CMake (15 examples)  |
| `cpp\`     | C++ examples with CMake (2 examples) |
| `python\`  | Python example (1 example)           |
| `csharp\`  | C# example (1 example)               | 

**Usage:** Build examples using CMake or use as reference for your own projects.

---

### docs\ - Documentation

| File                        | Description                          | Documentation          |
|-----------------------------|--------------------------------------|------------------------|
| `index.html`                | Main documentation entry point       | -                      |
| `mainpage.html`             | SDK overview                         | [`mainpage`](mainpage.md)          |
| `API_DESIGN.html`           | API design specification             | [`API_DESIGN`](API_DESIGN.md)        |
| `CLIENT_LIB_TEST.html`      | Client library test documentation    | [`CLIENT_LIB_TEST`](CLIENT_LIB_TEST.md)   |
| `CPP_WRAPPER_TEST.html`     | C++ wrapper test documentation       | [`CPP_WRAPPER_TEST`](CPP_WRAPPER_TEST.md)  |
| `DEBUG_TOOL.html`           | Debug tool documentation             | [`DEBUG_TOOL`](DEBUG_TOOL.md)        |
| `MULTI_LANGUAGE_TEST.html`  | Multi-language bindings test         | [`MULTI_LANGUAGE_TEST`](MULTI_LANGUAGE_TEST.md) |
| `SERIAL_COMMUNICATION.html` | Serial communication guide           | [`SERIAL_COMMUNICATION`](SERIAL_COMMUNICATION.md) |
| `USB_COMMUNICATION.html`    | USB communication guide              | [`USB_COMMUNICATION`](USB_COMMUNICATION.md) |


**Usage**: Open `docs/index.html` in a web browser to view the full documentation.

---

## Environment Variables
- To use the SDK in your projects, add the following to your environment variables:

### Windows
```batch
# Add to PATH
set PATH=C:\Program Files\MPlcSDK_V1.0.6\bin;%PATH%

# For Python
set PYTHONPATH=C:\Program Files\MPlcSDK_V1.0.6\python;%PYTHONPATH%
```

### CMake Integration
```cmake
# In your CMakeLists.txt
set(MPLC_SDK_PATH "C:/Program Files/MPlcSDK_V1.0.6")

# Include directories
include_directories(${MPLC_SDK_PATH}/include)

# Link libraries
link_directories(${MPLC_SDK_PATH}/lib)
target_link_libraries(your_target client_lib packet_maker)
```

**Version:** 1.0.6 | Last Updated: 2026-07-09