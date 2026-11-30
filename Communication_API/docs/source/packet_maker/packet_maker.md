# **Packet Maker Library**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**Module:** `packet_maker` | **Language:** C

## Overview

The Packet Maker library handles the low-level protocol implementation for M-PLC binary communication with M-Series PLCs. It provides:

- **CRC16-Modbus calculation** for frame integrity verification
- **Frame building** for all 11 Fatek protocol commands
- **Frame parsing** for response messages from PLC
- **Address parsing** for 28 device types `(X, Y, M, S, T, C, D, R, F, WX, WY, WM, WS, WT, WC, RT, RC, DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)`

For the parallel FATEK ASCII text protocol used by FBs-Series PLCs, see the [`ascii_protocol`](../ascii_protocol/ascii_protocol.md) library — the two protocol libraries have the same shape (checksum, frame builder/parser, address parser) and are consumed by the same [`client_lib`](../client_lib/client_lib.md). The client library dispatches to one or the other based on the build mode (`FATEK_PROTOCOL=BINARY|ASCII|COMBINED`).

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/)
```

| Example | Description |
|---------|-------------|
| `test_crc.c` | CRC16-Modbus calculation test |
| `test_protocol.c` | Protocol frame builder/parser test |
| `test_address_parser.c` | Address parser test for all 28 device types |

## Architecture

<pre>
┌────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                                               packet_maker Library                                                                     │
├────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ ┌─────────────────────────────────────────┐ ┌─────────────────────────────────────────────────┐ ┌────────────────────────────────────────────────┐     │
│ │             <a href="fatek_crc.html">fatek_crc</a>                   │ │                <a href="fatek_protocol.html">fatek_protocol</a>                   │ │                  <a href="address_parser.html">address_parser</a>                │     │
│ │                                         │ │                                                 │ │                                                │     │
│ │              • CRC16-                   │ │              • Frame Builder                    │ │                    • Parse "D100" →            │     │
│ │                Modbus                   │ │              • Frame Parser                     │ │                     Device=0x44,               │     │
│ │                                         │ │              • Error Strings                    │ │                     Addr=100                   │     │
│ └─────────────────────────────────────────┘ └─────────────────────────────────────────────────┘ └────────────────────────────────────────────────┘     │
└────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
                                                                        │
                                                                        ▼
┌───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                                                client_lib (plc_client)                                                                │
│                                       ── dispatch: FATEK_BUILD_BINARY → here; FATEK_BUILD_ASCII → ascii_protocol ──                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
</pre>


## Module

| File | Description | Link |
|------|-------------|------|
| `fatek_crc.h` / `fatek_crc.c` | CRC16-Modbus calculation | [View](fatek_crc.md) |
| `fatek_protocol.h` / `fatek_protocol.c` | Frame builder/parser for all commands | [View](fatek_protocol.md) |
| `address_parser.h` / `address_parser.c` | PLC address string parser (28 device types) | [View](address_parser.md) |

## Protocol Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `FATEK_QUERY_HEADER` | 0x51 | Query message start |
| `FATEK_RESPONSE_HEADER` | 0x52 | Response message start |
| `FATEK_PROTOCOL_ID` | 0x10 | Protocol identifier |
| `FATEK_TERMINATOR_HIGH` | 0x55 | Terminator byte 1 |
| `FATEK_TERMINATOR_LOW` | 0xAA | Terminator byte 2 |

## Frame Structure
### Query Frame (Sent to PLC)

| Header  |	ID	    |Length	    |STN	    |CMD	   |DATA	   |CRC	       |Terminator|
|---------|---------|-----------|-----------|----------|-----------|-----------|----------|
| 0x51	  | 0x10	|2 bytes	|1 byte	    |1 byte	   |n bytes	   |2 bytes	   |0x55AA    |

### Response Frame (Received from PLC)

| Header   |ID	    |Length	   |STN  	|CMD	  |ERR	    |DATA	   |CRC	     |Terminator|
|----------|--------|----------|--------|---------|---------|----------|---------|----------|
| 0x52	   |0x10	|2 bytes   |1 byte	|1 byte	  |1 byte	|n bytes   |2 bytes	 |0x55AA|


## Build Modes

- `packet_maker.dll` is only built when the SDK is compiled with `FATEK_PROTOCOL=BINARY` or `FATEK_PROTOCOL=COMBINED`:

```powershell
# Binary only — builds packet_maker.dll
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release

# Combined — builds both packet_maker.dll and ascii_protocol.dll
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```

- The `FATEK_PROTOCOL=ASCII` build does not produce `packet_maker.dll` — that mode uses `ascii_protocol.dll` instead.

## Dependencies

- Standard C libraries: `stdint.h`, `stddef.h`, `stdlib.h`, `string.h`

## Related Modules

- [`ASCII Protocol`](../ascii_protocol/ascii_protocol.md) — Parallel protocol library for FBs-Series PLCs
- [Client Library (plc_client)](../client_lib/plc_client.md) - Uses this library for communication
- [C++ Wrapper (MPlcClient)](../cpp_wrapper/MPlcClient.md) - High-level interface

## Version 
Version: 1.2.0 | Last Updated: 2026-11-05