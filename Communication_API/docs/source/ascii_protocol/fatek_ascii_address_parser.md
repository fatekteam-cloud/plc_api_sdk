# **ASCII Address String Parser**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `fatek_ascii_address_parser.h` / `fatek_ascii_address_parser.c` | **Module:** [`ascii_protocol`](ascii_protocol.md)

## Overview

This module converts between numeric device-type codes (as used by the C API) and the zero-padded text-address format required by the FATEK ASCII protocol (as used by FBs Series PLCs). For example, it maps:

- `0x44` + address `12` → `"D00012"`
- `"DWX0000"` → `0x445758` + address `0` + isBit=`false`

It supports all **28 FATEK device types** used by the SDK — bits (X, Y, M, S, T, C), 16-bit registers (D, R, F), 16-bit word overlays (WX, WY, WM, WS, WT, WC, RT, RC), 32-bit registers (DD, DR, DF), and 32-bit overlays (DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC).

The ASCII protocol **requires the text-address form on the wire** — there is no packed-binary equivalent, unlike the binary protocol where the device code + 16-bit integer is the transmission format. This is why the C API dispatches to this module whenever the active protocol is ASCII.

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
> `C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/`

| Example | Description |
|---------|-------------|
| `ascii_basic_read.c` | Uses `fatek_ascii_format_address()` to build `"D00012"` from `(0x44, 12)` |
| `ascii_basic_write.c` | Same, for writes |
| `ascii_discrete.c` | Formats bit addresses like `"Y00016"` |
| `ascii_loopback.c` | Loopback does not use this module |

## Architecture

<pre>
┌──────────────────────────────────────────────────────────────────────────┐
│                       fatek_ascii_address_parser.c                       │
├──────────────────────────────────────────────────────────────────────────┤
│                                                                          │
│  ASCII_DEVICE_MAP[]  (static table, ordered longest-prefix-first)        │
│  ┌────────┬──────────┬───────┬────────┬───────┬───────┐                  │
│  │ prefix │ type     │ isBit │ minAdr │ max   │ width │                  │
│  ├────────┼──────────┼───────┼────────┼───────┼───────┤                  │
│  │ "DWX"  │ 0x445758 │ 0     │ 0      │ 9968  │ 4     │                  │
│  │ "DWY"  │ 0x445759 │ 0     │ 0      │ 9968  │ 4     │                  │
│  │ …      │ …        │ …     │ …      │ …     │ …     │                  │
│  │ "DD"   │ 0x4444   │ 0     │ 0      │ 65534 │ 5     │                  │
│  │ "DR"   │ 0x4452   │ 0     │ 0      │ 65534 │ 5     │                  │
│  │ "DF"   │ 0x4446   │ 0     │ 0      │ 65534 │ 5     │                  │
│  │ "WX"   │ 0x5758   │ 0     │ 0      │ 9984  │ 4     │                  │
│  │ "WY"   │ 0x5759   │ 0     │ 0      │ 9984  │ 4     │                  │
│  │ …      │ …        │ …     │ …      │ …     │ …     │                  │
│  │ "X"    │ 0x58     │ 1     │ 0      │ 9999  │ 4     │                  │
│  │ "Y"    │ 0x59     │ 1     │ 0      │ 9999  │ 4     │                  │
│  │ …      │ …        │ …     │ …      │ …     │ …     │                  │
│  └────────┴──────────┴───────┴────────┴───────┴───────┘                  │
│  (excerpt — 28 entries: 8 × 3-char, 11 × 2-char, 9 × 1-char)             │
│                                                                          │
│  Parse:  try prefixLen=3, then 2, then 1  (longest-match wins)           │
│  Format: snprintf(buffer, size, "%s%0*d", prefix, width, address)        │
│                                                                          │
└──────────────────────────────────────────────────────────────────────────┘
                                │
                                ▼
                  Used by: client_lib/plc_client.c
                  (every ASCII register / discrete op)
</pre>

## Supported Device Types

### Bit Devices (6)

| Prefix | Code | Description |
|--------|------|-------------|
| `X` | `0x58` | Input bit | 
| `Y` | `0x59` | Output bit | 
| `M` | `0x4D` | Internal relay | 
| `S` | `0x53` | Step relay | 
| `T` | `0x54` | Timer contact | 
| `C` | `0x43` | Counter contact |

### 16-bit Registers (3)

| Prefix | Code | Description |
|--------|------|-------------|
| `D` | `0x44` | Data register | 
| `R` | `0x52` | General register |
| `F` | `0x46` | File register |

### 16-bit Word Devices (8)

| Prefix | Code | Description | 
|--------|------|-------------|
| `WX` | `0x5758` | Word input | 
| `WY` | `0x5759` | Word output | 
| `WM` | `0x574D` | Word internal | 
| `WS` | `0x5753` | Word step | 
| `WT` | `0x5754` | Word timer | 
| `WC` | `0x5743` | Word counter | 
| `RT` | `0x5254` | Retentive timer |
| `RC` | `0x5243` | Retentive counter |

### 32-bit Registers (3)

| Prefix | Code | Description |
|--------|------|-------------|
| `DD` | `0x4444` | Double data |
| `DR` | `0x4452` | Double register |
| `DF` | `0x4446` | Double file |

### Extended 32-bit Devices (8)

| Prefix | Code | Description |
|--------|------|-------------|
| `DWX` | `0x445758` | Double word input |
| `DWY` | `0x445759` | Double word output |
| `DWM` | `0x44574D` | Double word internal |
| `DWS` | `0x445753` | Double word step |
| `DWT` | `0x445754` | Double word timer | 
| `DWC` | `0x445743` | Double word counter | 
| `DRT` | `0x445254` | Double retentive timer |
| `DRC` | `0x445243` | Double retentive counter |

**Total: 28 device types**

### Address Widths
- `D` + `12` → `"D00012"` (5 digits)
- `X` + `16` → `"X0016"` (4 digits)
- `DD` + `0` → `"DD00000"` (5 digits)
- `DWX` + `0` → `"DWX0000"` (4 digits)

### Prefix Match Order

Parsing tries prefixes in **longest-match-first** order:

1. **3-char**: `DWX`, `DWY`, `DWM`, `DWS`, `DWT`, `DWC`, `DRT`, `DRC`
2. **2-char**: `WX`, `WY`, `WM`, `WS`, `WT`, `WC`, `RT`, `RC`, `DR`, `DD`, `DF`
3. **1-char**: `X`, `Y`, `M`, `S`, `T`, `C`, `R`, `D`, `F`

This ordering is what makes `"DWX0000"` parse as `DWX` rather than as `D` + `WX0000` (which would fail because `WX` is not a digit). Longest-match-first is essential for correctness.

---

## Function Reference

| Function | Description | Link |
|----------|-------------|------|
| `fatek_ascii_parse_address()` | Parse `"D00012"` → `(0x44, 12, false)` | [Details](#fatek_ascii_parse_address) |
| `fatek_ascii_format_address()` | Format `(0x44, 12, false)` → `"D00012"` | [Details](#fatek_ascii_format_address) |
| `fatek_ascii_get_prefix()` | Get the string prefix for a device type | [Details](#fatek_ascii_get_prefix) |
| `fatek_ascii_get_address_width()` | Get the zero-padded digit count for a device type | [Details](#fatek_ascii_get_address_width) |

---

## Detailed Function Documentation - ALL

### `fatek_ascii_parse_address()`

```c
int fatek_ascii_parse_address(const char* asciiAddr, uint32_t* deviceType,
                              uint16_t* address, int* isBit);
```

#### Purpose

- Parses a text address like `"D00012"` or `"DWX0000"`.
- Returns the numeric device-type code, numeric address, and bit-vs-register flag used by the C API.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `asciiAddr` | `const char*` | Text address (case-insensitive prefix) |
| `deviceType` | `uint32_t*` | Output: device code (e.g. `0x44`, `0x445758`) |
| `address` | `uint16_t*` | Output: numeric address |
| `isBit` | `int*` | Output: `1` for bit device, `0` for register |

#### Return Value

- `0` — Success.
- `-1` — Error (unknown prefix, missing or malformed digits, address out of range).

#### Notes

- The prefix is matched **longest-first**, so `"DWX0000"` correctly returns `DWX`, not `D`.
- Addresses are not zero-padded on input — `"D12"`, `"D012"`, and `"D00012"` all parse to the same result.
- The whole string is consumed — trailing non-digit characters cause `-1`.

#### Example

```c
#include "fatek_ascii_address_parser.h"

uint32_t type;
uint16_t addr;
int isBit;

// Parse a 16-bit register
if (fatek_ascii_parse_address("D00012", &type, &addr, &isBit) == 0) {
    // type = 0x44, addr = 12, isBit = 0
}

// Parse a bit device
if (fatek_ascii_parse_address("X0016", &type, &addr, &isBit) == 0) {
    // type = 0x58, addr = 16, isBit = 1
}

// Parse a 32-bit overlay
if (fatek_ascii_parse_address("DWX0000", &type, &addr, &isBit) == 0) {
    // type = 0x445758, addr = 0, isBit = 0
}

// Reject an unknown prefix
if (fatek_ascii_parse_address("Z100", &type, &addr, &isBit) != 0) {
    printf("Invalid address\n");
}
```

#### Related Functions

- [`fatek_ascii_format_address()`](#fatek_ascii_format_address) — Inverse operation
- [`fatek_ascii_get_prefix()`](#fatek_ascii_get_prefix) — Prefix lookup without parsing

---

### `fatek_ascii_format_address()`

```c
int fatek_ascii_format_address(char* buffer, size_t bufferSize,
                               uint32_t deviceType, uint16_t address, int isBit);
```

#### Purpose

- Formats a device type code and numeric address into the zero-padded text form expected by the PLC on the wire.
- Example: `(0x44, 12, 0)` → `"D00012"`.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `buffer` | `char*` | Output buffer. Size depends on device type — 16 is a safe upper bound |
| `bufferSize` | `size_t` | Buffer capacity in bytes |
| `deviceType` | `uint32_t` | Device code (e.g. `0x44`, `0x445758`) |
| `address` | `uint16_t` | Numeric address |
| `isBit` | `int` | `1` for bit devices, `0` for registers |

#### Return Value

- `0` — Success.
- `-1` — Error (unknown device type, buffer too small).

#### Notes

- The padding width comes from the internal `ASCII_DEVICE_MAP` table — 4 digits for bit devices and 32-bit overlays, 5 digits for 16-bit and 32-bit registers. Always use the return code; do not assume a fixed width.
- The `isBit` flag must match the device type. `(0x44, 12, 1)` is a mismatch (D is not a bit device) and will fail.

#### Example

```c
#include "fatek_ascii_address_parser.h"

char buf[16];

fatek_ascii_format_address(buf, sizeof(buf), 0x44, 12, 0);
// buf = "D00012"

fatek_ascii_format_address(buf, sizeof(buf), 0x58, 16, 1);
// buf = "X0016"

fatek_ascii_format_address(buf, sizeof(buf), 0x4444, 0, 0);
// buf = "DD00000"

fatek_ascii_format_address(buf, sizeof(buf), 0x445758, 0, 0);
// buf = "DWX0000"
```

#### Related Functions

- [`fatek_ascii_parse_address()`](#fatek_ascii_parse_address) — Inverse operation
- [`fatek_ascii_get_address_width()`](#fatek_ascii_get_address_width) — Inspect the width alone

---

### `fatek_ascii_get_prefix()`

```c
const char* fatek_ascii_get_prefix(uint32_t deviceType, int isBit);
```

#### Purpose

- Returns the ASCII prefix string for a device type.
- Useful for logging, error messages, and building custom addresses not covered by [`fatek_ascii_format_address()`](#fatek_ascii_format_address).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `deviceType` | `uint32_t` | Device code |
| `isBit` | `int` | `1` for bit devices, `0` for registers |

#### Return Value

- Pointer to a **static, read-only** string (`"D"`, `"DWX"`, etc.). Do not `free`.
- `NULL` if the device type is unknown or the `isBit` flag does not match.

#### Example

```c
const char* p = fatek_ascii_get_prefix(0x44, 0);       // "D"
const char* q = fatek_ascii_get_prefix(0x445758, 0);   // "DWX"
const char* r = fatek_ascii_get_prefix(0x58, 1);       // "X"
const char* s = fatek_ascii_get_prefix(0x58, 0);       // NULL (X is a bit)
```

#### Related Functions

- [`fatek_ascii_get_address_width()`](#fatek_ascii_get_address_width) — Complement
- [`fatek_ascii_format_address()`](#fatek_ascii_format_address) — Full address builder

---

### `fatek_ascii_get_address_width()`

```c
int fatek_ascii_get_address_width(uint32_t deviceType, int isBit);
```

#### Purpose

- Returns the zero-padded decimal-digit count for a device type's address field.
- Callers that build their own addresses (e.g. for logging) can use this to match the SDK's formatting.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `deviceType` | `uint32_t` | Device code |
| `isBit` | `int` | `1` for bit devices, `0` for registers |

#### Return Value

- Width in decimal digits (`4` or `5`).
- `-1` if the device type is unknown or the `isBit` flag does not match.

#### Example

```c
int w = fatek_ascii_get_address_width(0x44, 0);       // 5  → "D00012"
int v = fatek_ascii_get_address_width(0x58, 1);       // 4  → "X0016"
int u = fatek_ascii_get_address_width(0x445758, 0);   // 4  → "DWX0000"
```

#### Related Functions

- [`fatek_ascii_get_prefix()`](#fatek_ascii_get_prefix) — Complement
- [`fatek_ascii_format_address()`](#fatek_ascii_format_address) — Uses this internally

---

## Complete Format Examples

| Device Type | Numeric Address | Text Form |
|-------------|-----------------|-----------|
| `X` | 16 | `X0016` |
| `Y` | 10 | `Y0010` |
| `M` | 100 | `M0100` |
| `S` | 5 | `S0005` |
| `T` | 255 | `T0255` |
| `C` | 100 | `C0100` |
| `D` | 12 | `D00012` |
| `R` | 500 | `R00500` |
| `F` | 200 | `F00200` |
| `WX` | 8 | `WX0008` |
| `WY` | 16 | `WY0016` |
| `WM` | 100 | `WM0100` |
| `WS` | 50 | `WS0050` |
| `WT` | 25 | `WT0025` |
| `WC` | 75 | `WC0075` |
| `RT` | 10 | `RT0010` |
| `RC` | 20 | `RC0020` |
| `DD` | 0 | `DD00000` |
| `DD` | 2047 | `DD02047` |
| `DR` | 4035 | `DR04035` |
| `DF` | 4035 | `DF04035` |
| `DWX` | 0 | `DWX0000` |
| `DWY` | 200 | `DWY0200` |
| `DWM` | 300 | `DWM0300` |
| `DWS` | 400 | `DWS0400` |
| `DWT` | 500 | `DWT0500` |
| `DWC` | 600 | `DWC0600` |
| `DRT` | 100 | `DRT0100` |
| `DRC` | 200 | `DRC0200` |

## Version

**Version:** 1.2.0 | **Last Updated:** 2026-10-28
