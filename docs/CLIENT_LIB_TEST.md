# **2. Client Library Overview**
[![Version](https://img.shields.io/badge/version-1.1.0-blue)]()

## Purpose

Validate the C client library functionality including connection management, register operations, discrete operations, batch operations, random mixed access, and PLC control commands — across both binary and ASCII protocol builds.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

**Related Documentation:**
- [Client Library API](client_lib/plc_client.md)
- [Packet Maker API](packet_maker/packet_maker.md)
- [ASCII Protocol](ascii_protocol/ascii_protocol.md)


## Build Modes

The client library tests are built and run **per protocol mode**. Each build directory has its own `ctest` invocation.

```powershell
# BINARY
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release
cd build-binary; ctest -C Release

# ASCII
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release
cd ..\build-ascii; ctest -C Release

# COMBINED
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
cd ..\build-combined; ctest -C Release
```

## How to use : CRC Calculation (binary)

```c
    uint8_t testData[] = {0x00, 0x02, 0x01, 0x40};
    uint16_t crc = fatek_calculate_crc(testData, sizeof(testData));
    // Expected: 0xA184
```

## How to use : Protocol Frame (binary)
```c
    // Build query for system status
    uint8_t* frame;
    int len = fatek_build_query(0x01, CMD_SYSTEM_STATUS, NULL, 0, &frame);
    // Expected: 51 10 00 02 01 40 84 A1 55 AA
```

## How to use : LRC Calculation (ASCII)
```c
    // Body of a CMD 40H query (STX + STN + CMD)
    uint8_t body[] = {0x02, 0x30, 0x31, 0x34, 0x30};
    uint8_t lrc = fatek_lrc_calculate_raw(body, sizeof(body));
    // Expected: 0xC7
```

## How to use : ASCII Frame Build (ASCII)
```c
    // CMD 40H query for station 1
    uint8_t* frame = NULL;
    size_t   len   = 0;
    fatek_ascii_build_query(1, "40", NULL, &frame, &len);
    // Expected: 02 30 31 34 30 43 37 03  (8 bytes)
```

## How to use : Discrete Operations
```c
    // Read 8 points from X0
    uint8_t payload[4] = {0x08, 0x58, 0x00, 0x00};
    fatek_build_query(0x01, CMD_READ_DISCRETE, payload, 4, &frame);

    // Write pattern to Y0-Y7
    uint8_t writePayload[12] = {0x08, 0x59, 0x00, 0x00,
                                1,0,1,0,1,0,1,0};
    fatek_build_query(0x01, CMD_WRITE_DISCRETE, writePayload, 12, &frame);
```

## How to use : Random Mixed Access
```c
    RandomReadItem items[6] = {
        {0x44, 100, 0},      // D100 (16-bit)
        {0x4D, 50, 1},       // M50 (bit)
        {0x4444, 200, 0},    // DD200 (32-bit)
        {0x59, 10, 1},       // Y10 (bit)
        {0x5753, 96, 0},     // WS96 (aligned 16-bit word)
        {0x5254, 50, 0}      // RT50 (retentive timer)
    };
    plc_client_random_read(client, items, 6, results);
```
**ASCII note:** the ASCII build emits one CMD 44H/45H/46H/47H frame per item (per-item loop). `RandomReadResult[]` layout is unchanged.

## How to use : PLC Control
```c
    // Get system status
    PlcSystemStatus status;
    plc_client_get_system_status(client, &status);

    // Control RUN/STOP
    plc_client_set_run_stop(client, 1);  // RUN
    plc_client_set_run_stop(client, 0);  // STOP

    // Control single discrete
    plc_client_control_discrete(client, 0x59, 10, DISCRETE_SET);
```
## How to use : Enable Status & Loopback
```c
    // Read enable status
    uint8_t enabled[8];
    plc_client_read_enable_status(client, 0x59, 0, 8, enabled);

    // Loopback test
    uint8_t sendData[] = "Hello PLC!";
    uint8_t recvData[256];
    size_t recvLen;
    plc_client_loopback_test(client, sendData, sizeof(sendData), recvData, &recvLen);
```
**ASCII note:** the loopback echo has no ERR byte — the SDK strips STX/STN/CMD and LRC/ETX and compares the payload bytes to the request.

## How to use : Address Parser Test

### Purpose
Validate address string parsing for all Fatek device types — same code path for both binary and ASCII builds.

### Input Address Cases

| Input Address | Device Code | Address | Type      |
|---------------|-------------|---------|-----------|
|"D100"	        |   0x44	  |  100	|   16-bit  |  
|"M0"	        |   0x4D	  |   0	    |   Bit     |   
|"X10"	        |   0x58	  |  10	    |   Bit     |
|"Y20"	        |   0x59	  |  20	    |   Bit     |
|"DD100"        |   0x4444	  |  100	|   32-bit  |
|"R500"	        |   0x52	  |  500	|   16-bit  |
|"S5"	        |   0x53	  |  5	    |    Bit    |
|"T255"	        |   0x54	  |  255	|    Bit    |
|"C100"	        |   0x43	  |  100	|    Bit    |
|"WX0"	        |   0x5758	  |  0	    |   16-bit  |
|"WY16"        |   0x5759    |  16     |   16-bit (aligned)  |
|"WM100"        |   0x574D	  |  100	|   16-bit  |
|"WS50"	        |   0x5753	  |  50	    |   16-bit  |
|"WT25"	        |   0x5754	  |  25	    |   16-bit  |
|"WC75"	        |   0x5743	  |  75	    |   16-bit  |
|"RT10"	        |   0x5254	  |  10	    |   16-bit  |
|"RC20"	        |   0x5243	  |  20	    |   16-bit  |
|"DF500"        |   0x4446	  |  500	|   32-bit  |
|"DR300"        |   0x4452	  |  300	|   32-bit  |
|"DWX0"        |   0x445758  |  0      |   32-bit  |
|"DWY200"       |   0x445759  |  200	|   32-bit  |
|"DWM300"       |   0x44574D  |  300	|   32-bit  |
|"DWS400"       |   0x445753  |  400	|   32-bit  |
|"DWT500"       |   0x445754  |  500	|   32-bit  |
|"DWC600"       |   0x445743  |  600	|   32-bit  |
|"DRT100"       |   0x445254  |  100	|   32-bit  |
|"DRC200"       |   0x445243  |  200	|   32-bit  |

###  How to use :  Address parser (example)
```c
        typedef struct {
        const char* input;
        uint32_t expectedDeviceCode;
        uint16_t expectedAddress;
        int expectedIs32Bit;
    } AddressTestCase;

    AddressTestCase tests[] = {
        {"D100",   0x44,       100, 0},
        {"M0",     0x4D,       0,   0},
        {"X10",    0x58,       10,  0},
        {"Y20",    0x59,       20,  0},
        {"DD100",  0x4444,     100, 1},
        {"R500",   0x52,       500, 0},
        {"S5",     0x53,       5,   0},
        {"T255",   0x54,       255, 0},
        {"C100",   0x43,       100, 0},
        {"WX0",    0x5758,     0,   0},
        {"WY16",   0x5759,     16,  0},
        {"WM100",  0x574D,     100, 0},
        {"WS50",   0x5753,     50,  0},
        {"WT25",   0x5754,     25,  0},
        {"WC75",   0x5743,     75,  0},
        {"RT10",   0x5254,     10,  0},
        {"RC20",   0x5243,     20,  0},
        {"DF500",  0x4446,     500, 1},
        {"DR300",  0x4452,     300, 1},
        {"DWX0",   0x445758,   0,   1},
        {"DWY200", 0x445759,   200, 1},
        {"DWM300", 0x44574D,   300, 1},
        {"DWS400", 0x445753,   400, 1},
        {"DWT500", 0x445754,   500, 1},
        {"DWC600", 0x445743,   600, 1},
        {"DRT100", 0x445254,   100, 1},
        {"DRC200", 0x445243,   200, 1},
    };
```

### Actual Output
```sh
        === Address Parser Test ===

    Testing address parsing for all 28 Fatek device types:

    Input: "D100"    → Device=0x44,     Addr=100,   32-bit=No  ✅
    Input: "M0"      → Device=0x4D,     Addr=0,     32-bit=No  ✅
    Input: "X10"     → Device=0x58,     Addr=10,    32-bit=No  ✅
    Input: "Y20"     → Device=0x59,     Addr=20,    32-bit=No  ✅
    Input: "DD100"   → Device=0x4444,   Addr=100,   32-bit=Yes ✅
    Input: "R500"    → Device=0x52,     Addr=500,   32-bit=No  ✅
    Input: "S5"      → Device=0x53,     Addr=5,     32-bit=No  ✅
    Input: "T255"    → Device=0x54,     Addr=255,   32-bit=No  ✅
    Input: "C100"    → Device=0x43,     Addr=100,   32-bit=No  ✅
    Input: "WX0"     → Device=0x5758,   Addr=0,     32-bit=No  ✅
    Input: "WY16"    → Device=0x5759,   Addr=16,    32-bit=No  ✅
    Input: "WM100"   → Device=0x574D,   Addr=100,   32-bit=No  ✅
    Input: "WS50"    → Device=0x5753,   Addr=50,    32-bit=No  ✅
    Input: "WT25"    → Device=0x5754,   Addr=25,    32-bit=No  ✅
    Input: "WC75"    → Device=0x5743,   Addr=75,    32-bit=No  ✅
    Input: "RT10"    → Device=0x5254,   Addr=10,    32-bit=No  ✅
    Input: "RC20"    → Device=0x5243,   Addr=20,    32-bit=No  ✅
    Input: "DF500"   → Device=0x4446,   Addr=500,   32-bit=Yes ✅
    Input: "DR300"   → Device=0x4452,   Addr=300,   32-bit=Yes ✅
    Input: "DWX0"    → Device=0x445758, Addr=0,     32-bit=Yes ✅
    Input: "DWY200"  → Device=0x445759, Addr=200,   32-bit=Yes ✅
    Input: "DWM300"  → Device=0x44574D, Addr=300,   32-bit=Yes ✅
    Input: "DWS400"  → Device=0x445753, Addr=400,   32-bit=Yes ✅
    Input: "DWT500"  → Device=0x445754, Addr=500,   32-bit=Yes ✅
    Input: "DWC600"  → Device=0x445743, Addr=600,   32-bit=Yes ✅
    Input: "DRT100"  → Device=0x445254, Addr=100,   32-bit=Yes ✅
    Input: "DRC200"  → Device=0x445243, Addr=200,   32-bit=Yes ✅

    ✅ Bit device parsing tests passed
    ✅ 16-bit register parsing tests passed
    ✅ 16-bit word device parsing tests passed (WS,WT,WC,RT,RC)
    ✅ 32-bit register parsing tests passed
    ✅ Extended 32-bit device parsing tests passed
    ✅ Invalid address tests passed

    ✅ All 27 address patterns parsed correctly!
```
---
## How to use : Data Types

### Purpose
Validate data type conversion between PLC formats and C types.

### Cases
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

### Implementation (example)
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

## ASCII Protocol Unit Tests

The ASCII build also includes four dedicated unit-test executables under `tests/ascii_protocol/`:

| Test | Purpose |
|------|---------|
| `test_ascii_lrc` | LRC known vectors + string formatting |
| `test_ascii_address_parser` | Round-trip every prefix, range rejection |
| `test_ascii_protocol` | Frame build/parse/verify against Appendix 1 vectors |
| `test_ascii_known_vectors` | Reference-frame regression (bit-exact) |

These run under the same `ctest -C Release` invocation in `build-ascii/` and `build-combined/`. See `tests/ascii_protocol_tests` for full documentation.

## Build & Run [FOR DEVELOPER]
```powershell
# Binary
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release
cd build-binary; ctest -C Release; cd ..

# ASCII
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release
cd build-ascii; ctest -C Release; cd ..

# Combined
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
cd build-combined; ctest -C Release; cd ..
```

## Expected Results

### Binary build (`build-binary`)
```text
    100% passed, 0 failed out of 9

    #1: test_crc ..................... Passed
    #2: test_protocol ................ Passed
    #3: test_discrete ................ Passed
    #4: test_random .................. Passed
    #5: test_control ................. Passed
    #6: test_enable_loopback ......... Passed
    #7: test_address_parser .......... Passed
    #8: test_data_types .............. Passed
    #9: test_multi_thread............. Passed
```

### ASCII build (`build-ascii`)
```text
    100% passed, 0 failed out of 4

    #1: test_ascii_lrc ................ Passed
    #2: test_ascii_address_parser ..... Passed
    #3: test_ascii_protocol ........... Passed
    #4: test_ascii_known_vectors ...... Passed
```

### Combined build (`build-combined`)
```text
    100% passed, 0 failed out of 13

    ... binary 9 + ASCII 4 all Passed ...
```

Version: 1.1.0 | Last Updated: 2026-11-13