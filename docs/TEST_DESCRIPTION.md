# 5. M-PLC SDK Test Suite Documentation
[![Version](https://img.shields.io/badge/version-1.1.0-blue)]()

## Overview

This document describes all tests in the M-PLC SDK, their purposes, and actual test results.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

## Test Summary

### Binary Protocol Tests

| # | Test | Component | Purpose | Status |
|---|------|-----------|---------|--------|
| 1 | test_crc | Packet Maker | Validate CRC16-Modbus | ✅ Passed |
| 2 | test_protocol | Packet Maker | Validate frame builder/parser | ✅ Passed |
| 3 | test_discrete | Client Lib | Validate discrete operations (CMD 44H/45H) | ✅ Passed |
| 4 | test_random | Client Lib | Validate random mixed access (CMD 48H/49H) | ✅ Passed |
| 5 | test_control | Client Lib | Validate PLC control commands (40H/41H/42H) | ✅ Passed |
| 6 | test_enable_loopback | Client Lib | Validate enable status (43H) & loopback (4EH) | ✅ Passed |
| 7 | test_address_parser | Packet Maker | Validate address parsing | ✅ Passed |
| 8 | test_data_types | Packet Maker | Validate data type conversion | ✅ Passed |
| 9 | test_multi_thread | Client Lib | Validate thread safety | ✅ Passed |

### ASCII Protocol Tests

| # | Test | Component | Purpose | Status |
|---|------|-----------|---------|--------|
| 10 | test_ascii_lrc | ASCII Protocol | Validate LRC checksum (STX-inclusive) | ✅ Passed |
| 11 | test_ascii_address_parser | ASCII Protocol | Validate text address ↔ numeric device parse | ✅ Passed |
| 12 | test_ascii_protocol | ASCII Protocol | Validate frame builder/parser (all 12 commands) | ✅ Passed |
| 13 | test_ascii_known_vectors | ASCII Protocol | Bit-exact reference frames against Appendix 1 | ✅ Passed |

## Test Execution

Each protocol mode has its own `ctest` invocation:

```powershell
# Binary unit tests
cd build-binary; ctest -C Release; cd ..

# ASCII unit tests
cd build-ascii; ctest -C Release; cd ..

# Combined unit tests (runs all 13)
cd build-combined; ctest -C Release; cd ..
```

To run a specific test in a build directory:

```powershell
cd build-binary
ctest -C Release -R test_crc
ctest -C Release -R test_protocol
# ... etc.

cd ..\build-ascii
ctest -C Release -R test_ascii_lrc
ctest -C Release -R test_ascii_address_parser
# ... etc.
```

---

## Binary Protocol Tests

## Test 1: CRC Test (`test_crc`)
### Purpose
Validate CRC16-Modbus calculation against official Fatek examples.

### Test Input
```sh 
    Test data: 00 02 01 40 (Length + Payload for CMD 40H)
```
### Expected Output
- CRC calculated correctly for protocol
- Byte order handled properly in frame building

### Verification
- Calculates CRC using `fatek_calculate_crc()`
- Compares with expected value `0xA184`
- Validates byte order (high byte first for protocol)

### Actual Output
```sh
    === CRC16-Modbus Test ===
    Test data: 00 02 01 40
    Calculated CRC: A184
    ✅ CRC test PASSED!
```
---
## Test 2: Protocol Frame Test (`test_protocol`)

### Purpose
Validate frame builder and parser functionality.

### Test Input
- Command: CMD 40H (System Status)
- Station ID: 0x01

### Expected Frame Structure
```sh
    [51][10][00][02][01][40][84][A1][55][AA]
    │ │ │ │ │ │ │ │ │ │
    │ │ │ │ │ │ │ │ │ └─ Terminator Low (AA)
    │ │ │ │ │ │ │ │ └───── Terminator High (55)
    │ │ │ │ │ │ │ └───────── CRC Low (A1)
    │ │ │ │ │ │ └───────────── CRC High (84)
    │ │ │ │ │ └───────────────── Command (40)
    │ │ │ │ └───────────────────── Station ID (01)
    │ │ │ └───────────────────────── Length Low (02)
    │ │ └───────────────────────────── Length High (00)
    │ └───────────────────────────────── Protocol ID (10)
    └───────────────────────────────────── Query Header (51)
```
### Actual Output
```sh
    === Protocol Frame Test ===
    Frame length: 10 bytes
    Frame data: 51 10 00 02 01 40 84 A1 55 AA

    Frame breakdown:
    Header: 51 (should be 51)
    ID: 10 (should be 10)
    Length: 0002 (payload length)
    STN: 01 (station 1)
    CMD: 40 (system status)

    ✅ Protocol test PASSED!
```
---
## Test 3: Discrete Operations Test (`test_discrete`)

### Purpose
Validate CMD 44H (Read Discrete) and CMD 45H (Write Discrete).

### Test Case 1: Build Read Discrete Frame
- Read 8 points from X0
- Command: CMD 44H
- Payload: `[0x08, 0x58, 0x00, 0x00]` (Count=8, Device=X, Address=0)

### Test Case 2: Build Write Discrete Frame
- Write pattern to Y0-Y7
- Command: CMD 45H
- Payload: `[0x08, 0x59, 0x00, 0x00, 1,0,1,0,1,0,1,0]`

### Actual Output
```sh
    === Discrete Operations Test ===
    Device Type Codes:
    X (Input) : 0x58
    Y (Output) : 0x59
    M (Internal) : 0x4D
    S (Step) : 0x53
    T (Timer) : 0x54
    C (Counter) : 0x43

    Test 1: Build Read Discrete Frame (CMD 44H)
    Read 8 X points frame:
    51 10 00 06 01 44 08 58 00 00 54 66 55 AA

    Test 2: Build Write Discrete Frame (CMD 45H)
    Write pattern to Y0-Y7 frame:
    51 10 00 0E 01 45 08 59 00 00 01 00 01 00 01 00 01 00 CC C3 55 AA

    ✅ Discrete operations tests passed!
```
---
## Test 4: Random Mixed Access Test (`test_random`)

### Purpose
Validate CMD 48H (Random Read) and CMD 49H (Random Write).

### Test Case 1: Random Read
Items to read:
1. D100 (16-bit register)
2. M50 (bit)
3. DD200 (32-bit register)
4. Y10 (bit)

### Test Case 2: Random Write
Items to write:
1. D100 = 12345
2. M50 = ON
3. DD200 = 123456
4. Y10 = OFF

### Actual Output
```sh
    === Random Mixed Access Test ===

    Test 1: Build Random Read Frame
    Random Read Frame (4 items):
    51 10 00 0F 01 48 44 00 64 4D 00 32 44 44 00 C8 59 00 0A D3 6E 55 AA

    Test 2: Build Random Write Frame
    Random Write Frame (4 items):
    51 10 00 17 01 49 44 00 64 30 39 4D 00 32 01 44 44 00 C8 00 01 E2 40 59 00 0A 00 05 D7 55 AA

    ✅ Random mixed access tests passed!
```
---
## Test 5: PLC Control Test (`test_control`)

### Purpose
Validate CMD 40H (System Status), CMD 41H (RUN/STOP), CMD 42H (Single Discrete).

### Test Cases
1. Build system status query frame (CMD 40H)
2. Build RUN command frame (CMD 41H with CTRL=01)
3. Build STOP command frame (CMD 41H with CTRL=00)
4. Build SET Y10 command frame (CMD 42H with action=03)
5. Parse mock system status response

### Actual Output
```sh
    === PLC Control Commands Test ===
    Test 1: Build System Status Query (CMD 40H)
    System Status Query Frame:
    51 10 00 02 01 40 A1 84 55 AA

    Test 2: Build RUN/STOP Command (CMD 41H)
    RUN Command Frame:
    51 10 00 03 01 41 01 84 14 55 AA
    STOP Command Frame:
    51 10 00 03 01 41 00 45 D4 55 AA

    Test 3: Build Single Discrete Control (CMD 42H)
    SET Y10 Command Frame:
    51 10 00 06 01 42 03 59 00 0A 0F 85 55 AA
    RESET Y10 Command Frame:
    51 10 00 06 01 42 04 59 00 0A 0E F1 55 AA

    Test 4: Simulate System Status Parse
    Parsed System Status: 0x29
    RUN: YES
    Battery Low: NO
    Checksum Err: NO
    SD Card: YES
    WDT Timeout: NO
    ID Set: YES
    Emergency Stop: NO

    ✅ PLC control commands tests passed!
```

---
## Test 6: Enable Status & Loopback Test (`test_enable_loopback`)

### Purpose
Validate CMD 43H (Read Enable Status) and CMD 4EH (Loopback).

### Test Case 1: Read Enable Status
- Read 8 points from X0
- Command: CMD 43H
- Note: Enable status (0x00=ENABLE, 0x01=DISABLE) is different from ON/OFF status

### Test Case 2: Loopback Test
- Send data "ABCDEFG"
- Command: CMD 4EH
- PLC should echo back exact same data

### Actual Output
```sh
    === Enable Status & Loopback Test ===
    Test 1: Read Enable Status (CMD 43H)
    Read Enable Status Frame (8 points from X0):
    51 10 00 06 01 43 08 58 00 00 E1 A6 55 AA

    Test 2: Loopback Test (CMD 4EH)
    Loopback Test Frame with data 'ABCDEFG':
    51 10 00 09 01 4E 41 42 43 44 45 46 47 32 79 55 AA

    Test 3: Parse Loopback Response
    Parsed Loopback Response:
    Station ID: 01
    Command: 4E (should be 4E)
    Error: 00 (should be 00)
    Data: ABCDEFG
    ✅ Loopback test PASSED! Data matches.

    ✅ Enable status and loopback tests passed!
```

---
## Test 7: Address Parser Test (`test_address_parser`)

See [`CLIENT_LIB_TEST.md`](CLIENT_LIB_TEST.md) for full address table + expected output. Verifies all 28 device types (including RT, RC, DWX-…-DRC).

---
## Test 8: Data Types Test (`test_data_types`)

See [`CLIENT_LIB_TEST.md`](CLIENT_LIB_TEST.md) for full test table + expected output. Verifies 8 data type conversions (BIT, WORD, INT, DWORD, DINT, FLOAT, BCD).

---
## Test 9: Multi-Thread Test (`test_multi_thread`)

### Purpose
Validate multi-thread and thread-safety with concurrent read/write operations.

### Test Cases
 1. **Two threads**: One reading, one writing (different addresses)
 2. **Two threads**: Both reading (same address)
 3. **Two threads**: Both writing (different addresses)
 4. **Four threads**: Mixed read/write operations
 5. **Stress test**: 10 threads with random operations

### Test Code
```c
typedef struct {
    int passed;
    int failed;
    int total;
    char results[10][256];
} TestResults;

uint16_t initValues[] = {
        // D100-D109 for read tests
        12345, 54321, 9999, 11111, 22222,
        33333, 44444, 55555, 66666, 77777,
        // D150 for read/write test
        0,
        // D200-D209 for write tests
        100, 200, 300, 400, 500,
        600, 700, 800, 900, 1000,
        // D300-D309 for write tests
        50, 100, 150, 200, 250,
        300, 350, 400, 450, 500
    };
```
### Actual Output
```sh
========================================
M-PLC SDK - Multi-Thread Test Suite
========================================
Testing thread-safety of the API...

Connecting to PLC via Ethernet...
Connected successfully!

Initializing test values on PLC...

D100 = 12345 written
D101 = 54321 written
D102 = 9999 written
D103 = 11111 written
```
---
## ASCII Protocol Tests

Full documentation of each ASCII test lives in `tests/ascii_protocol_tests`. The four tests are:

### Test 10: `test_ascii_lrc`
Validates LRC known vectors (STX-inclusive sum mod 256) + string formatting.

### Test 11: `test_ascii_address_parser`
Validates round-trip of every prefix (X, Y, …, DWX, DRC) + range rejection (e.g., `"X300"` fails).

### Test 12: `test_ascii_protocol`
Validates `fatek_ascii_build_query`, `fatek_ascii_parse_response`, `fatek_ascii_verify_frame`, `fatek_ascii_error_string`, `fatek_ascii_format_station`, `fatek_ascii_parse_station`.

### Test 13: `test_ascii_known_vectors`
Bit-exact reference-frame regression against the FATEK ASCII Appendix 1 vectors (e.g., `02 30 31 34 30 43 37 03` for CMD 40H station 1).

---
## Full Coverage Test Suite

Beyond the per-file unit tests, the SDK ships two hardware sweep suites for end-to-end validation against a real PLC:

| Test | Purpose | Documentation |
|------|---------|---------------|
| `full_coverage_test` | Binary (M-Series) full range sweep | `tests/full_coverage_test` |
| `ascii_full_coverage_test` | ASCII (FBs-Series) full range sweep | `tests/ascii_full_coverage_test` |

Build each from the `tests_full_coverage/` CMake project:

```powershell
cd tests_full_coverage
mkdir build && cd build

# ASCII
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=ASCII
cmake --build . --config Release --target ascii_full_coverage_test
.\bin\Release\ascii_full_coverage_test.exe --core
.\bin\Release\ascii_full_coverage_test.exe --hardware

# Binary
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=BINARY
cmake --build . --config Release --target full_coverage_test
.\bin\Release\full_coverage_test.exe --core
```
---
## Test Results

### Binary build
```sh
    100% tests passed, 0 tests failed out of 9

    Test #1: test_crc ..................... Passed
    Test #2: test_protocol ................ Passed
    Test #3: test_discrete ................ Passed
    Test #4: test_random .................. Passed
    Test #5: test_control ................. Passed
    Test #6: test_enable_loopback ......... Passed
    Test #7: test_address_parser .......... Passed
    Test #8: test_data_types .............. Passed
    Test #9: test_multi_thread ............ Passed
```

### ASCII build
```sh
    100% tests passed, 0 tests failed out of 4

    Test #1: test_ascii_lrc ................ Passed
    Test #2: test_ascii_address_parser ..... Passed
    Test #3: test_ascii_protocol ........... Passed
    Test #4: test_ascii_known_vectors ...... Passed
```

### Combined build
```sh
    100% tests passed, 0 tests failed out of 13
```

Version: 1.1.0 | Last Updated: 2026-11-13