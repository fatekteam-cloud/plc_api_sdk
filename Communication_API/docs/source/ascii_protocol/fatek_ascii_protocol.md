# **ASCII Protocol Frame Builder/Parser**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `fatek_ascii_protocol.h` / `fatek_ascii_protocol.c` | **Module:** [`ascii_protocol`](ascii_protocol.md)

## Overview

This module implements the complete FATEK ASCII protocol (used by FBs Series PLCs) — frame construction, response parsing, LRC verification, station-ID formatting, and error-code translation. It covers all 12 command codes (`40` through `53`) used by the M-PLC SDK's ASCII transport path.

The ASCII protocol differs from the binary protocol in three important ways:

1. **Text-based commands** — commands are 2-character uppercase hex strings (`"40"`, `"46"`, `"4E"`, …) rather than single-byte codes.
2. **Text-based addresses** — register addresses are ASCII strings with a zero-padded numeric part (`"D00012"`, `"WX0008"`, `"DD00000"`, …) rather than packed binary device codes plus a 16-bit integer.
3. **LRC instead of CRC** — checksums are computed via a sum modulo 256 (see [`fatek_lrc`](fatek_lrc.md)) and transmitted as two hex characters.

All framing, LRC computation, and response decoding flow through this module; higher-level logic lives in [`plc_client.c`](../client_lib/plc_client.md).

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
> `C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/`

| Example | Description |
|---------|-------------|
| `ascii_basic_read.c` | Read a single register over ASCII, build query + parse response |
| `ascii_basic_write.c` | Write a single register over ASCII |
| `ascii_discrete.c` | Read/write discrete points over ASCII |
| `ascii_loopback.c` | CMD 4E loopback — build query, verify echo, parse response |

## Architecture

<pre>
┌────────────────────────────────────────────────────────────────────────┐
│                        fatek_ascii_protocol.c                          │
├────────────────────────────────────────────────────────────────────────┤
│                                                                        │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │  Station helpers                                                 │  │
│  │    fatek_ascii_format_station()   uint8   → "01".."FE"           │  │
│  │    fatek_ascii_parse_station()    "01".."FE" → uint8             │  │
│  └──────────────────────────────────────────────────────────────────┘  │
│                                                                        │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │  Query builder                                                   │  │
│  │    fatek_ascii_build_query()                                     │  │
│  │       STX + STN(2) + CMD(2) + DATA(n) + LRC(2) + ETX             │  │
│  │      └─ delegates LRC to fatek_lrc_calculate()                   │  │
│  └──────────────────────────────────────────────────────────────────┘  │
│                                                                        │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │  Response parser                                                 │  │
│  │    fatek_ascii_verify_frame()      → LRC + framing check         │  │
│  │    fatek_ascii_parse_response()    → STN, CMD, ERR, DATA         │  │
│  └──────────────────────────────────────────────────────────────────┘  │
│                                                                        │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │  Error translation                                               │  │
│  │    fatek_ascii_error_string()      '0'..'A' → human string       │  │
│  └──────────────────────────────────────────────────────────────────┘  │
│                                                                        │
└────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼
                  Used by: client_lib/plc_client.c
                   (ASCII protocol dispatch path)
                              │
                              ▼
                  Requires: fatek_lrc.c (checksum)
                            fatek_ascii_address_parser.c
                            (text address formatting)
</pre>

## Frame Constants

```c
#define FATEK_ASCII_STX             0x02   // Start of frame
#define FATEK_ASCII_ETX             0x03   // End of frame
#define FATEK_ASCII_MAX_DATA        500    // Maximum DATA field length (chars)
#define FATEK_ASCII_STATION_LEN     2      // STN is always 2 hex chars
#define FATEK_ASCII_CMD_LEN         2      // CMD is always 2 hex chars
#define FATEK_ASCII_LRC_LEN         2      // LRC is always 2 hex chars
#define FATEK_ASCII_MIN_FRAME_LEN   7      // STX + STN(2) + CMD(2) + ERR(1) + LRC(2) + ETX
#define FATEK_ASCII_STATION_MAX     254    // 0xFE — 0xFF reserved
```

## Command Codes

Command codes are passed as ASCII strings.

```c
#define FATEK_ASCII_CMD_SYSTEM_STATUS   "40"   // Read PLC system status
#define FATEK_ASCII_CMD_RUN_STOP        "41"   // Control RUN/STOP
#define FATEK_ASCII_CMD_SINGLE_DISCRETE "42"   // Single discrete point control
#define FATEK_ASCII_CMD_READ_ENABLE     "43"   // Read enable/disable status
#define FATEK_ASCII_CMD_READ_DISCRETE   "44"   // Read multiple discrete points
#define FATEK_ASCII_CMD_WRITE_DISCRETE  "45"   // Write multiple discrete points
#define FATEK_ASCII_CMD_READ_REGISTER   "46"   // Read register values
#define FATEK_ASCII_CMD_WRITE_REGISTER  "47"   // Write register values
#define FATEK_ASCII_CMD_RANDOM_READ     "48"   // Mixed random read
#define FATEK_ASCII_CMD_RANDOM_WRITE    "49"   // Mixed random write
#define FATEK_ASCII_CMD_LOOPBACK        "4E"   // Communication loopback test
#define FATEK_ASCII_CMD_DETAIL_STATUS   "53"   // Read detailed PLC status
```

## Error Codes

The ASCII protocol returns errors as a **single character** in the ERR field — not a byte value. The mapping is:

```c
#define FATEK_ASCII_ERR_NO_ERROR        '0'    // Operation successful
#define FATEK_ASCII_ERR_ILLEGAL_VALUE   '2'    // Value out of range
#define FATEK_ASCII_ERR_ILLEGAL_FORMAT  '4'    // Illegal format / command cannot be executed
#define FATEK_ASCII_ERR_CHECKSUM_ERROR  '5'    // Ladder checksum error
#define FATEK_ASCII_ERR_ID_MISMATCH     '6'    // PLC ID mismatch
#define FATEK_ASCII_ERR_SYNTAX_ERROR    '7'    // Ladder syntax error
#define FATEK_ASCII_ERR_FUNC_NOT_SUPP   '9'    // Function not supported
#define FATEK_ASCII_ERR_ILLEGAL_ADDR    'A'    // Address out of bounds
```

See [`fatek_ascii_error_string()`](#fatek_ascii_error_string) for the human-readable translation of each code.

## Frame Structure

### Query Frame (Master → PLC)

| Position | Field | Length | Value / Notes |
|----------|-------|--------|---------------|
| `0` | STX | 1 | `0x02` |
| `1..2` | STN | 2 | Two uppercase hex digits (e.g. `"01"`) |
| `3..4` | CMD | 2 | Command code as 2 hex chars (e.g. `"40"`) |
| `5..N-4` | DATA | n | Command-specific ASCII payload (may be empty) |
| `N-3..N-2` | LRC | 2 | Two uppercase hex digits |
| `N-1` | ETX | 1 | `0x03` |

### Response Frame (PLC → Master)

| Position | Field | Length | Value / Notes |
|----------|-------|--------|---------------|
| `0` | STX | 1 | `0x02` |
| `1..2` | STN | 2 | Echoed station ID |
| `3..4` | CMD | 2 | Echoed command code |
| `5` | ERR | 1 | `'0'` on success, else error char |
| `6..N-4` | DATA | n | Command-specific ASCII payload |
| `N-3..N-2` | LRC | 2 | Two uppercase hex digits |
| `N-1` | ETX | 1 | `0x03` |

> ⚠️ **Warning**: The ERR field only exists in **responses**, not in queries. The minimum response frame is 7 bytes (`STX STN(2) CMD(2) ERR(1) LRC(2) ETX`); the minimum query frame is 6 bytes (`STX STN(2) CMD(2) LRC(2) ETX`) for a command with no DATA.

## Function Reference

| Function | Description | Link |
|----------|-------------|------|
| `fatek_ascii_build_query()` | Build a complete query frame | [Details](#fatek_ascii_build_query) |
| `fatek_ascii_parse_response()` | Parse a PLC response frame | [Details](#fatek_ascii_parse_response) |
| `fatek_ascii_verify_frame()` | Verify a frame's LRC and delimiters | [Details](#fatek_ascii_verify_frame) |
| `fatek_ascii_error_string()` | Translate an error char to a string | [Details](#fatek_ascii_error_string) |
| `fatek_ascii_format_station()` | Format a `uint8` station ID as `"01".."FE"` | [Details](#fatek_ascii_format_station) |
| `fatek_ascii_parse_station()` | Parse `"01".."FE"` into a `uint8` | [Details](#fatek_ascii_parse_station) |

---

## Detailed Function Documentation - ALL

### `fatek_ascii_build_query()`

```c
int fatek_ascii_build_query(uint8_t stationId, const char* command,
                            const char* data, uint8_t** outFrame, size_t* outLen);
```

#### Purpose

- Constructs a complete ASCII query frame ready to send to the PLC.
- Assembles `STX + STN + CMD + DATA`, computes the LRC over `[STX .. last data byte]`, appends the LRC and ETX.
- Returns the frame in a caller-owned heap buffer.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `stationId` | `uint8_t` | PLC station ID. Must be 1–254 (`0xFF` reserved) |
| `command` | `const char*` | Two uppercase hex chars as a string: `"40"`, `"46"`, `"4E"`, … Must be exactly 2 characters, both hex digits |
| `data` | `const char*` | Command payload as ASCII text. May be `NULL` for commands with no payload. Max 500 chars |
| `outFrame` | `uint8_t**` | Output: receives the allocated frame buffer |
| `outLen` | `size_t*` | Output: receives the frame length in bytes |

#### Return Value

- `0` — Success. `*outFrame` is a `malloc`-allocated buffer, `*outLen` is its length. The caller must `free(*outFrame)`.
- `-1` — Error (bad station ID, bad command string, payload too long, allocation failed).

#### Notes

- The command string is **not** case-normalized. Pass `"4E"` not `"4e"`. (The FATEK PLC accepts either case, but this SDK's test suite uses uppercase.)
- The LRC calculation **includes the STX byte** — see [`fatek_lrc`](fatek_lrc.md) for the summation rule.
- Empty payload (for CMD 40H, 41H, 43H with station only) is valid: pass `data = NULL` or `data = ""`.

#### Example

```c
#include "fatek_ascii_protocol.h"

// Build a CMD 40H (system status) query for station 1
uint8_t* frame = NULL;
size_t len = 0;
if (fatek_ascii_build_query(1, "40", NULL, &frame, &len) == 0) {
    // frame = { 0x02, '0','1', '4','0', 'C','7', 0x03 }
    // len = 8
    send(frame, len);
    free(frame);
}

// Build a CMD 46H read of register R12 (NUM = 03)
if (fatek_ascii_build_query(1, "46", "03R00012", &frame, &len) == 0) {
    // frame = { 0x02, '0','1', '4','6', '0','3','R','0','0','0','1','2', '7','5', 0x03 }
    // len = 16
    send(frame, len);
    free(frame);
}
```

#### Related Functions

- [`fatek_ascii_parse_response()`](#fatek_ascii_parse_response) — Decode the PLC's answer
- [`fatek_lrc_calculate()`](fatek_lrc.md#fatek_lrc_calculate) — LRC primitive
- [`fatek_ascii_format_station()`](#fatek_ascii_format_station) — Station formatting helper

---

### `fatek_ascii_parse_response()`

```c
int fatek_ascii_parse_response(const uint8_t* frame, size_t frameLen,
                               uint8_t* stationId, char* command,
                               char* error, char** outData, size_t* outDataLen);
```

#### Purpose

- Decodes a complete ASCII response frame from the PLC.
- Verifies the LRC and extracts the STN, CMD, ERR, and DATA fields.
- Returns the DATA payload as a null-terminated string in a caller-owned heap buffer.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `frame` | `const uint8_t*` | Received frame (complete, including STX and ETX) |
| `frameLen` | `size_t` | Total frame length |
| `stationId` | `uint8_t*` | Output: parsed station ID. May be `NULL` if caller doesn't need it |
| `command` | `char*` | Output: 2-character command + null terminator (buffer must be ≥ 3 bytes). May be `NULL` |
| `error` | `char*` | Output: error character (`'0'` on success). May be `NULL` |
| `outData` | `char**` | Output: `malloc`-allocated, null-terminated DATA payload. Caller must `free()`. Set to `NULL` if the frame has no payload |
| `outDataLen` | `size_t*` | Output: length of DATA in characters (excluding the null terminator). May be `NULL` |

#### Return Value

- `0` — Success. The output parameters have been populated.
- `-1` — Error (`NULL` frame, too short, bad LRC, non-hex station ID).

#### Notes

- On success, `*outData` is `NULL` when the frame has no DATA field, and non-`NULL` otherwise. Always check before `free()`.
- On error, the function sets `*outData = NULL` and `*outDataLen = 0` before returning — so it is safe to unconditionally `free` `*outData` after any return value.
- The error character is **not** translated — use [`fatek_ascii_error_string()`](#fatek_ascii_error_string) for a human-readable description.

#### Example

```c
#include "fatek_ascii_protocol.h"

// A CMD 40H response from station 1 with ERR='0' and DATA="290000" (RUNNING, no alarms)
uint8_t response[] = {
    0x02, 0x30, 0x31, 0x34, 0x30,
    0x30, 0x32, 0x39, 0x30, 0x30, 0x30, 0x30,
    0x32, 0x32, 0x03
};

uint8_t stn = 0;
char cmd[3] = {0};
char err = '?';
char* data = NULL;
size_t dataLen = 0;

if (fatek_ascii_parse_response(response, sizeof(response),
                                &stn, cmd, &err, &data, &dataLen) == 0) {
    printf("Station: %u\n", stn);          // 1
    printf("Command: %s\n", cmd);          // "40"
    printf("Error: %c\n", err);            // '0'
    printf("Data: %.*s\n", (int)dataLen, data);  // "290000"

    if (data) free(data);
}
```

#### Related Functions

- [`fatek_ascii_verify_frame()`](#fatek_ascii_verify_frame) — LRC-only check, no field extraction
- [`fatek_ascii_error_string()`](#fatek_ascii_error_string) — Error char → human string
- [`fatek_ascii_build_query()`](#fatek_ascii_build_query) — Build queries

---

### `fatek_ascii_verify_frame()`

```c
int fatek_ascii_verify_frame(const uint8_t* frame, size_t frameLen);
```

#### Purpose

- Lightweight frame check that validates only the STX / ETX delimiters and the LRC.
- Does not parse any fields.
- Useful as a fast pre-check before calling the full parser, or as a filter in test harnesses.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `frame` | `const uint8_t*` | Frame bytes (complete) |
| `frameLen` | `size_t` | Frame length in bytes |

#### Return Value

- `1` — Frame has valid STX, valid ETX, and a matching LRC.
- `0` — Frame is missing STX or ETX, or the LRC does not match.
- `-1` — Invalid arguments (`NULL` frame, or `frameLen` < 7).

#### Notes

- The `frameLen < 7` check reflects the minimum response frame size. Query frames without an ERR field can be 6 bytes — those are correctly rejected by this function; use [`fatek_lrc_verify()`](fatek_lrc.md#fatek_lrc_verify) for LRC-only checks on 6-byte frames.

#### Example

```c
#include "fatek_ascii_protocol.h"

uint8_t rx[2048];
size_t rxLen = receive(rx, sizeof(rx));

if (fatek_ascii_verify_frame(rx, rxLen) != 1) {
    printf("Frame rejected — will not parse\n");
    return -1;
}
// Frame is safe to parse
```

#### Related Functions

- [`fatek_lrc_verify()`](fatek_lrc.md#fatek_lrc_verify) — LRC-only, allows shorter frames
- [`fatek_ascii_parse_response()`](#fatek_ascii_parse_response) — Full parser

---

### `fatek_ascii_error_string()`

```c
const char* fatek_ascii_error_string(char errorCode);
```

#### Purpose

- Converts a single-character ASCII error code from a PLC response into a human-readable string.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `errorCode` | `char` | Error character from the response's ERR field |

#### Return Value

- A pointer to a **static, read-only** string. Do not `free`.
- For unknown codes: `"Unknown error"`.

#### Notes

- The string is documentation-grade — not the same as the `fatek_error_string()` used by the binary protocol. The binary protocol returns numeric-byte error codes; the ASCII protocol returns characters.
- `plc_client.c` internally translates these character codes into the numeric-binary error codes before storing them in `lastError`, so callers using the C API will see consistent numeric error values regardless of protocol. See [`plc_client.md`](../client_lib/plc_client.md).

#### Error Character Mapping

| Char | String |
|------|--------|
| `'0'` | `"No error"` |
| `'2'` | `"Illegal value"` |
| `'4'` | `"Illegal format or command cannot be executed"` |
| `'5'` | `"Cannot run (Ladder checksum error)"` |
| `'6'` | `"Cannot run (PLC ID mismatch)"` |
| `'7'` | `"Cannot run (Syntax error)"` |
| `'9'` | `"Cannot run (Function not supported)"` |
| `'A'` / `'a'` | `"Illegal address"` |
| other | `"Unknown error"` |

#### Example

```c
#include "fatek_ascii_protocol.h"

char err = 'A';
printf("Error: %s\n", fatek_ascii_error_string(err));
// Output: "Error: Illegal address"
```

#### Related Functions

- [`fatek_ascii_parse_response()`](#fatek_ascii_parse_response) — Extracts the raw error char
- [`plc_client_get_last_error_string()`](../client_lib/plc_client.md#plc_client_get_last_error_string) — Higher-level accessor (returns binary-style message)

---

### `fatek_ascii_format_station()`

```c
int fatek_ascii_format_station(uint8_t stationId, char* buffer);
```

#### Purpose

- Formats a numeric station ID (1–254) into the two-character uppercase hex string used in ASCII frames.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `stationId` | `uint8_t` | Station ID (1–254). `0` and `>254` are rejected |
| `buffer` | `char*` | Output buffer. Must be at least 3 bytes |

#### Return Value

- `0` — Success. `buffer` contains 2 hex chars + null.
- `-1` — Error (`NULL` buffer, or station ID out of range).

#### Example

```c
char buf[3];
fatek_ascii_format_station(1, buf);    // buf = "01"
fatek_ascii_format_station(254, buf);  // buf = "FE"
fatek_ascii_format_station(0, buf);    // returns -1
```

#### Related Functions

- [`fatek_ascii_parse_station()`](#fatek_ascii_parse_station) — Inverse operation

---

### `fatek_ascii_parse_station()`

```c
int fatek_ascii_parse_station(const char* buffer, uint8_t* stationId);
```

#### Purpose

- Parses the two-character hex station field from a frame into a numeric station ID.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `buffer` | `const char*` | Two hex chars. Must be exactly 2 characters |
| `stationId` | `uint8_t*` | Output: numeric station ID |

#### Return Value

- `0` — Success.
- `-1` — Error (`NULL` args, wrong length, non-hex char, or ID `0`).

#### Example

```c
uint8_t sid;
fatek_ascii_parse_station("01", &sid);  // sid = 1
fatek_ascii_parse_station("FE", &sid);  // sid = 254
fatek_ascii_parse_station("00", &sid);  // returns -1
```

#### Related Functions

- [`fatek_ascii_format_station()`](#fatek_ascii_format_station) — Inverse operation

---

## Wire Examples

### CMD 40H — Read System Status

**Query (station 01):**

```text
02 30 31 34 30 43 37 03
```

| Bytes | Field | Value |
|-------|-------|-------|
| `02` | STX | — |
| `30 31` | STN | `"01"` |
| `34 30` | CMD | `"40"` |
| `43 37` | LRC | `"C7"` |
| `03` | ETX | — |

**Response (RUNNING, no alarms, ERR='0'):**

```text
02 30 31 34 30 30 32 39 30 30 30 30 32 32 03
```

| Bytes | Field | Value |
|-------|-------|-------|
| `02` | STX | — |
| `30 31` | STN | `"01"` |
| `34 30` | CMD | `"40"` |
| `30` | ERR | `'0'` |
| `32 39 30 30 30 30` | DATA | `"290000"` |
| `32 32` | LRC | `"22"` |
| `03` | ETX | — |

### CMD 46H — Read Registers

**Query for R12, NUM=03 (station 01):**

```text
02 30 31 34 36 30 33 52 30 30 30 31 32 37 35 03
```

| Bytes | Field | Value |
|-------|-------|-------|
| `02` | STX | — |
| `30 31` | STN | `"01"` |
| `34 36` | CMD | `"46"` |
| `30 33` | NUM | `"03"` |
| `52 30 30 30 31 32` | Address | `"R00012"` |
| `37 35` | LRC | `"75"` |
| `03` | ETX | — |

### CMD 4E — Loopback

**Query with "ABCDEFG" (station 01):**

```text
02 30 31 34 45 41 42 43 44 45 46 47 42 38 03
```

| Bytes | Field | Value |
|-------|-------|-------|
| `02` | STX | — |
| `30 31` | STN | `"01"` |
| `34 45` | CMD | `"4E"` |
| `41 42 43 44 45 46 47` | Loopback data | `"ABCDEFG"` |
| `42 38` | LRC | `"B8"` |
| `03` | ETX | — |

The response echoes the same DATA with ERR=`'0'`.

## Version

**Version:** 1.2.0 | **Last Updated:** 2026-10-28