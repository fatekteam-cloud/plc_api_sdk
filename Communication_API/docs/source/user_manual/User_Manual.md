# **M-PLC SDK User Manual**

**Version:** 1.1.0  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-09-04

---

## Table of Contents

1. [Introduction](#introduction)
2. [System Requirements](#system-requirements)
3. [Installation](#installation)
4. [SDK Folder Structure](#sdk-folder-structure)

---

## Introduction

Welcome to the **M-PLC Communication SDK**! This SDK provides a complete solution for communicating with Fatek PLCs.

### What is M-PLC SDK?

The M-PLC SDK is a professional-grade software development kit that allows you to:

- ✅ Read and write data from Fatek M-Series (binary) and FBs-Series (ASCII) PLCs
- ✅ Control PLC execution (RUN/STOP)
- ✅ Monitor PLC status
- ✅ Support multiple programming languages (C, C++, Python, C#)
- ✅ Connect via Ethernet, Serial, or USB

### Key Features

| Feature | Description |
|---------|-------------|
| **Two protocols** | Binary (M-Series) via `packet_maker`, ASCII (FBs-Series) via `ascii_protocol` |
| **Protocol dispatch** | Same API for both — build with `BINARY`, `ASCII`, or `COMBINED` |
| **11 binary commands** | Full implementation of Fatek binary protocol commands (40H–4EH) |
| **12 ASCII commands** | Full implementation of Fatek ASCII commands (`"40"`–`"53"`) |
| **28 device types** | X, Y, M, S, T, C, D, R, F, WX, WY, WM, WS, WT, WC, RT, RC, DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC |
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

### Which Installer to Use?

| Installer | Target PLCs | Protocols | Install folder |
|---|---|---|---|
| `MPlcSDK_Binary_Setup_V1.1.0.exe` | M-Series only | Binary | `C:\Program Files\MPlcSDK_Binary_V1.1.0\` |
| `FBsSDK_ASCII_Setup_V1.1.0.exe` | FBs-Series only | ASCII | `C:\Program Files\MPlcSDK_ASCII_V1.1.0\` |
| Combined (optional) | Both | Binary + ASCII | `C:\Program Files\MPlcSDK_Combined_V1.1.0\` |

The **combined** installer is optional — most customers will use either the binary or the ASCII installer depending on their PLC family.

### Installer Setup

#### Step 1: Run the Installer
Double-click the appropriate installer (`MPlcSDK_Binary_Setup_V1.1.0.exe` or `FBsSDK_ASCII_Setup_V1.1.0.exe`) and click **Yes** if prompted by User Account Control.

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
Default location:
- Binary: `C:\Program Files\MPlcSDK_Binary_V1.1.0`
- ASCII: `C:\Program Files\MPlcSDK_ASCII_V1.1.0`

**Tip:** You can change this if needed, but the default is recommended.
#### Step 5: Install
Click **Install** and wait for the installation to complete.

#### Step 6: Finish
Click **Finish** to close the installer.

### Manual Setup (Advanced Users)

If you prefer to install manually:

```bash
# Extract the SDK to your preferred location
# Example: C:\Program Files\MPlcSDK_Binary_V1.1.0

# Add bin folder to PATH
# Windows: Set Environment Variables
# Linux: export PATH=$PATH:/opt/mplc/bin
```

### Environment Variables

The installer automatically sets these environment variables:

| Variable | Binary value | ASCII value | Purpose |
|----------|--------------|-------------|---------|
| **MPLC_SDK_ROOT** | `C:\Program Files\MPlcSDK_Binary_V1.1.0` | `C:\Program Files\MPlcSDK_ASCII_V1.1.0` | SDK root directory |
| **MPLC_SDK_BIN** | `...\bin` | `...\bin` | Runtime DLLs |
| **MPLC_SDK_LIB** | `...\library` | `...\library` | Static libraries |
| **MPLC_SDK_INCLUDE** | `...\include` | `...\include` | Header files |
| **MPLC_SDK_TOOLS** | `...\M_PLC_Debug_tools` | `...\M_PLC_Debug_tools` | Executable tools |
| **MPLC_SDK_BINDINGS** | `...\library_bindings` | `...\library_bindings` | Language bindings |

**Manual Setup:**

```
Windows:
  System Properties → Advanced → Environment Variables → System Variables
  Add:
    MPLC_SDK_ROOT = C:\Program Files\MPlcSDK_Binary_V1.1.0

Linux:
  export MPLC_SDK_ROOT=/opt/mplc
  export PATH=$PATH:$MPLC_SDK_ROOT/bin
```

---

## SDK Folder Structure

After installing the binary SDK, you will see this folder structure:

```
C:\Program Files\MPlcSDK_Binary_V1.1.0\
│\
├── bin\                                        # Runtime Binaries (DLLs)\
│ ├── client_lib.dll                            # Core C client library\
│ ├── packet_maker.dll                          # Binary protocol library\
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
│ ├── fatek_protocol.h                          # Binary protocol constants\
│ ├── address_parser.h                          # Binary address parser\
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
├── MPLC_examples\                              # Example Source Code (binary)\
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
│   ├── ascii_protocol/                                 # (present only in Combined/ASCII installs)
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

The ASCII SDK uses the same layout but replaces `packet_maker.dll` with `ascii_protocol.dll` and adds `fatek_lrc.h`, `fatek_ascii_protocol.h`, `fatek_ascii_address_parser.h` to `include\`. Its example tree is `ASCII_examples\`.

For the full file-level layout, see [`installed_folder_structure.md`](installed_folder_structure.md).

---

### Continue Reading
- [`Quick Start Guide`](user_manual_quickstart.md) → - Get started with C, C++, Python, C# examples
- [`Reference Guide`](user_manual_reference.md) → - Connection guide, API reference, tools, troubleshooting

Copyright © 2026 Fatek Automation Corporation. All rights reserved.