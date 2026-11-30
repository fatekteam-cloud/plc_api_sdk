# **ASCII Protocol Library**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**Module:** `ascii_protocol` | **Language:** C

## Overview

The ASCII Protocol library handles the low-level protocol implementation for **FATEK FBs Series PLCs** using the FATEK ASCII text protocol. It is the counterpart to [`packet_maker`](../packet_maker/packet_maker.md) (the binary protocol used by M-Series PLCs) and provides a parallel set of primitives that share the same shape:

- **LRC checksum** calculation (sum mod 256, transmitted as 2 hex chars) — see [`fatek_lrc`](fatek_lrc.md)
- **Frame building** and **parsing** for all 12 ASCII commands — see [`fatek_ascii_protocol`](fatek_ascii_protocol.md)
- **Address parsing** and formatting for all 28 device types — see [`fatek_ascii_address_parser`](fatek_ascii_address_parser.md)

Both `packet_maker` and `ascii_protocol` are consumed by the same client library ([`client_lib`](../client_lib/client_lib.md)); the client dispatches to one or the other based on the build-time macro `FATEK_PROTOCOL=BINARY|ASCII|COMBINED`.

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
> `C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/`

| Example | Description |
|---------|-------------|
| `ascii_basic_read.c` | Read registers over ASCII (frame build + parse + address format) |
| `ascii_basic_write.c` | Write registers over ASCII |
| `ascii_discrete.c` | Discrete bit read/write over ASCII |
| `ascii_loopback.c` | CMD 4E echo test |

## Architecture

<pre>
┌─────────────────────────────────────────────────────────────────────────────────┐
│                              ascii_protocol Library                             │
├─────────────────────────────────────────────────────────────────────────────────┤
│ ┌───────────────────────────────┐ ┌───────────────────────────────────────────┐ │
│ │        fatek_lrc              │ │          fatek_ascii_protocol             │ │
│ │                               │ │                                           │ │
│ │  • Sum-mod-256 LRC            │ │  • Frame builder   (build query)          │ │
│ │  • STX-inclusive              │ │  • Frame parser    (parse response)       │ │
│ │  • 2-char uppercase hex       │ │  • Frame verifier  (verify frame)         │ │
│ │  • Frame verification         │ │  • Error strings   ('0'..'A' → text)      │ │
│ │                               │ │  • Station helpers (format / parse)       │ │
│ └───────────────────────────────┘ └───────────────────────────────────────────┘ │
│ ┌─────────────────────────────────────────────────────────────────────────────┐ │
│ │                         fatek_ascii_address_parser                          │ │
│ │                                                                             │ │
│ │  • "D00012" ↔ (0x44, 12, isBit=false)                                       │ │
│ │  • "DWX0000" ↔ (0x445758, 0, isBit=false)                                   │ │
│ │  • 28 device types, longest-prefix-first matching                           │ │
│ │  • Zero-padded decimal digits after prefix (4 or 5 digits)                  │ │
│ └─────────────────────────────────────────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────────────────────┘
                                   │
                                   ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                             client_lib (plc_client)                             │
├─────────────────────────────────────────────────────────────────────────────────┤
│                                                                                 │
│   #if defined(FATEK_BUILD_ASCII) || defined(FATEK_BUILD_COMBINED)               │
│       → ascii_*_nolock()  dispatch to this library                              │
│   #else                                                                         │
│       → binary_*_nolock() dispatch to packet_maker                              │
│                                                                                 │
└─────────────────────────────────────────────────────────────────────────────────┘
</pre>

## Module Files

| File | Description | Link |
|------|-------------|------|
| `fatek_lrc.h` / `fatek_lrc.c` | LRC checksum calculation and frame verification | [View](fatek_lrc.md) |
| `fatek_ascii_protocol.h` / `fatek_ascii_protocol.c` | Frame builder / parser for all commands | [View](fatek_ascii_protocol.md) |
| `fatek_ascii_address_parser.h` / `fatek_ascii_address_parser.c` | Text address ↔ numeric device type + address | [View](fatek_ascii_address_parser.md) |

## Wire Format

### Query Frame (Master → PLC)

```text
STX(1) | STN(2) | CMD(2) | DATA(n) | LRC(2) | ETX(1)
```

### Response Frame (PLC → Master)

```text
STX(1) | STN(2) | CMD(2) | ERR(1) | DATA(n) | LRC(2) | ETX(1)
```

The ERR byte is present **only in responses**. See [`fatek_ascii_protocol`](fatek_ascii_protocol.md) for the full field breakdown.

## Commands Supported

| Command | String | Description |
|---------|--------|-------------|
| 40H | `"40"` | Read PLC system status |
| 41H | `"41"` | RUN/STOP control |
| 42H | `"42"` | Single discrete control |
| 43H | `"43"` | Read enable/disable status |
| 44H | `"44"` | Read discrete points |
| 45H | `"45"` | Write discrete points |
| 46H | `"46"` | Read register values |
| 47H | `"47"` | Write register values |
| 48H | `"48"` | Random mixed read |
| 49H | `"49"` | Random mixed write |
| 4EH | `"4E"` | Loopback test |
| 53H | `"53"` | Detail status |

## Build Modes

The ASCII protocol library is compiled only when the SDK is built for ASCII or COMBINED:

| CMake option | Effect | Macro defined |
|--------------|--------|---------------|
| `-DFATEK_PROTOCOL=BINARY` | Binary only. `packet_maker.dll` built. `ascii_protocol.dll` **not** built | `FATEK_BUILD_BINARY` |
| `-DFATEK_PROTOCOL=ASCII` | ASCII only. `ascii_protocol.dll` built. `packet_maker.dll` **not** built | `FATEK_BUILD_ASCII` |
| `-DFATEK_PROTOCOL=COMBINED` | Both DLLs built. Runtime protocol selection via `plc_client_set_protocol()` | `FATEK_BUILD_BINARY` + `FATEK_BUILD_ASCII` + `FATEK_BUILD_COMBINED` + `FATEK_HAS_BOTH_PROTOCOLS` |

The library filename (`ascii_protocol.dll`) is identical in every build mode that compiles it. Only the installer path differs (`MPlcSDK_ASCII_V1.2.0/` vs `MPlcSDK_Combined_V1.2.0/`).

## Dependencies

- Standard C libraries: `stdint.h`, `stddef.h`, `stdbool.h`, `stdlib.h`, `string.h`, `stdio.h`, `ctype.h`
- No external dependencies

## Related Modules

- [Packet Maker](../packet_maker/packet_maker.md) — Binary protocol (M-Series)
- [Client Library (plc_client)](../client_lib/plc_client.md) — Consumes both protocol libraries
- [Serial Transport](../client_lib/serial_transport.md) — Typical transport for ASCII (FBs is commonly serial)
- [TCP Transport](../client_lib/tcp_transport.md) — Ethernet transport (supported when FBs model has Ethernet)

## Version

**Version:** 1.2.0 | **Last Updated:** 2026-09-04
