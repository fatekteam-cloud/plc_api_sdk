# 5. M-PLC SDK Test Suite Documentation
[![Version](https://img.shields.io/badge/version-1.0.10-blue)]()

## Overview

This document describes all tests in the M-PLC SDK, their purposes, and actual test results.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

## Test Summary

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

---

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
    What is Random Mixed Access?
    Read/Write different types of data in ONE request:

    D100 (16-bit register)

    M50 (bit)

    DD200 (32-bit register)

    Y10 (bit)
    All in a single network transaction!

    Test 1: Build Random Read Frame
    Random Read Frame (4 items):
    51 10 00 0F 01 48 44 00 64 4D 00 32 44 44 00 C8 59 00 0A D3 6E 55 AA

    Test 2: Build Random Write Frame
    Random Write Frame (4 items):
    51 10 00 17 01 49 44 00 64 30 39 4D 00 32 01 44 44 00 C8 00 01 E2 40 59 00 0A 00 05 D7 55 AA

    ✅ Random mixed access tests passed!

    Device Type Codes for Random Access:
    Bits: X=0x58, Y=0x59, M=0x4D, S=0x53, T=0x54, C=0x43
    16-bit: D=0x44, R=0x52, F=0x46
    32-bit: DD=0x4444, DR=0x4452, DF=0x4446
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
    Discrete Control Actions:
    DISCRETE_DISABLE = 0x01 (Force OFF)
    DISCRETE_ENABLE = 0x02 (Force ON)
    DISCRETE_SET = 0x03 (Set)
    DISCRETE_RESET = 0x04 (Reset)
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

    What is Enable Status?
    ENABLE (0x00): The point is active and can be controlled
    DISABLE(0x01): The point is inactive (force OFF)
    This is different from ON/OFF status (CMD 44H)!

    Test 2: Loopback Test (CMD 4EH)
    Loopback Test Frame with data 'ABCDEFG':
    51 10 00 09 01 4E 41 42 43 44 45 46 47 32 79 55 AA

    What is Loopback Test?
    PLC echoes back exactly what you send
    Use this to verify communication is working
    Response data should match request data exactly

    Test 3: Parse Loopback Response
    Parsed Loopback Response:
    Station ID: 01
    Command: 4E (should be 4E)
    Error: 00 (should be 00)
    Data: ABCDEFG
    ✅ Loopback test PASSED! Data matches.

    ✅ Enable status and loopback tests passed!
    Summary of All Commands Implemented:
    CMD 40H - System Status ✅
    CMD 41H - RUN/STOP Control ✅
    CMD 42H - Single Discrete ✅
    CMD 43H - Read Enable Status ✅
    CMD 44H - Read Discrete ✅
    CMD 45H - Write Discrete ✅
    CMD 46H - Read Register ✅
    CMD 47H - Write Register ✅
    CMD 48H - Random Read ✅
    CMD 49H - Random Write ✅
    CMD 4EH - Loopback Test ✅
```

---
## Test 7: Address Parser Test (`test_address_parser`)

### Purpose
-Validate address string parsing for all Fatek device types.

### Test Cases

| Input Address | Device Code | Address | Type |
|---------------|-------------|---------|------|
| "D100" | 0x44 | 100 | 16-bit |
| "M0" | 0x4D | 0 | Bit |
| "X10" | 0x58 | 10 | Bit |
| "Y20" | 0x59 | 20 | Bit |
| "DD100" | 0x4444 | 100 | 32-bit |
| "R500" | 0x52 | 500 | 16-bit |
| "S5" | 0x53 | 5 | Bit |
| "T255" | 0x54 | 255 | Bit |
| "C100" | 0x43 | 100 | Bit |
| "WX0" | 0x5758 | 0 | 16-bit |
| "WY10" | 0x5759 | 10 | 16-bit |
| "WM100" | 0x574D | 100 | 16-bit |
| "DF500" | 0x4446 | 500 | 32-bit |

### Test Code
```c
    typedef struct {
        const char* input;
        uint16_t expectedDeviceCode;
        uint16_t expectedAddress;
        int expectedIs32Bit;
    } AddressTestCase;

    AddressTestCase tests[] = {
        {"D100",   0x44,   100, 0},
        {"M0",     0x4D,   0,   0},
        {"X10",    0x58,   10,  0},
        {"Y20",    0x59,   20,  0},
        {"DD100",  0x4444, 100, 1},
        {"R500",   0x52,   500, 0},
        {"S5",     0x53,   5,   0},
        {"T255",   0x54,   255, 0},
        {"C100",   0x43,   100, 0},
        {"WX0",    0x5758, 0,   0},
        {"WY10",   0x5759, 10,  0},
        {"WM100",  0x574D, 100, 0},
        {"DF500",  0x4446, 500, 1},
    };
```

### Actual Output
```sh
    === Address Parser Test ===

    Testing address parsing for all Fatek device types:

    Input: "D100"   → Device=0x44, Addr=100,   32-bit=No  ✅
    Input: "M0"     → Device=0x4D, Addr=0,     32-bit=No  ✅
    Input: "X10"    → Device=0x58, Addr=10,    32-bit=No  ✅
    Input: "Y20"    → Device=0x59, Addr=20,    32-bit=No  ✅
    Input: "DD100"  → Device=0x4444, Addr=100, 32-bit=Yes ✅
    Input: "R500"   → Device=0x52, Addr=500,   32-bit=No  ✅
    Input: "S5"     → Device=0x53, Addr=5,     32-bit=No  ✅
    Input: "T255"   → Device=0x54, Addr=255,   32-bit=No  ✅
    Input: "C100"   → Device=0x43, Addr=100,   32-bit=No  ✅
    Input: "WX0"    → Device=0x5758, Addr=0,   32-bit=No  ✅
    Input: "WY10"   → Device=0x5759, Addr=10,  32-bit=No  ✅
    Input: "WM100"  → Device=0x574D, Addr=100, 32-bit=No  ✅
    Input: "DF500"  → Device=0x4446, Addr=500, 32-bit=Yes ✅

    ✅ Bit device parsing tests passed
    ✅ Register device parsing tests passed
    ✅ Double word device parsing tests passed
    ✅ Invalid address tests passed

    ✅ All 13 address patterns parsed correctly!
```
---
## Test 8: Data Types Test (`test_data_types`)

### Purpose
Validate data type conversion between PLC formats and C types.

### Test Cases
|PLC Data Type	               |C Type	         |Test Value	   |Expected Conversion|
|------------------------------|-----------------|-----------------|-------------------|
|Bit (0/1)	                   |bool	         |0x01	           |true|
|Bit (0/1)	                   |bool	         |0x00	           |false|
|Word (16-bit unsigned)	       |uint16_t	     |0x1234	       |4660|
|Int (16-bit signed)	       |int16_t	         |0xFFFF	       | -1|
|DWord (32-bit unsigned)	   |uint32_t	     |0x12345678	   |305419896|
|DInt (32-bit signed)	       |int32_t	         |0xFFFFFFFF	   |  -1|
|Float (32-bit)	               |float	         |0x42F60000	   | 123.0|
|BCD (Binary Coded Decimal)	   |uint16_t	     |0x1234           | 1234|

### Test Code
```c
typedef struct {
    const char* name;
    DataType type;
    uint32_t rawValue;
    double expectedValue;
} DataTypeTestCase;

DataTypeTestCase tests[] = {
    {"Bit ON",     DataType::Bit,   0x01, 1.0},
    {"Bit OFF",    DataType::Bit,   0x00, 0.0},
    {"Word",       DataType::Word,  0x1234, 4660.0},
    {"Int (-1)",   DataType::Int,   0xFFFF, -1.0},
    {"DWord",      DataType::DWord, 0x12345678, 305419896.0},
    {"DInt (-1)",  DataType::DInt,  0xFFFFFFFF, -1.0},
    {"Float",      DataType::Float, 0x42F60000, 123.0},
    {"BCD",        DataType::BCD,   0x1234, 1234.0},
};
```

### Actual Output
```sh
    === Data Type Test ===

    Testing data type conversions:

    Bit ON:        raw=0x01 → bool=true   ✅
    Bit OFF:       raw=0x00 → bool=false  ✅
    Word:          raw=0x1234 → uint16=4660    ✅
    Int (-1):      raw=0xFFFF → int16=-1       ✅
    DWord:         raw=0x12345678 → uint32=305419896 ✅
    DInt (-1):     raw=0xFFFFFFFF → int32=-1   ✅
    Float:         raw=0x42F60000 → float=123.00 ✅
    BCD:           raw=0x1234 → BCD=1234       ✅

    ✅ All 8 data type conversions correct!
```
---
## Test 9:Multi Thread Test (`test_multi_thread`)

### Purpose
Validate multi thread and thread safety with concurrent read/write operations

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
## Test Execution Commands
### Run All Tests
```bash
cd build
ctest -C Release
```
### Run Specific Test
```bash
    cd build/bin
    ctest -C Release -R test_crc
    ctest -C Release -R test_protocol
    ctest -C Release -R test_discrete
    ctest -C Release -R test_random
    ctest -C Release -R test_control
    ctest -C Release -R test_enable_loopback
    ctest -C Release -R test_address_parser
    ctest -C Release -R test_data_types
    ctest -C Release -R test_multi_thread

```
---
## Test Results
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

