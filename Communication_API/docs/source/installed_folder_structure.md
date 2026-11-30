# **Installed SDK Folder Structure**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()

SDK User Manual: [`User_Manual`](user_manual/User_Manual.md)

## Overview
- After installing the Fatek Communication SDK, the SDK is installed to:

```
C:\Program Files\FATEK\PLC_SDK\
```

Depending on which protocol you installed, you will see a `Binary\` or `ASCII\` subdirectory.

> **💡 Note:** All example source files are installed with the SDK in their respective subdirectories.
```text
Binary:   C:\Program Files\FATEK\PLC_SDK\Binary\MPLC_examples
ASCII:    C:\Program Files\FATEK\PLC_SDK\ASCII\FBs_ASCII_examples
```

**This document describes the complete folder structure and explains the purpose of each component.**

## Folder Layout

### Binary Protocol (M-Series) Layout

```text
C:\Program Files\FATEK\PLC_SDK\Binary\
│
├── bin\                                        # Runtime Binaries (DLLs)
│   ├── client_lib.dll                          # Core C client library
│   └── packet_maker.dll                        # Binary protocol handling library
│
├── library\                                    # Static Libraries (.lib)
│   ├── client_lib.lib                          # C client (dynamic import)
│   ├── client_lib_static.lib                   # C client (static linking)
│   ├── cpp_wrapper.lib                         # C++ wrapper library
│   ├── packet_maker.lib                        # Binary protocol (dynamic import)
│   ├── packet_maker_static.lib                 # Binary protocol (static linking)
│   └── mplc.lib                                # Combined library
│
├── include\                                    # Header Files (.h, .hpp)
│   ├── plc_client.h                            # Main C API
│   ├── fatek_protocol.h                        # Binary protocol constants
│   ├── address_parser.h                        # Binary address parser
│   └── MPlcClient.hpp                          # C++ wrapper
│
├── lib\cmake\MPlcSDK\                          # CMake find_package configuration
│
├── MPLC_Debug_tools\                           # Executable Tools
│   ├── mplc_interactive_test_CLI.exe           # Interactive test utility
│   ├── MPlcDebugTool.exe                       # Qt GUI Debug Tool
│   ├── Qt6Core.dll                             # Qt runtime dependencies
│   ├── Qt6Widgets.dll
│   ├── Qt6Gui.dll
│   ├── Qt6Network.dll
│   ├── Qt6SerialPort.dll
│   └── platforms\                              # Qt platform plugin
│       └── qwindows.dll
│
├── library_bindings\                           # Language Bindings
│   ├── python\                                 # Python bindings
│   │   └── mplc.pyd                            # Python module
│   └── csharp\                                 # C# bindings
│       ├── MPlcSDK.dll                         # C# assembly
│       ├── MPlcClient.cs                       # Source code
│       └── MPlcSDK.csproj                      # Project file
│
├── MPLC_examples\                              # Example Source Code
│   ├── c\                                      # C examples
│   │   ├── basic_read.c
│   │   ├── basic_write.c
│   │   ├── batch_operations.c
│   │   ├── discrete_operations.c
│   │   ├── discrete_write_verify.c
│   │   ├── enable_disable_test.c
│   │   ├── enable_status.c
│   │   ├── full_test.c
│   │   ├── loopback_test.c
│   │   ├── mplc_interactive_test_CLI.c
│   │   ├── plc_control.c
│   │   ├── random_access.c
│   │   ├── register_write_verify.c
│   │   ├── test_real_plc.c
│   │   ├── test_system_status.c
│   │   └── CMakeLists.txt
│   ├── cpp\                                    # C++ examples
│   │   ├── cpp_example.cpp
│   │   ├── cpp_callbacks_example.cpp
│   │   └── CMakeLists.txt
│   ├── python\                                 # Python examples
│   │   ├── python_example.py
│   │   └── CMakeLists.txt
│   └── csharp\                                 # C# examples
│       ├── Program.cs
│       └── MPlcSDK.csproj
│
├── docs\                                       # Documentation (HTML)
│   ├── client_lib/                             # Code detailed documentation
│   ├── cpp_wrapper/
│   ├── csharp_bindings/
│   ├── python_binding/
│   ├── packet_maker/
│   ├── index.html                              # Main documentation entry
│   ├── mainpage.html                           # SDK overview
│   ├── API_DESIGN.html                         # API design specification
│   ├── CLIENT_LIB_TEST.html                    # Client library test doc
│   ├── CPP_WRAPPER_TEST.html                   # C++ wrapper test doc
│   ├── DEBUG_TOOL.html                         # Debug tool doc
│   ├── MULTI_LANGUAGE_TEST.html                # Multi-language bindings test
│   ├── SERIAL_COMMUNICATION.html               # Serial communication guide
│   ├── USB_COMMUNICATION.html                  # USB communication guide
│   ├── genindex.html                           # Generated index
│   ├── search.html                             # Search page
│   └── searchindex.js                          # Search index
│
└── Uninstall.exe                               # Uninstaller
```

### ASCII Protocol (FBs-Series) Layout

```text
C:\Program Files\FATEK\PLC_SDK\ASCII\
│
├── bin\                                        # Runtime Binaries (DLLs)
│   ├── client_lib.dll                          # Core C client library
│   └── ascii_protocol.dll                      # ASCII protocol handling library
│
├── library\                                    # Static Libraries (.lib)
│   ├── client_lib.lib
│   ├── cpp_wrapper.lib
│   └── ascii_protocol.lib
│
├── include\                                    # Header Files (.h, .hpp)
│   ├── plc_client.h                            # Main C API
│   ├── fatek_ascii_protocol.h                  # ASCII protocol constants
│   ├── fatek_lrc.h                             # LRC checksum
│   ├── fatek_ascii_address_parser.h            # ASCII address parser
│   └── MPlcClient.hpp                          # C++ wrapper
│
├── lib\cmake\MPlcSDK\                          # CMake find_package configuration
│
├── FBs_ASCII_Debug_tools\                      # Executable Tools
│   ├── mplc_interactive_test_CLI.exe           # Interactive test utility
│   ├── MPlcDebugTool.exe                       # Qt GUI Debug Tool
│   └── ... (Qt runtime DLLs)
│
├── library_bindings\                           # Language Bindings (python\, csharp\)
│
├── FBs_ASCII_examples\                         # ASCII-specific examples
│   ├── c\                                      # C examples
│   │   ├── ascii_basic_read.c
│   │   ├── ascii_basic_write.c
│   │   ├── ascii_discrete.c
│   │   ├── ascii_loopback.c
│   │   ├── mplc_interactive_test_CLI.c
│   │   └── CMakeLists.txt
│   ├── cpp\                                    # C++ examples (ascii_cpp_example.cpp)
│   ├── python\                                 # Python examples
│   └── csharp\                                 # C# examples
│
├── docs\                                       # Documentation (HTML, includes ascii_protocol/)
│
└── Uninstall.exe                               # Uninstaller
```

## Detailed Descriptions

### `bin\` - Runtime Binaries
Purpose: All runtime DLLs required for the SDK and Debug Tool.

| File | Description | Documentation |
|------|-------------|---------------|
| `client_lib.dll` | Core C client library containing all PLC communication functions (Shared) | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` | Protocol handling library for CRC, frame building, and parsing (Binary only) | [`packet_maker`](packet_maker/packet_maker.md) |
| `ascii_protocol.dll` | Protocol handling library for LRC, frame building, and parsing (ASCII only) | [`ascii_protocol`](ascii_protocol/ascii_protocol.md) |

**Usage:** Add this folder to your system `PATH` or copy DLLs to your executable directory.

---

### `library\` - Static Libraries
Purpose: Libraries for linking with your application.

| File | Description | Documentation |
|------|-------------|---------------|
| `client_lib.lib` | Import library for `client_lib.dll` (dynamic linking) | [`plc_client`](client_lib/plc_client.md) |
| `client_lib_static.lib` | Static library for C client (no DLL required) (Binary) | [`plc_client`](client_lib/plc_client.md) |
| `cpp_wrapper.lib` | Modern C++ wrapper library | [`MPlcClient`](cpp_wrapper/MPlcClient.md) |
| `mplc.lib` | Python binding stub library for pybind11 (Binary) | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| `packet_maker.lib` | Import library for `packet_maker.dll` (Binary only) | [`packet_maker`](packet_maker/packet_maker.md) |
| `packet_maker_static.lib` | Static library for protocol handling (Binary only) | [`packet_maker`](packet_maker/packet_maker.md) |
| `ascii_protocol.lib` | Import library for `ascii_protocol.dll` (ASCII only) | [`ascii_protocol`](ascii_protocol/ascii_protocol.md) |

**Usage:** Add this folder to your linker path in Visual Studio or CMake.

---

### `include\` - Header Files

| File | Description | Documentation |
|------|-------------|---------------|
| `plc_client.h` | Main C API for all PLC operations (Shared) | [`plc_client`](client_lib/plc_client.md) |
| `MPlcClient.hpp` | Modern C++ wrapper with RAII, exceptions, callbacks (Shared) | [`MPlcClient`](cpp_wrapper/MPlcClient.md) |
| `fatek_protocol.h` | Binary protocol constants, command codes, frame builder/parser (Binary only) | [`fatek_protocol`](packet_maker/fatek_protocol.md) |
| `address_parser.h` | Binary address string parser for 28 device types (Binary only) | [`address_parser`](packet_maker/address_parser.md) |
| `fatek_ascii_protocol.h` | ASCII protocol constants and frame parsing (ASCII only) | [`fatek_ascii_protocol`](ascii_protocol/fatek_ascii_protocol.md) |
| `fatek_lrc.h` | ASCII LRC checksum (ASCII only) | [`fatek_lrc`](ascii_protocol/fatek_lrc.md) |
| `fatek_ascii_address_parser.h` | ASCII address string parser (ASCII only) | [`fatek_ascii_address_parser`](ascii_protocol/fatek_ascii_address_parser.md) |

**Usage:** Add this folder to your compiler's include path.

---

### `lib\cmake\MPlcSDK\` - CMake Package
Purpose: CMake `find_package(MPlcSDK)` configuration, so your project can use the SDK through imported targets instead of hand-written include / link paths. See [CMake Integration](#cmake-integration-recommended).

---

### `library_bindings\` - Language Bindings
Purpose: Language bindings for Python and C#.

#### `python\` - Python Bindings

| File | Description | Documentation |
|------|-------------|---------------|
| `mplc.pyd` | Python module (import using `import mplc`) | [`mplc_bindings`](python_binding/mplc_bindings.md) |
| `client_lib.dll` | Required DLL for Python bindings | [`plc_client`](client_lib/plc_client.md) |
| `packet_maker.dll` / `ascii_protocol.dll` | Required protocol DLL (Binary / ASCII SDK) | [`packet_maker`](packet_maker/packet_maker.md) / [`ascii_protocol`](ascii_protocol/ascii_protocol.md) |

**Usage:**
```python
import sys
sys.path.append(r"C:\Program Files\FATEK\PLC_SDK\Binary\library_bindings\python")
import mplc
```

---
#### `csharp\` - C# Bindings

| File              | Description                        | Documentation            |
|-------------------|------------------------------------|--------------------------|
| `MPlcSDK.dll`     | C# wrapper assembly                | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md)   |
| `MPlcSDK.exe`     | C# example executable              | `examples`            |
| `MPlcClient.cs`   | C# source file for the wrapper     | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md) |
| `MPlcSDK.csproj`  | C# project file                    | [`csharp_MPlcClient`](csharp_binding/csharp_MPlcClient.md) |
| `Program.cs`      | C# example source                  | `examples`      |
| `client_lib.dll`  | Required DLL for C# bindings       | [`plc_client`](client_lib/plc_client.md)      |
| `packet_maker.dll` / `ascii_protocol.dll` | Required protocol DLL (Binary / ASCII SDK) | [`packet_maker`](packet_maker/packet_maker.md) / [`ascii_protocol`](ascii_protocol/ascii_protocol.md) |

**Usage:**
```csharp
// Add reference to MPlcSDK.dll
using MPlc;

```

---

### `MPLC_Debug_tools\` / `FBs_ASCII_Debug_tools\` - Executable Tools
Purpose: End-user tools for testing and debugging. `MPLC_Debug_tools\` is part of the Binary SDK, `FBs_ASCII_Debug_tools\` of the ASCII SDK.

| File/Category        | Description                                | Documentation     |
|----------------------|--------------------------------------------|-------------------|
| `MPlcDebugTool.exe`  | Main debug tool with 7 tabs for all SDK functionality (auto-detects the protocol DLL) | [`DEBUG_TOOL`](DEBUG_TOOL.md)   |
| `mplc_interactive_test_CLI.exe` | Command-line interactive test utility | [`CLIENT_LIB_TEST`](CLIENT_LIB_TEST.md) |

**Usage**: Run `MPlcDebugTool.exe` directly from this folder.

---

### `MPLC_examples\` / `FBs_ASCII_examples\` - Example Source Code

Purpose: Example code for all supported languages. `MPLC_examples\` is part of the Binary SDK, `FBs_ASCII_examples\` of the ASCII SDK.

> **💡 Note:** All example source files are installed with the SDK.
```text
Binary:   C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/
ASCII:    C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/
```

| Category   | Binary (`MPLC_examples\`)            | ASCII (`FBs_ASCII_examples\`)        |
|------------|--------------------------------------|--------------------------------------|
| `c\`       | C examples with CMake (15 examples)  | C examples with CMake (5 examples)   |
| `cpp\`     | C++ examples with CMake (2 examples) | C++ example (`ascii_cpp_example.cpp`) |
| `python\`  | Python example (1 example)           | Python example (1 example)           |
| `csharp\`  | C# example (1 example)               | C# example (1 example)               |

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

## Environment Variables & CMake Integration

### Environment Variables
During installation, you have the option to automatically add the SDK paths to your system environment variables. If you chose **not** to do this, you can add them manually:

```batch
# For Binary Build
set PATH=C:\Program Files\FATEK\PLC_SDK\Binary\bin;%PATH%

# For ASCII Build
set PATH=C:\Program Files\FATEK\PLC_SDK\ASCII\bin;%PATH%

# For Python (Binary shown - use the ASCII path for the ASCII SDK)
set PYTHONPATH=C:\Program Files\FATEK\PLC_SDK\Binary\library_bindings\python;%PYTHONPATH%
```

### CMake Integration (Recommended)
Instead of using environment variables, the Fatek SDK uses standard CMake `find_package` mechanisms.

```cmake
# In your CMakeLists.txt
find_package(MPlcSDK REQUIRED)

# Link against the modern imported targets
target_link_libraries(your_target MPlcSDK::Client)

# (Optional) If you are using the Binary protocol specifically:
target_link_libraries(your_target MPlcSDK::Binary)

# (Optional) If you are using the ASCII protocol specifically:
target_link_libraries(your_target MPlcSDK::ASCII)
```

To point CMake to the installed SDK, pass the `CMAKE_PREFIX_PATH` when configuring your project:

```bash
cmake .. -DCMAKE_PREFIX_PATH="C:/Program Files/FATEK/PLC_SDK/Binary"
```

**Version:** 1.2.0 | Last Updated: 2026-11-28