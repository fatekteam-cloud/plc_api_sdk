# **M-PLC SDK User Manual**

**Version:** 1.0.10  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-08-13

---

## Table of Contents

1. [Introduction](#introduction)
2. [System Requirements](#system-requirements)
3. [Installation](#installation)
4. [SDK Folder Structure](#sdk-folder-structure)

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
Double-click `MPlcSDK_Setup_V1.0.10.exe` and click **Yes** if prompted by User Account Control.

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
Default location: `C:\Program Files\MPlcSDK_V1.0.10`

**Tip:** You can change this if needed, but the default is recommended.
#### Step 5: Install
Click **Install** and wait for the installation to complete.

#### Step 6: Finish
Click **Finish** to close the installer.

### Manual Setup (Advanced Users)

If you prefer to install manually:

```bash
# Extract the SDK to your preferred location
# Example: C:\Program Files\MPlcSDK_V1.0.10

# Add bin folder to PATH
# Windows: Set Environment Variables
# Linux: export PATH=$PATH:/opt/mplc/bin
```

### Environment Variables

The installer automatically sets these environment variables:

| Variable | Value | Purpose |
|----------|-------|---------|
| **MPLC_SDK_ROOT** | `C:\Program Files\MPlcSDK_V1.0.10` | SDK root directory |
| **MPLC_SDK_BIN** | `C:\Program Files\MPlcSDK_V1.0.10\bin` | Runtime DLLs |
| **MPLC_SDK_LIB** | `C:\Program Files\MPlcSDK_V1.0.10\library` | Static libraries |
| **MPLC_SDK_INCLUDE** | `C:\Program Files\MPlcSDK_V1.0.10\include` | Header files |
| **MPLC_SDK_TOOLS** | `C:\Program Files\MPlcSDK_V1.0.10\M_PLC_Debug_tools` | Executable tools |
| **MPLC_SDK_BINDINGS** | `C:\Program Files\MPlcSDK_V1.0.10\library_bindings` | Language bindings |

**Manual Setup:**

```
Windows:
  System Properties → Advanced → Environment Variables → System Variables
  Add:
    MPLC_SDK_ROOT = C:\Program Files\MPlcSDK_V1.0.10

Linux:
  export MPLC_SDK_ROOT=/opt/mplc
  export PATH=$PATH:$MPLC_SDK_ROOT/bin
```

---

## SDK Folder Structure

After installation, you will see this folder structure:

```
C:\Program Files\MPlcSDK_V1.0.10\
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

### Continue Reading
- [`Quick Start Guide`](user_manual_quickstart.md) → - Get started with C, C++, Python, C# examples
- [`Reference Guide`](user_manual_reference.md) → - Connection guide, API reference, tools, troubleshooting
 

Copyright © 2026 Fatek Automation Corporation. All rights reserved.

