# Installed SDK Folder Structure

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()

## Overview
- After installing the M-PLC SDK using `MPlcSDK_Setup_V1.0.3.exe`, the SDK is installed to: 

```
C:\Program Files\MPlcSDK_V1.0.3\
```

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

**This document describes the complete folder structure and explains the purpose of each component.* 

## Folder Layout

```
C:\Program Files\MPlcSDK_V1.0.3
│
├── bin\                                 # Runtime binaries (DLLs and executables)
│ ├── client_lib.dll                     # Core C client library
│ ├── packet_maker.dll                   # Protocol handling library
│ └── mplc_interactive_test.exe          # Interactive test utility
│
├── lib\                                # Static libraries for linking
│ ├── client_lib.lib                    # C client library (dynamic import)
│ ├── client_lib_static.lib             # C client library (static linking)
│ ├── cpp_wrapper.lib                   # C++ wrapper library
│ ├── mplc.lib                          # Python binding stub library
│ ├── packet_maker.lib                  # Protocol library (dynamic import)
│ └── packet_maker_static.lib           # Protocol library (static linking)
│
├── include\                            # C/C++ Header files
│ ├── plc_client.h                      # Main C API for PLC communication
│ ├── fatek_protocol.h                  # Protocol frame builder/parser
│ ├── MPlcClient.hpp                    # Modern C++ wrapper
│ └── address_parser.h                  # Address string parser
│
├── python\                             # Python bindings
│ ├── client_lib.dll                    # C client library (Python uses this)
│ ├── packet_maker.dll                  # Protocol library (Python uses this)
│ └── mplc.pyd                          # Python module (import mplc)
│
├── csharp\                             # C# bindings
│ ├── MPlcSDK.dll                       # C# wrapper assembly
│ ├── MPlcClient.cs                     # C# source file
│ ├── MPlcSDK.proj                      # C# project file
│ ├── MPlcSDK.exe                       # C# example executable
│ ├── Program.cs                        # C# example source
│ ├── client_lib.dll                    # C client library (C# uses this)
│ └── packet_maker.dll                  # Protocol library (C# uses this)
│
├── tools\                              # Qt GUI Debug Tool
│ ├── MPlcDebugTool.exe                 # Main debug tool executable
│ ├── Qt6Core.dll                       # Qt Core runtime
│ ├── Qt6Gui.dll                        # Qt GUI runtime
│ ├── Qt6Network.dll                    # Qt Network runtime
│ ├── Qt6SerialPort.dll                 # Qt Serial Port runtime
│ ├── Qt6Widgets.dll                    # Qt Widgets runtime
│ └── platforms\                        # Qt platform plugin
│ └── qwindows.dll                      # Windows platform plugin
│
├── examples\                           # Example source code with CMakeLists.txt
│ ├── c\                                # C examples (each with CMakeLists.txt)
│ │ ├── basic_read
│ │ ├── basic_write
│ │ ├── batch_operations
│ │ ├── discrete_operations
│ │ ├── discrete_write_verify
│ │ ├── enable_disable_test
│ │ ├── enable_status
│ │ ├── full_test
│ │ ├── interactive_test
│ │ ├── loopback_test
│ │ ├── plc_control
│ │ ├── random_access
│ │ ├── register_write_verify
│ │ ├── test_real_plc
│ │ └── test_system_status
│ │
│ ├── cpp\                              # C++ examples (each with CMakeLists.txt)
│ │ ├── basic_example
| | |   |____CMakeLists.txt
| | |   |____cpp_example.cpp
│ │ └── subscription_example
| | |   |____CMakeLists.txt
| | |   |____cpp_callbacks_example.cpp
│ │
│ ├── python\                           # Python examples
│ │ └── python_example.py
│ | ├── CMakeLists.txt
│ │
│ └── csharp\                           # C# examples
│ ├── MPlcSDK.csproj
| |-- CMakeLists.txt
│ └── Program.cs
│
├── docs\                               # Documentation (HTML)
│ ├── index.html                        # Main documentation entry
│ ├── mainpage.html                     # SDK overview
│ ├── API_DESIGN.html                   # API design specification
│ ├── CLIENT_LIB_TEST.html              # Client library test documentation
│ ├── CPP_WRAPPER_TEST.html             # C++ wrapper test documentation
│ ├── DEBUG_TOOL.html                   # Debug tool documentation
│ ├── MULTI_LANGUAGE_TEST.html          # Multi-language bindings test
│ ├── SERIAL_COMMUNICATION.html         # Serial communication guide
│ ├── USB_COMMUNICATION.html            # USB communication guide
│ ├── TEST_DESCRIPTION.html             # Test description
│ ├── genindex.html                     # Generated index
│ ├── search.html                       # Search page
│ └── searchindex.js                    # Search index
│
└── Uninstall.exe                       # Uninstaller executable
```


## Detailed Descriptions

### `bin\` - Runtime Binaries

| File | Description | Documentation |
|------|-------------|---------------|
| `client_lib.dll` | Core C client library containing all PLC communication functions | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` | Protocol handling library for CRC, frame building, and parsing | [`packet_maker`](packet_maker/packet_maker.md) |
| `mplc_interactive_test.exe` | Interactive test utility for testing all SDK functionality | bin folder/Desktop|


**Usage:** Add this folder to your system `PATH` or copy DLLs to your executable directory.

---

### `lib\` - Static Libraries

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

### `python\` - Python Bindings

| File | Description | Documentation |
|------|-------------|---------------|
| `mplc.pyd` | Python module (import using `import mplc`) | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| `client_lib.dll` | Required DLL for Python bindings | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` | Required DLL for Python bindings | [`packet_maker`](packet_maker\packet_maker.md) |

**Usage:**
```python
import sys
sys.path.append(r"C:\Program Files\MPlcSDK_V1.0.3\python")
import mplc
```

---
### `csharp\` - C# Bindings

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

### tools\ - Qt GUI Debug Tool

| File/Category        | Description                                | Documentation     |
|----------------------|--------------------------------------------|-------------------|
| `MPlcDebugTool.exe`  | Main debug tool with 7 tabs for all SDK functionality | [`DEBUG_TOOL`](DEBUG_TOOL.md)   |
| `Qt6*.dll`           | Qt6 runtime libraries                      | -                 |
| `platforms\qwindows.dll` | Qt Windows platform plugin             | -                 |

**Usage**: Run `MPlcDebugTool.exe` directly from this folder.

---

### examples\ - Example Source Code

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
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
| `TEST_DESCRIPTION.html`     | Test description                     | [`TEST_DESCRIPTION`](TEST_DESCRIPTION.md)  |

**Usage**: Open `docs/index.html` in a web browser to view the full documentation.

---

## Environment Variables
- To use the SDK in your projects, add the following to your environment variables:

### Windows
```batch
# Add to PATH
set PATH=C:\Program Files\MPlcSDK_V1.0.4\bin;%PATH%

# For Python
set PYTHONPATH=C:\Program Files\MPlcSDK_V1.0.4\python;%PYTHONPATH%
```

### CMake Integration
```cmake
# In your CMakeLists.txt
set(MPLC_SDK_PATH "C:/Program Files/MPlcSDK_V1.0.4")

# Include directories
include_directories(${MPLC_SDK_PATH}/include)

# Link libraries
link_directories(${MPLC_SDK_PATH}/lib)
target_link_libraries(your_target client_lib packet_maker)
```

### Version History
| Version	| Date	| Changes| 
|-----------|-------|--------|
| 1.0.4	| 2026-06-18	| Complete folder structure documentation| 
| 1.0.0	| 2024-12-23	| Initial SDK release| 


**Version:** 1.0.4 | Last Updated: 2026-06-18