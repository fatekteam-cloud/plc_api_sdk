# Packet Maker Library

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()
**Module:** `packet_maker` | **Language:** C

## Overview

The Packet Maker library handles the low-level protocol implementation for M-PLC binary communication. It provides:

- **CRC16-Modbus calculation** for frame integrity verification
- **Frame building** for all 11 Fatek protocol commands
- **Frame parsing** for response messages from PLC
- **Address parsing** for 28 device types `(X, Y, M, S, T, C, D, R, F, WX, WY, WM, WS, WT, WC, RT, RC, DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)`

## 📁 Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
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
└───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
</pre>


## Files in this Module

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


## Dependencies

- Standard C libraries: `stdint.h`, `stddef.h`, `stdlib.h`, `string.h`

## Related Modules

- [Client Library (plc_client)](../client_lib/plc_client.md) - Uses this library for communication
- [C++ Wrapper (MPlcClient)](../cpp_wrapper/MPlcClient.md) - High-level interface

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0.3 | 2026-06-15 | Complete 28 device type support |
| 1.0.0 | 2024-12-23 | Initial release |