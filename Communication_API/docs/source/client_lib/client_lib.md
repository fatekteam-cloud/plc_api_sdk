# **Client Library**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**Module:** `client_lib` | **Language:** C

## Overview

The Client Library provides the main C API for M-PLC communication. It is **protocol-aware**: the same public functions work for both the binary protocol (M-Series) and the ASCII protocol (FBs-Series), with the active protocol fixed at compile time (`FATEK_BUILD_BINARY`, `FATEK_BUILD_ASCII`) or selectable at runtime (`FATEK_BUILD_COMBINED`).
It implements:

- **Connection Management** - Ethernet, Serial, USB
- **Register Operations** - 16-bit and 32-bit read/write
- **Discrete Operations** - Single and batch bit operations
- **PLC Control** - RUN/STOP, System Status
- **Random Mixed Access** - Non-contiguous read/write
- **Diagnostics** - Loopback test, Enable status
- **Typed Operations** — String address with automatic type conversion
- **Protocol Dispatch** — Compile-time or runtime selection between `packet_maker` and `ascii_protocol`
- **Thread Safety** - All public functions are thread-safe

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/ (binary examples)
C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/ (ASCII examples)
```

| Example | Description |
|---------|-------------|
| `basic_read.c` | Read registers from PLC (binary) |
| `basic_write.c` | Write registers to PLC (binary) |
| `batch_operations.c` | Batch read/write operations (binary) |
| `discrete_operations.c` | Discrete I/O operations (binary) |
| `random_access.c` | Random mixed access (binary) |
| `plc_control.c` | PLC control commands (binary) |
| `loopback_test.c` | Communication test (binary) |
| `mplc_interactive_test_CLI.c`| Interactive test program (binary) |
| `ascii_basic_read.c` | Read registers over ASCII (FBs-Series) |
| `ascii_basic_write.c` | Write registers over ASCII (FBs-Series) |
| `ascii_discrete.c` | Discrete I/O over ASCII (FBs-Series) |
| `ascii_loopback.c` | Loopback test over ASCII (FBs-Series) |

## Architecture
<pre>
┌───────────────────────────────────────────────────────────────────────────────┐
│                         Client Library (client_lib)                           │
├───────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│  ┌─────────────────────────────────────┐ ┌──────────────────────────────────┐ │
│  │ plc_client.h/c                      │ │ Transport Layer                  │ │
│  │                                     │ │                                  │ │
│  │ • Client Lifecycle                  │ │ ┌──────────────────────────────┐ │ │
│  │ • Register Ops (16/32-bit)          │ │ │ serial_transport             │ │ │
│  │ • Discrete Ops                      │◄┤ │   (Windows / Linux)          │ │ │
│  │ • PLC Control                       │ │ └──────────────────────────────┘ │ │
│  │ • Random Access                     │ │ ┌──────────────────────────────┐ │ │
│  │ • Diagnostics                       │ │ │ tcp_transport                │ │ │
│  │ • Typed Operations                  │ │ │   (Windows / Linux)          │ │ │
│  │ • String Address Ops                │ │ └──────────────────────────────┘ │ │
│  │ • Protocol Dispatch  ─────────┐     │ │                                  │ │
│  │ • Alignment Enforcement       │     │ │                                  │ │
│  └───────────────────────────────┼─────┘ └──────────────────────────────────┘ │
│                                  │                                            │
│                                  ▼                                            |
│  ┌─────────────────────────────────────────────────────────────────────────┐  │
│  │                     Protocol Library (compile-time / runtime)           │  │
│  │                                                                         │  │
│  │   #if FATEK_BUILD_BINARY  ────►  packet_maker                           │  │
│  │                                   (<a href="../packer_maker/fatek_protocol.md">fatek_protocol</a>, <a href="../packer_maker/fatek_crc.md">fatek_crc</a>,           │  │
│  │                                    <a href="../packer_maker/address_parser.md">address_parser</a>)                      │  │
│  │                                                                         │  │
│  │   #if FATEK_BUILD_ASCII   ────►  ascii_protocol                         │  │
│  │                                   (<a href="../ascii_protocol/fatek_ascii_protocol.md">fatek_ascii_protocol</a>, <a href="../ascii_protocol/fatek_lrc.md">fatek_lrc</a>,     │  │
│  │                                    <a href="../ascii_protocol/fatek_ascii_address_parser.md">fatek_ascii_address_parser</a>)          │  │
│  │                                                                         │  │
│  └─────────────────────────────────────────────────────────────────────────┘  │
│                                                                               │
└───────────────────────────────────────────────────────────────────────────────┘
</pre>

## Module

| File | Description | Link |
|------|-------------|------|
| `plc_client.h` / `plc_client.c` | Main C API for all PLC operations | [View](plc_client.md) |
| `serial_transport.h` / `serial_transport.c` | Cross-platform serial communication | [View](serial_transport.md) |
| `tcp_transport.h` / `tcp_transport.c` | Cross-platform TCP/IP communication | [View](tcp_transport.md) |

## Key Features

### Thread Safety
All public functions in `plc_client.h` are protected by a **critical section mutex**, making them safe for multi-threaded applications. In COMBINED builds, the mutex also protects the `client->protocol` field, so `plc_client_set_protocol()` and every read/write call serialize correctly.

### Cross-Platform
- **Windows:** Uses Winsock2, Windows API for serial
- **Linux:** Uses POSIX sockets, termios for serial

### Transport Abstraction
The client automatically selects the appropriate transport based on connection type:
| `ConnectionType` | Transport |
|---|---|
| `CONNECTION_ETHERNET` | TCP transport |
| `CONNECTION_SERIAL` | Serial transport |
| `CONNECTION_USB` | Serial transport (USB-to-Serial) |

### Protocol Dispatch

The client library dispatches every register, discrete, and control operation to one of two protocol backends. Which backend is used depends on the compile-time build mode:

| Build macro | Dispatch behaviour |
|---|---|
| `FATEK_BUILD_BINARY` | Every operation calls the `binary_*_nolock()` functions, which use `packet_maker` (CRC16-Modbus, binary frame format) |
| `FATEK_BUILD_ASCII` | Every operation calls the `ascii_*_nolock()` functions, which use `ascii_protocol` (LRC, STX/ETX framing, text addresses) |
| `FATEK_BUILD_COMBINED` | Every operation reads `client->protocol` and calls the `binary_*` or `ascii_*` variant accordingly |

This dispatch is transparent to callers — `plc_client_read_register_ex()`, `plc_client_write_discrete_batch()`, `plc_client_get_system_status()`, and all other public functions behave identically regardless of the active protocol. The only observable difference is the **wire format** the PLC sees.

### Protocol Selection (COMBINED only)

When the SDK is built with `-DFATEK_PROTOCOL=COMBINED`, three additional public functions become available, guarded by `FATEK_HAS_BOTH_PROTOCOLS` in `plc_client.h`:

```c
int          plc_client_set_protocol(PlcClient* client, ProtocolType protocol);
ProtocolType plc_client_get_protocol(PlcClient* client);
const char*  plc_client_protocol_name(ProtocolType protocol);
```

The `ProtocolType` enum is:

```c
typedef enum {
    PROTOCOL_BINARY = 0,   // M-Series (packet_maker)
    PROTOCOL_ASCII  = 1    // FBs-Series (ascii_protocol)
} ProtocolType;
```

- **Recommended usage:** call `plc_client_set_protocol()` before `plc_client_connect*()` or `plc_client_connect_ex()`. In COMBINED builds, `ExtendedConnectionParams` also has a `protocol` field, so you can pass the protocol at connect time in a single call. See [plc_client_set_protocol](plc_client.md/#plc_client_set_protocol) for details.

- In single-protocol builds (`FATEK_BUILD_BINARY` or `FATEK_BUILD_ASCII` alone), the protocol is fixed at compile time and none of these three functions exist — attempting to call them will fail at link time.

#### Alignment Rule
Two device families are **word / double-word** overlays — one address in the overlay maps to a fixed run of physical bits. To avoid tearing during a read or write, the SDK enforces an address-alignment rule per protocol:

| **Overlay device**	           | **Binary (M-Series)**	  |**ASCII (FBs-Series)**|
|----------------------|----------------------|-------------------|
| `WX`(word input)	           |multiple of 16	       |multiple of 8|
| `WY` (word output)	           |multiple of 16	       |multiple of 8|
| `WM` (word internal)	       |multiple of 16	       |multiple of 8|
| `DWX` (double word input)	   |multiple of 32	       |multiple of 16|
| `DWY` (double word output)	   |multiple of 32	       |multiple of 16|
| `DWM` (double word internal)   |multiple of 32	       |multiple of 16|


This rule is enforced by `plc_client.c::validate_alignment()` before any frame is built, so a misaligned call never reaches the wire. A misaligned call returns `-1` and stores the following in lastError / errorString:

```text
"Address not aligned for device 0x.. at address ..
 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"
```

- **Other devices have no alignment requirement:**
    - Bit devices: `X, Y, M, S, T, C`
    - 16-bit registers: `D, R, F, WS, WT, WC, RT, RC`
    - 32-bit registers: `DD, DR, DF, DWS, DWT, DWC, DRT, DRC`

In COMBINED builds the alignment is chosen per call from `client->protocol` — 
`check_word_alignment_proto()` uses the binary stride when `client->protocol == PROTOCOL_BINARY`, the ASCII stride when `client->protocol == PROTOCOL_ASCII`.


## Connection Types

```c
typedef enum {
    CONNECTION_ETHERNET = 0,   // TCP/IP connection
    CONNECTION_SERIAL   = 1,   // RS-232 / RS-485 serial
    CONNECTION_USB      = 2    // USB-to-Serial adapter
} ConnectionType;
```

| Type | Value | Description | Typical use| 
|------|-------|-------------|------------|
| `CONNECTION_ETHERNET` | 0 | TCP/IP connection |M-Series (binary) via Ethernet, FBs-Series (ASCII) with Ethernet module|
| `CONNECTION_SERIAL` | 1 | RS-232/RS-485 serial |FBs-Series via RS-232/RS-485, M-Series via COM port|
| `CONNECTION_USB` | 2 | USB-to-Serial adapter |USB-to-Serial adapters for both families|

## Build Modes
The client library's protocol backend is selected at build time:

| **CMake option**	                   |**Effect**	                                                                |**Macro defined**|
|-----|----|---|
| `-DFATEK_PROTOCOL=BINARY`	       |Binary only. `packet_maker.dll` built. `ascii_protocol.dll` not built	    |`FATEK_BUILD_BINARY`|
| `-DFATEK_PROTOCOL=ASCII`	       |ASCII only. `ascii_protocol.dll` built. `packet_maker.dll` not built	    |`FATEK_BUILD_ASCII`|
| `-DFATEK_PROTOCOL=COMBINED`	       |Both DLLs built. Runtime protocol selection	                            |`FATEK_BUILD_BINARY + FATEK_BUILD_ASCII + FATEK_BUILD_COMBINED + FATEK_HAS_BOTH_PROTOCOLS`|


## Build commands
```ps
# BINARY (M-Series only)
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release

# ASCII (FBs-Series only)
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release

# COMBINED (both protocols, runtime selectable)
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```

- **DLL names never change** — always `client_lib.dll`, `packet_maker.dll` (binary), `ascii_protocol.dll` (ASCII). Only the install folder differs (`MPlcSDK_Binary_V1.2.0\`, `MPlcSDK_ASCII_V1.2.0\`).

## Dependencies

- Standard C libraries: `stdlib.h`, `string.h`, `stdio.h`
- Platform-specific: `winsock2.h` (Windows) / `sys/socket.h` (Linux)
- Internal: 
    - `packet_maker library` (binary protocol) — when `FATEK_BUILD_BINARY` is defined
    - `ascii_protocol library` (ASCII protocol) — when `FATEK_BUILD_ASCII` is defined
    - `Both` — when `FATEK_BUILD_COMBINE`D is defined

## Related Modules

- [Packet Maker](../packet_maker/packet_maker.md) - Protocol frame building
- [ASCII Protocol](../ascii_protocol/ascii_protocol.md) — ASCII protocol (FBs-Series)
- [C++ Wrapper](../cpp_wrapper/MPlcClient.md) - Modern C++ interface
- [Python Bindings](../python_binding/mplc_bindings.md) - Python interface
- [C# Bindings](../csharp_binding/csharp_MPlcClient.md) — C# interface

## Version
Version: 1.2.0| Last Updated: 2026-11-28