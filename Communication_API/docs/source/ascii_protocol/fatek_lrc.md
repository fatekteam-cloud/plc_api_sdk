# **LRC Checksum Calculation**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `fatek_lrc.h` / `fatek_lrc.c` | **Module:** [`ascii_protocol`](ascii_protocol.md)

## Overview

The FATEK ASCII protocol (FBs Series) uses a simple **Longitudinal Redundancy Check (LRC)** — an 8-bit sum of every byte in the frame body — for frame integrity verification. Unlike the binary protocol's CRC16-Modbus, the ASCII LRC is computed over the raw frame bytes (from STX through the last data byte) and is transmitted as a **2-character uppercase hex string** placed just before the ETX terminator.

This module provides the LRC calculation, string formatting, and frame verification used by every ASCII query and response.

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
> `C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/`

| Example | Description |
|---------|-------------|
| `ascii_basic_read.c` | Read via ASCII protocol (LRC verified per response) |
| `ascii_basic_write.c` | Write via ASCII protocol (LRC embedded in query) |
| `ascii_loopback.c` | Loopback test — response LRC validated |
| `ascii_discrete.c` | Discrete I/O with LRC-protected frames |

## Architecture

<pre>
┌─────────────────────────────────────────────────────────────────────────┐
│                           fatek_lrc.c                                   │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│  ┌───────────────────────────────────────────────────────────────────┐  │
│  │  fatek_lrc_calculate_raw()                                        │  │
│  │      uint8_t sum = 0;                                             │  │
│  │      for each byte: sum = (sum + byte) & 0xFF;                    │  │
│  │      return sum;                                                  │  │
│  └───────────────────────────────────────────────────────────────────┘  │
│                                   │                                     │
│                                   ▼                                     │
│  ┌───────────────────────────────────────────────────────────────────┐  │
│  │  fatek_lrc_calculate()  →  sprintf(out, "%02X", sum)              │  │
│  │      (uppercase hex string)                                       │  │
│  └───────────────────────────────────────────────────────────────────┘  │
│                                   │                                     │
│                                   ▼                                     │
│  ┌───────────────────────────────────────────────────────────────────┐  │
│  │  fatek_lrc_verify()                                               │  │
│  │      1. Check frame[0]   == 0x02 (STX)                            │  │
│  │      2. Check frame[N-1] == 0x03 (ETX)                            │  │
│  │      3. Parse 2 hex chars at frame[N-3], frame[N-2]               │  │
│  │      4. Recompute over bytes [0 .. N-4]  ← INCLUDES STX           │  │
│  │      5. Compare                                                   │  │
│  └───────────────────────────────────────────────────────────────────┘  │
│                                                                         │
└─────────────────────────────────────────────────────────────────────────┘
                                   │
                                   ▼
                  Used by: fatek_ascii_protocol.c
                  (build query, verify response)
</pre>

## LRC Algorithm

The FATEK ASCII LRC is the **8-bit arithmetic sum** of every byte in the frame **starting with STX** and **ending with the last data byte** (LRC and ETX excluded). The result is transmitted as **two uppercase hex characters**.

```text
LRC = (STX + STN_hi + STN_lo + CMD_hi + CMD_lo + DATA[0] + ... + DATA[n-1]) & 0xFF
```

### Important Properties

| Property | Value |
|----------|-------|
| Initial value | `0x00` |
| Summation | Simple 8-bit addition (modulo 256) |
| **STX included** | Yes — `frame[0]` counts toward the sum |
| **ETX excluded** | Yes — terminator is after the LRC |
| **LRC bytes excluded** | Yes — they are the transmitted checksum |
| Transmission format | Two uppercase hex digits, e.g. `C7`, `A5`, `0F` |
| Byte order | High nibble first, then low nibble (natural hex string) |

> ⚠️ **Warning**: Including the STX byte in the checksum is a documented FATEK quirk. Many LRC implementations elsewhere exclude the start-of-frame marker — this one does not. The [known-vector tests](#known-lrc-vectors) below pin this down.

## Function Reference

| Function | Description | Link |
|----------|-------------|------|
| `fatek_lrc_calculate()` | Calculate LRC and format as 2-char uppercase hex string | [Details](#fatek_lrc_calculate) |
| `fatek_lrc_calculate_raw()` | Calculate raw 8-bit LRC sum (no formatting) | [Details](#fatek_lrc_calculate_raw) |
| `fatek_lrc_verify()` | Verify the LRC embedded in a complete ASCII frame | [Details](#fatek_lrc_verify) |

---

## Detailed Function Documentation - ALL

### `fatek_lrc_calculate_raw()`

```c
uint8_t fatek_lrc_calculate_raw(const uint8_t* data, size_t len);
```

#### Purpose

- Computes the raw 8-bit LRC checksum over an arbitrary byte buffer.
- No formatting, no STX/ETX awareness — pure summation.
- Use this when you already have a byte array whose boundaries you control and just want the numeric checksum value.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `data` | `const uint8_t*` | Pointer to input bytes. Must not be `NULL` |
| `len` | `size_t` | Number of bytes to sum. Must be > 0 |

#### Return Value

- `uint8_t` — 8-bit LRC value (`0x00`–`0xFF`).
- Returns `0` if `data` is `NULL` or `len` is `0`.

#### Notes

- Every byte in the buffer contributes — there is no STX / ETX awareness in this function. The caller is responsible for supplying the correct byte range (typically `[STX .. last data byte]`).
- This is the primitive that [`fatek_lrc_calculate()`](#fatek_lrc_calculate) wraps.

#### Example

```c
#include "fatek_lrc.h"

// Query for CMD 40H (system status) at station 01:
//   body = STX STN CMD = 02 30 31 34 30
uint8_t body[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };
uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
// lrc = 0xC7

// Query for CMD 41H (RUN) at station 01:
//   body = 02 30 31 34 31 31
uint8_t runBody[] = { 0x02, 0x30, 0x31, 0x34, 0x31, 0x31 };
uint8_t runLrc = fatek_lrc_calculate_raw(runBody, sizeof(runBody));
// runLrc = 0xF9
```

#### Related Functions

- [`fatek_lrc_calculate()`](#fatek_lrc_calculate) — Same computation, formats as hex string
- [`fatek_lrc_verify()`](#fatek_lrc_verify) — Frame-level verification using this primitive

---

### `fatek_lrc_calculate()`

```c
int fatek_lrc_calculate(const uint8_t* data, size_t len, char* outLrc);
```

#### Purpose

- Computes the LRC over a byte buffer.
- Writes it to the caller-supplied `outLrc` buffer as two uppercase hexadecimal ASCII characters followed by a null terminator.
- This is the form the LRC takes on the wire.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `data` | `const uint8_t*` | Pointer to input bytes. Must not be `NULL` |
| `len` | `size_t` | Number of bytes to sum |
| `outLrc` | `char*` | Output buffer. Must be at least 3 bytes (2 hex + null) |

#### Return Value

- `0` — Success. `outLrc` contains the 2-character uppercase hex string.
- `-1` — Error (`NULL` pointer passed).

#### Notes

- The output format is always `%02X` — uppercase, zero-padded to two digits. Examples: `"00"`, `"0F"`, `"C7"`, `"FF"`.
- The caller owns `outLrc`; the function does not allocate.

#### Example

```c
#include "fatek_lrc.h"

uint8_t data[] = { 0x02, 0x30, 0x31, 0x34, 0x30 };

char lrc[3];
if (fatek_lrc_calculate(data, sizeof(data), lrc) == 0) {
    printf("LRC = %s\n", lrc);   // Output: "LRC = C7"
}
```

#### Related Functions

- [`fatek_lrc_calculate_raw()`](#fatek_lrc_calculate_raw) — Raw numeric value, no formatting
- [`fatek_ascii_build_query()`](fatek_ascii_protocol.md#fatek_ascii_build_query) — Calls this function internally when building a frame

---

### `fatek_lrc_verify()`

```c
int fatek_lrc_verify(const uint8_t* frame, size_t frameLen);
```

#### Purpose

- Validates the LRC embedded in a complete ASCII frame received from the PLC.
- Checks the STX and ETX delimiters.
- Extracts the two LRC hex characters immediately before ETX, recomputes the checksum over `[STX .. last data byte]`, and compares the two.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `frame` | `const uint8_t*` | Complete ASCII frame including STX and ETX |
| `frameLen` | `size_t` | Total frame length in bytes (must be >= 5) |

#### Return Value

- `1` — LRC is valid, STX and ETX are present, frame is well-formed.
- `0` — LRC mismatch, or STX/ETX missing.
- `-1` — Invalid arguments (`NULL` frame, or `frameLen` < 5).

#### Notes

- The function does **not** check the STN, CMD, or ERR fields — it only verifies frame integrity. Use [`fatek_ascii_parse_response()`](fatek_ascii_protocol.md#fatek_ascii_parse_response) for full response decoding.
- The two LRC characters must both be hex digits (`0-9`, `A-F`, `a-f`). If either is not, `0` is returned.
- Minimum valid frame: STX(1) + 1 byte + LRC(2) + ETX(1) = 5 bytes.

#### Example

```c
#include "fatek_lrc.h"

// A valid CMD 40H response (LRC = 22):
uint8_t goodFrame[] = {
    0x02, 0x30, 0x31, 0x34, 0x30,
    0x30, 0x32, 0x39, 0x30, 0x30, 0x30, 0x30,
    0x32, 0x32, 0x03
};
if (fatek_lrc_verify(goodFrame, sizeof(goodFrame)) == 1) {
    printf("Frame OK\n");
}

// A corrupted frame (LRC bytes changed to FF):
uint8_t badFrame[] = {
    0x02, 0x30, 0x31, 0x34, 0x30, 0xFF, 0xFF, 0x03
};
if (fatek_lrc_verify(badFrame, sizeof(badFrame)) == 0) {
    printf("Frame rejected: LRC mismatch\n");
}
```

#### Related Functions

- [`fatek_lrc_calculate_raw()`](#fatek_lrc_calculate_raw) — The checksum primitive used internally
- [`fatek_ascii_verify_frame()`](fatek_ascii_protocol.md#fatek_ascii_verify_frame) — Higher-level wrapper that also checks STX/ETX framing
- [`fatek_ascii_parse_response()`](fatek_ascii_protocol.md#fatek_ascii_parse_response) — Full response decoder that calls this

---

## Known LRC Vectors

These reference vectors are validated by `test_ascii_lrc` and `test_ascii_known_vectors` in the test suite. They pin down the exact STX-inclusive summation rule.

| Frame body (hex) | Meaning | Expected LRC |
|------------------|---------|--------------|
| `02 30 31 34 30` | CMD 40H query, station 01 | `C7` |
| `02 30 31 34 31 31` | CMD 41H RUN query, station 01 | `F9` |
| `02 30 31 34 45 41 42 43 44 45 46 47` | CMD 4E loopback "ABCDEFG" | `B8` |
| `02 30 31 34 36 30 33 52 30 30 30 31 32` | CMD 46H read R12 | `75` |

Complete frames with LRC appended (before ETX):

| Full frame (hex) | Meaning |
|------------------|---------|
| `02 30 31 34 30 43 37 03` | Valid CMD 40H query for station 01 |
| `02 30 31 34 30 30 32 39 30 30 30 30 32 32 03` | Valid CMD 40H response (RUN, no alarms) |

## Version

**Version:** 1.2.0 | **Last Updated:** 2026-10-28