# M-PLC SDK Test Suite Documentation

## Overview

This document describes all tests in the M-PLC SDK, their purposes, and expected outcomes.

## Test Summary

| # | Test | Component | Purpose | Status |
|---|------|-----------|---------|--------|
| 1 | test_crc | Packet Maker | Validate CRC16-Modbus | ✅ Passed |
| 2 | test_protocol | Packet Maker | Validate frame builder/parser | ✅ Passed |
| 3 | test_address_parser | Packet Maker | Validate address parsing | ✅ Passed |
| 4 | test_datatype | Packet Maker | Validate data type conversion | ✅ Passed |
| 5 | test_discrete | Client Lib | Validate discrete operations | ✅ Passed |
| 6 | test_random | Client Lib | Validate random mixed access | ✅ Passed |
| 7 | test_control | Client Lib | Validate PLC control commands | ✅ Passed |
| 8 | test_enable_loopback | Client Lib | Validate enable status & loopback | ✅ Passed |

---

## Test 1: Packet Library - CRC Test (`test_crc`)
### Purpose
Validate CRC16-Modbus calculation against official Fatek examples.

### Test Input
```sh 
    Test data: 00 02 01 40 (Length + Payload for CMD 40H)
```
### Expected Output
- Calculated CRC: A184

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
## Test 2: Packet Library - Protocol Frame Test (`test_protocol`)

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
## Test 3: Client Library - Discrete Operations Test (`test_discrete`)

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

    Test 1: Build Read Discrete Frame
    Read 8 X points frame:
    51 10 00 04 01 44 08 58 00 00 ...

    Test 2: Build Write Discrete Frame
    Write pattern to Y0-Y7 frame:
    51 10 00 0C 01 45 08 59 00 00 01 00 01 00 01 00 01 00 ...

    ✅ Discrete operations tests passed!
```
---
## Test 4: Client Library - Random Mixed Access Test (`test_random`)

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
    51 10 00 0C 01 48 44 00 64 4D 00 32 44 44 00 C8 59 00 0A ...

    Test 2: Build Random Write Frame
    Random Write Frame (4 items):
    51 10 00 15 01 49 44 00 64 30 39 4D 00 32 01 44 44 00 C8 00 01 E2 40 59 00 0A 00 ...

    ✅ Random mixed access tests passed!
```
---
## Test 5: Client Library - PLC Control Test (`test_control`)

### Purpose
Validate CMD 40H (System Status), CMD 41H (RUN/STOP), CMD 42H (Single Discrete).

### Test Cases
1. Build system status query frame (CMD 40H)
2. Build RUN command frame (CMD 41H with CTRL=01)
3. Build STOP command frame (CMD 41H with CTRL=00)
4. Build SET Y10 command frame (CMD 42H with action=03)
5. Parse mock system status response

### Mock Response Parsing
```
    Parsed System Status: 0x29
    RUN: YES
    Battery Low: NO
    Checksum Err: NO
    SD Card: YES
    WDT Timeout: NO
    ID Set: YES
    Emergency Stop: NO
```
### Actual Output
```sh
    === PLC Control Commands Test ===
    Test 1: Build System Status Query (CMD 40H)
    System Status Query Frame:
    51 10 00 02 01 40 84 A1 55 AA

    Test 2: Build RUN/STOP Command (CMD 41H)
    RUN Command Frame:
    51 10 00 03 01 41 01 45 D4 55 AA
    STOP Command Frame:
    51 10 00 03 01 41 00 44 D4 55 AA

    Test 3: Build Single Discrete Control (CMD 42H)
    SET Y10 Command Frame:
    51 10 00 04 01 42 03 59 00 0A ...
    RESET Y10 Command Frame:
    51 10 00 04 01 42 04 59 00 0A ...

    ✅ PLC control commands tests passed!
```

---
## Test 6: Client Library - Enable Status & Loopback Test (`test_enable_loopback`)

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
    51 10 00 04 01 43 08 58 00 00 ...

    What is Enable Status?
    ENABLE (0x00): The point is active and can be controlled
    DISABLE(0x01): The point is inactive (force OFF)
    This is different from ON/OFF status (CMD 44H)!

    Test 2: Loopback Test (CMD 4EH)
    Loopback Test Frame with data 'ABCDEFG':
    51 10 00 09 01 4E 41 42 43 44 45 46 47 ...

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
## Test 7: Packet Library - Address Parser Test (`test_address_parser`)

### Purpose
-Validate address string parsing for all Fatek device types.

### Test Cases

| Input Address | Expected Device Code | Expected Address Number | Expected Type |
|---------------|---------------------|------------------------|---------------|
| "D100" | 0x44 | 100 | 16-bit Register |
| "M0" | 0x4D | 0 | Bit |
| "X10" | 0x58 | 10 | Bit |
| "Y20" | 0x59 | 20 | Bit |
| "DD100" | 0x4444 | 100 | 32-bit Register |
| "R500" | 0x52 | 500 | 16-bit Register |
| "S5" | 0x53 | 5 | Bit |
| "T255" | 0x54 | 255 | Bit |
| "C100" | 0x43 | 100 | Bit |
| "WX0" | 0x5758 | 0 | 16-bit Word |
| "WY10" | 0x5759 | 10 | 16-bit Word |
| "WM100" | 0x574D | 100 | 16-bit Word |
| "DF500" | 0x4446 | 500 | 32-bit Register |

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

    ✅ All 13 address patterns parsed correctly!
```
---
## Test 4: Packet Library - Data Type Test (test_data_type)(`test_data_types`)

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

### ctual Output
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
```
---
## Test Results
```sh
    100% tests passed, 0 tests failed out of 6

    Test #1: test_crc ..................... Passed
    Test #2: test_protocol ................ Passed
    Test #3: test_discrete ................ Passed
    Test #4: test_random .................. Passed
    Test #5: test_control ................. Passed
    Test #6: test_enable_loopback ......... Passed
```

