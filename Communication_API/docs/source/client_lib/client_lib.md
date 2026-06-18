# Client Library

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()
**Module:** `client_lib` | **Language:** C

## Overview

The Client Library provides the main C API for M-PLC communication. It implements:

- **Connection Management** - Ethernet, Serial, USB
- **Register Operations** - 16-bit and 32-bit read/write
- **Discrete Operations** - Single and batch bit operations
- **PLC Control** - RUN/STOP, System Status
- **Random Mixed Access** - Non-contiguous read/write
- **Diagnostics** - Loopback test, Enable status
- **Thread Safety** - All public functions are thread-safe

## Architecture
<pre>
┌─────────────────────────────────────────────────────────────────┐
│              Client Library (client_lib)                        │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│ ┌─────────────────────┐ ┌─────────────────────────────┐         │
│ │ plc_client.h/c      │ │ Transport Layer             │         │
│ │                     │ │                             │         │
│ │ • Client Lifecycle  │ │ ┌─────────────────────┐     │         │
│ │ • Register Ops      │ │ │ serial_transport    │     │         │
│ │ • Discrete Ops   │◄───┤ │   (Windows/Linux)   │     │         │
│ │ • PLC Control       │ │ └─────────────────────┘     │         │
│ │ • Random Access     │ │                             │         │
│ │ • Diagnostics       │ │ ┌─────────────────────┐     │         │
│ │ • Typed Operations  │ │ │ tcp_transport       │     │         │
│ │ • Callbacks         │ │ │ (Windows/Linux)     │     │         │
│ └─────────────────────┘ │ └─────────────────────┘     │         │
│                         └─────────────────────────────┘         │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
                            │
                            ▼
┌─────────────────────────────────────────────────────────────────┐
│                   packet_maker Library                          │
│           (<a href="../packer_maker/fatek_protocol.md">fatek_protocol</a> , <a href="../packer_maker/fatek_crc.md">fatek_crc</a>, <a href="../packer_maker/address_parser.md">address_parser</a>)          │
└─────────────────────────────────────────────────────────────────┘
</pre>


## Files in this Module

| File | Description | Link |
|------|-------------|------|
| `plc_client.h` / `plc_client.c` | Main C API for all PLC operations | [View](plc_client.md) |
| `serial_transport.h` / `serial_transport.c` | Cross-platform serial communication | [View](serial_transport.md) |
| `tcp_transport.h` / `tcp_transport.c` | Cross-platform TCP/IP communication | [View](tcp_transport.md) |

## Key Features

### Thread Safety
All public functions in `plc_client.h` are protected by a **critical section mutex**, making them safe for multi-threaded applications.

### Cross-Platform
- **Windows:** Uses Winsock2, Windows API for serial
- **Linux:** Uses POSIX sockets, termios for serial

### Transport Abstraction
The client automatically selects the appropriate transport based on connection type:
- `CONNECTION_ETHERNET` → TCP transport
- `CONNECTION_SERIAL` → Serial transport
- `CONNECTION_USB` → Serial transport (USB-to-Serial)

## Connection Types

| Type | Value | Description |
|------|-------|-------------|
| `CONNECTION_ETHERNET` | 0 | TCP/IP connection |
| `CONNECTION_SERIAL` | 1 | RS-232/RS-485 serial |
| `CONNECTION_USB` | 2 | USB-to-Serial adapter |

## Dependencies

- Standard C libraries: `stdlib.h`, `string.h`, `stdio.h`
- Platform-specific: `winsock2.h` (Windows) / `sys/socket.h` (Linux)
- Internal: `packet_maker` library

## Related Modules

- [Packet Maker](../packer_maker/packet_maker.md) - Protocol frame building
- [C++ Wrapper](../cpp_wrapper/MPlcClient.md) - Modern C++ interface
- [Python Bindings](../python_binding/mplc_bindings.md) - Python interface

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0.3 | 2026-06-15 | Complete documentation |
| 1.0.0 | 2024-12-23 | Initial release |