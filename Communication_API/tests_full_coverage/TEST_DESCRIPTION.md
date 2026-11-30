# Fatek Communication SDK - FULL COVERAGE TEST SUITE

Version: 1.2.0

Date: 2026-11-28

Status: ✅ PASS WITH OBSERVATIONS - M-Series (binary): 0 SDK/protocol failures, 13 write-not-retained addresses inside PLC memory windows that are not allocated. FBs-Series (ASCII): 0 failures, 1 volatile address (see [Understanding Skipped and Failed Results](#understanding-results)).

Purpose: Comprehensive automated testing of complete M-PLC SDK API coverage with FULL RANGE testing, for both the binary (M-Series) and the ASCII (FBs-Series) protocol

## TABLE OF CONTENTS

- [Overview](#overview)
- [Test Results Summary](#test-results-summary)
- [Understanding Skipped and Failed Results](#understanding-results)
- [Test Architecture](#test-architecture)
- [Test Coverage Matrix](#test-coverage-matrix)
- [Protocol Layer Tests](#protocol-layer-tests)
- [Device Type Coverage Tests](#device-type-coverage-tests)
- [Thread Safety Tests](#thread-safety-tests)
- [Error Handling Tests](#error-handling-tests)
- [C/C++ API Tests](#cc-api-tests)
- [Full Range Tests](#full-range-tests)
- [How to Run Tests](#how-to-run-tests)
- [Test Report Format](#test-report-format)
- [Troubleshooting](#troubleshooting)

<a id="overview"></a>

## OVERVIEW

### What This Test Suite Does

This comprehensive test suite validates the Fatek Communication SDK with FULL RANGE TESTING on real PLC hardware. There are two test programs - one per protocol:

| Program | PLC family | Protocol | Report file |
| --- | --- | --- | --- |
| `full_coverage_test.exe` | M-Series | Binary (CRC16-Modbus) | `test_report_M-Series (Advanced)_*.txt` |
| `ascii_full_coverage_test.exe` | FBs-Series | ASCII (LRC) | `ascii_test_report_*.txt` |

What is covered:

- ✅ Device types: 28 for the M-Series (X, Y, M, S, T, C, D, R, F, WX, WY, WM, WS, WT, WC, RT, RC, DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC); 24 for the FBs-Series (RT, RC, DRT, DRC are not in the WinProladder range table)
- ✅ EVERY address in range (D0, D1, D2...D7999, R0...R47319, etc.) - aligned overlays (WX/WY/WM, DWX/DWY/DWM...) step by their alignment
- ✅ 178,067 addresses on the M-Series PLC and 43,086 addresses on the FBs-Series PLC in the last runs
- ✅ Read/Write Operations (single, batch, random access, full range)
- ✅ Data Types (Bit, Byte, Word, Int, DWord, DInt, Float)
- ✅ Protocol Commands (11 binary commands 0x40-0x4E, 12 ASCII commands "40"-"53")
- ✅ Thread Safety (concurrent read/write operations)
- ✅ Error Handling (invalid addresses, out-of-range, protocol errors)
- ✅ Connection Types (Ethernet, Serial, USB)
- ✅ C++ Wrapper (RAII, subscriptions, typed operations)
- ✅ Auto-Detect PLC Model (MQ2M0-1616, ME3C6-1616, etc.)
- ✅ Address Handling - addresses the PLC rejects are reported as SKIPPED (not allocated), never counted as passes

NOT tested by design (special-function areas of the PLC - read/write coverage does not apply to them):

| PLC | Not tested | Overlays that are not tested either |
| --- | --- | --- |
| M-Series | Special Relay M9120-M25599, Special Register R35280-R43223 | WM9120-WM25599, DWM9102-DWM25599, DR35280-DR43223 |
| FBs-Series | Special Relay M1912-M2001, Special Register R3968-R4167 | WM / DWM / DR views of those areas |

The M-Series run also no longer includes the Input Register R34768-R35023 (R and DR totals dropped by 256 compared with the 2026-11-17 run), and the FBs-Series run no longer includes the undocumented gap R4168-R4999 (the WinProladder table has no entry there).

### Test Modes

#### 1. CORE SDK SELF-TEST (No Hardware Required)

- Validates address parsing
- Tests protocol frame building/parsing
- Verifies CRC (binary) / LRC (ASCII) calculations
- Tests thread safety with simulated operations
- Validates error codes and handling


#### 2. FULL RANGE HARDWARE MODE (Connect to Real PLC)

- Tests EVERY ADDRESS of every supported device type
- Actual read/write operations on PLC
- Stress testing communication
- Verify data integrity across full address ranges
- Reports addresses the PLC rejects as SKIPPED / ABSENT (not allocated) and addresses that do not hold a written value as FAILED
- Auto-detects PLC model (MQ2M0-1616, ME3C6-1616, etc.)

### Test Statistics (Full Range Hardware Mode - M-Series, Ethernet)

- Total Test Cases: 178,067
- Passed: 167,827 (160,627 read/write verified + 7,200 read verified on read-only devices)
- Failed: 13 (value read back as 0x0 after a successful write - see [Understanding Skipped and Failed Results](#understanding-results))
- Skipped: 10,227 (PLC rejects the address - not allocated)
- Reserved: 0
- Pass Rate: 99.99% (tests that did not fail)
- Actual Success: 94.25% (tests that verified a read/write)
- Execution Time: ~170 minutes (Ethernet)
- Device Type Coverage: 28/28
- Protocol Commands: 11/11

### Test Statistics (Full Range Hardware Mode - FBs-Series, Ethernet)

- Total Test Cases: 43,086
- Passed: 43,085 (40,730 read/write verified + 2,355 read verified - write probe not enabled)
- Failed: 0
- Skipped: 0
- Reserved / protected / volatile (detected at run time): 1 (DWM1904 - value changes by itself)
- Pass Rate: 100.00%
- Actual Success: 100.00% (99.998% before rounding)
- Execution Time: ~23 minutes (Ethernet)
- Device Type Coverage: 24/24 FBs device types
- Protocol Commands: 12/12

### What's New in v1.2.0

| Feature | Description |
| --- | --- |
| ASCII full coverage test | New `ascii_full_coverage_test.exe` for FBs-Series: per-address probe (read, write, read back, restore) with run-time classification |
| Special areas excluded | Special Relay / Special Register ranges (and their W / DW / DR overlays) are no longer in the test tables |
| Range tables trimmed to measured limits | RC stops at RC1024, DRC at DRC224, the last DW overlay block (DWC/DWS/DWT/DWX/DWY) and DR47318-47319 are no longer tested - they were SKIPPED in v1.0.11 |
| Input Register not tested | R34768-R35023 (M-Series) no longer appears as "reserved" |
| Metric definitions documented | "Pass Rate" and "Actual Success" are defined below so the numbers can be quoted correctly |
| Skipped / failed analysis | Every skipped and failed address in the reports is explained, with the evidence taken from the reports |

<a id="test-results-summary"></a>

## TEST RESULTS SUMMARY

### How the numbers are calculated

| Field | Meaning |
| --- | --- |
| Total Tests | Every address that was probed (one test per address) |
| Passed | Address verified: value written and read back correctly (read/write devices) or read successfully (read-only devices) |
| Failed | Communication error, or the PLC accepted a write but a different value was read back |
| Skipped | The PLC answered with an "illegal address / illegal format" error - the address does not exist in this PLC |
| Reserved | Not touched on purpose (M-Series), or detected at run time as read-only / write-protected / volatile (FBs-Series) |
| Pass Rate | (Total - Failed) / Total - share of tests that did **not** fail. Skipped and Reserved count as "not failed", so this number is always close to 100% |
| Actual Success | Passed / Total - share of tests that really verified a read or write. This is the number to quote |

### Last Run: 2026-11-27 (M-Series, Ethernet)

```text
================================================================================
FULL RANGE TEST SUMMARY REPORT
================================================================================
  PLC Model:       M-Series (Advanced)
  SDK Version:     V1.2.0
  Total Tests:     178,067
  Passed:          167,827
  Failed:          13
  Skipped:         10,227
  Reserved:        0
  Pass Rate:       99.99%
  Actual Success:  94.25%
  Duration:        169m 52s
================================================================================
```

Of the 178,067 addresses: 94.25% verified, 5.74% not allocated in this PLC, 0.007% failed.

### Test Breakdown by Device (M-Series, Ethernet)

| Device | Total | Passed | Failed | Skipped | Reserved | Status |
| --- | --- | --- | --- | --- | --- | --- |
| C | 1,280 | 1,280 | 0 | 0 | 0 | ✅ PASS |
| D | 8,000 | 8,000 | 0 | 0 | 0 | ✅ PASS |
| DD | 8,000 | 8,000 | 0 | 0 | 0 | ✅ PASS |
| DF | 32,768 | 30,208 | 0 | 2,560 | 0 | ✅ PASS |
| DR | 39,117 | 36,557 | 5 | 2,555 | 0 | ⚠ PARTIAL |
| DRC | 8 | 8 | 0 | 0 | 0 | ✅ PASS |
| DRT | 32 | 32 | 0 | 0 | 0 | ✅ PASS |
| DWC | 39 | 39 | 0 | 0 | 0 | ✅ PASS |
| DWM | 285 | 285 | 0 | 0 | 0 | ✅ PASS |
| DWS | 96 | 96 | 0 | 0 | 0 | ✅ PASS |
| DWT | 31 | 31 | 0 | 0 | 0 | ✅ PASS |
| DWX | 31 | 31 | 0 | 0 | 0 | ✅ PASS |
| DWY | 31 | 31 | 0 | 0 | 0 | ✅ PASS |
| F | 32,768 | 30,208 | 0 | 2,560 | 0 | ✅ PASS |
| M | 9,120 | 9,120 | 0 | 0 | 0 | ✅ PASS |
| R | 39,120 | 36,560 | 8 | 2,552 | 0 | ⚠ PARTIAL |
| RC | 65 | 65 | 0 | 0 | 0 | ✅ PASS |
| RT | 64 | 64 | 0 | 0 | 0 | ✅ PASS |
| S | 3,104 | 3,104 | 0 | 0 | 0 | ✅ PASS |
| T | 1,024 | 1,024 | 0 | 0 | 0 | ✅ PASS |
| WC | 80 | 80 | 0 | 0 | 0 | ✅ PASS |
| WM | 570 | 570 | 0 | 0 | 0 | ✅ PASS |
| WS | 194 | 194 | 0 | 0 | 0 | ✅ PASS |
| WT | 64 | 64 | 0 | 0 | 0 | ✅ PASS |
| WX | 64 | 64 | 0 | 0 | 0 | ✅ PASS |
| WY | 64 | 64 | 0 | 0 | 0 | ✅ PASS |
| X | 1,024 | 1,024 | 0 | 0 | 0 | ✅ PASS |
| Y | 1,024 | 1,024 | 0 | 0 | 0 | ✅ PASS |

### Device Type Coverage Summary (M-Series)

| Category | Devices | Addresses tested | Verified | Status |
| --- | --- | --- | --- | --- |
| Bit Devices | X, Y, M, S, T, C | 16,576 | 16,576 (100.00%) | ✅ 100% |
| 16-bit Registers | D, R, F, WX, WY, WM, WS, WT, WC, RT, RC | 81,053 | 75,933 (93.68%) | ⚠ 8 failed, 2,552 + 2,560 not allocated (R, F) |
| 32-bit Registers | DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC | 80,438 | 75,318 (93.63%) | ⚠ 5 failed, 2,555 + 2,560 not allocated (DR, DF) |
| TOTAL | 28 | 178,067 | 167,827 (94.25%) | ⚠ see below |

### Failed Addresses by Device (M-Series, Ethernet)

| Device | Addresses | Count | Reason |
| --- | --- | --- | --- |
| DR | 17152, 21504-21507 | 5 | Value mismatch - wrote 0xB2A16800 / 0x2C5F6000 / 0x3E93B678 / 0x50C80CF0 / 0x62FC6368, read 0x0 |
| R | 17152-17155, 21504-21507 | 8 | Value mismatch - wrote 0x4301-0x4304 / 0x5401-0x5404, read 0x0 |

### Skipped Addresses by Device (M-Series, Ethernet)

| Device | Address Ranges | Count |
| --- | --- | --- |
| DF | 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 | 2,560 |
| DR | 17153-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 | 2,555 |
| F | 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 | 2,560 |
| R | 17156-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 | 2,552 |

Reason for every row: the PLC rejects the address with an illegal-address error (the address is not allocated in this PLC).

### Reserved Addresses by Device (M-Series, Ethernet)

None in this run. The special-function areas are not part of the test tables any more (see [Overview](#overview)), so nothing needs to be marked "reserved".

### Last Run: 2026-11-25 (FBs-Series, Ethernet)

```text
================================================================================
M-PLC COMMUNICATION SDK - ASCII PROTOCOL FULL RANGE TEST REPORT
================================================================================
  PLC Model:       FBs-60MCT2-AC
  SDK Version:     V1.2.0
  Protocol:        ASCII (FBs Series)
  Total Tests:     43,086
  Passed:          43,085
  Failed:          0
  Skipped:         0
  Reserved:        1
  Pass Rate:       100.00%
  Actual Success:  100.00%
  Duration:        23m 19s
================================================================================
```

The ASCII report file has no "Generated" line; the date above is taken from the report file's timestamp (`ascii_test_report_1795585262.txt` = 2026-11-25).

### Test Breakdown by Device (FBs-Series, Ethernet)

| Device | Total | Passed | Failed | Skipped | Reserved | Status |
| --- | --- | --- | --- | --- | --- | --- |
| C | 256 | 256 | 0 | 0 | 0 | ✅ PASS |
| D | 4,096 | 4,096 | 0 | 0 | 0 | ✅ PASS |
| DD | 4,095 | 4,095 | 0 | 0 | 0 | ✅ PASS |
| DF | 8,071 | 8,071 | 0 | 0 | 0 | ✅ PASS |
| DR | 7,038 | 7,038 | 0 | 0 | 0 | ✅ PASS |
| DWC | 16 | 16 | 0 | 0 | 0 | ✅ PASS |
| DWM | 120 | 119 | 0 | 0 | 1 | ✅ PASS (1 volatile) |
| DWS | 62 | 62 | 0 | 0 | 0 | ✅ PASS |
| DWT | 16 | 16 | 0 | 0 | 0 | ✅ PASS |
| DWX | 16 | 16 | 0 | 0 | 0 | ✅ PASS |
| DWY | 16 | 16 | 0 | 0 | 0 | ✅ PASS |
| F | 8,072 | 8,072 | 0 | 0 | 0 | ✅ PASS |
| M | 1,912 | 1,912 | 0 | 0 | 0 | ✅ PASS |
| R | 7,040 | 7,040 | 0 | 0 | 0 | ✅ PASS |
| S | 1,000 | 1,000 | 0 | 0 | 0 | ✅ PASS |
| T | 256 | 256 | 0 | 0 | 0 | ✅ PASS |
| WC | 32 | 32 | 0 | 0 | 0 | ✅ PASS |
| WM | 239 | 239 | 0 | 0 | 0 | ✅ PASS |
| WS | 125 | 125 | 0 | 0 | 0 | ✅ PASS |
| WT | 32 | 32 | 0 | 0 | 0 | ✅ PASS |
| WX | 32 | 32 | 0 | 0 | 0 | ✅ PASS |
| WY | 32 | 32 | 0 | 0 | 0 | ✅ PASS |
| X | 256 | 256 | 0 | 0 | 0 | ✅ PASS |
| Y | 256 | 256 | 0 | 0 | 0 | ✅ PASS |

### Read/Write Verified vs Read Verified (FBs-Series)

The write probe for system-owned areas was not enabled in this run, so some ranges were verified by READ only (`READ-OK` in the report). The 43,085 passes split as follows (the per-device totals reconcile exactly with this split):

| Verification | Devices | Count |
| --- | --- | --- |
| Read + write + read back + restore | Y, M, D, DD, DF, F, R (except R3840-3967), DR (except DR3839-3966), WY, WM, DWY, DWM | 40,730 |
| Read only (read-only or unverified writability) | X, S, T, C, WX, WS, WT, WC, DWX, DWS, DWT, DWC, R3840-3967 (Input/Output Register), DR3839-3966 | 2,355 |
| Volatile (detected at run time) | DWM1904 | 1 |

### Run-time Findings (FBs-Series)

| Device | Address | Status | Reason reported by the test |
| --- | --- | --- | --- |
| DWM | 1904 | VOLATILE | value changes by itself (system-updated) |

Why this address is volatile: see [FBs-Series findings](#understanding-fbs).

<a id="understanding-results"></a>

## UNDERSTANDING SKIPPED AND FAILED RESULTS

This section explains every skipped / failed / reserved address in the two reports and which evidence supports the explanation. It separates what the reports **prove** from what is still a **hypothesis**.

### How the test decides

| Result | How the test reaches it |
| --- | --- |
| Passed | Write succeeded, the value read back equals the value written (or, for read-only devices, the read succeeded) |
| Skipped (M-Series) / ABSENT (FBs-Series) | The PLC returned an illegal-address / illegal-format error. This is a **PLC answer**, not a communication problem - other errors (timeouts, lost connection) are reported as Failed |
| Failed | Transport error, or the write was accepted but the value read back differs |
| Reserved | M-Series: range deliberately not touched. FBs-Series: detected at run time as READ-ONLY, PROTECTED (write refused), or VOLATILE (value changes by itself) |

### M-Series - why 10,227 addresses are skipped

Evidence taken from the report:

| Check | Result |
| --- | --- |
| Which devices are affected | Only R, F, DR, DF. Every other device (including D, DD, M, S, WM, WS ...) passed completely |
| Are R and F affected in the same places? | Yes. F skips 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 (2,560 addresses). R skips the same windows: 2,552 skipped + 8 failed = 2,560 |
| Are DR and DF affected in the same places? | Yes. DF skips the same 2,560 addresses; DR: 2,555 skipped + 5 failed = 2,560 |
| Does the skipped total add up? | 2,552 + 2,555 + 2,560 + 2,560 = 10,227 (matches the report) |
| Are the windows aligned? | Yes - every window starts and ends on a 256-address boundary (see table below) |

| Window | Size | 256-address pages |
| --- | --- | --- |
| 17152-17663 | 512 | 67-68 |
| 17920-18175 | 256 | 70 |
| 19712-19967 | 256 | 77 |
| 20992-21759 | 768 | 82-84 |
| 22272-23039 | 768 | 87-89 |

**Conclusion supported by the data:** the skips are not caused by the register type (R and F lose exactly the same addresses), they follow the address window. The PLC refuses reads/writes to those windows, in pages of 256 addresses - the signature of memory that is not allocated in this PLC.

**Not proven by the report (hypothesis):** why those windows are unallocated (PLC model / memory configuration). The documented UperLogic ranges (R3000-R34767, F8192-F32767) include these windows, so the PLC actually provides less memory than the table lists. To confirm: (1) check the memory allocation of the PLC in UperLogic, (2) read the same addresses with the UperLogic monitor, (3) repeat the run on a second PLC of the same model.

### M-Series - why 13 addresses fail

| Failed addresses | Where they sit | What the report shows |
| --- | --- | --- |
| R17152-17155, DR17152 | First 4 addresses of page 67 (start of window 17152-17663) | Write accepted, read back 0x0 |
| R21504-21507, DR21504-21507 | First 4 addresses of page 84 (inside window 20992-21759) | Write accepted, read back 0x0 |

Evidence that this is PLC behaviour and not communication noise:

- All 13 read back exactly `0x0` - nothing is corrupted, the value is simply not retained.
- The same 13 addresses failed in the previous run (v1.0.11, 2026-09-04: R17152-17155, R21504-21507, DR17152, DR21504-21507), so the result is deterministic and repeatable.
- Each group starts exactly on a 256-address page boundary inside an unallocated window.
- None of the other 167,827 verified addresses failed, using the same SDK code path.

Not proven by the report: whether the PLC stores these addresses in a protected area or a ladder program clears them. If the PLC was in RUN mode, repeat these 13 addresses with the PLC in STOP to rule out the ladder program.

### M-Series - what changed compared with v1.0.11

| v1.0.11 observation | v1.2.0 | Explanation |
| --- | --- | --- |
| Skipped 14,462 | Skipped 10,227 | Overlay ranges were trimmed to the limits measured in v1.0.11 (RC 0-1024, DRC 0-224, last DW block, DR47318-47319), so they are no longer tested |
| Skipped 2048-2303 on D, DD, M, S, WM, WS | None | Did not recur; the v1.0.11 report did not record the reason |
| DWM failed (16), WM failed (2) | None | Did not recur |
| Reserved 65,858 | Reserved 0 | Special areas are excluded from the tables instead of being listed as reserved |

<a id="understanding-fbs"></a>

### FBs-Series findings

| Finding | Evidence | Explanation |
| --- | --- | --- |
| Skipped 0, Failed 0 | Report | All 43,086 probed addresses exist in this PLC (FBs-60MCT2-AC) and behave as documented |
| `READ-OK` on X, S, T, C, WX ... | "write probe was not enabled" in the report | These ranges are verified by read only. The test only writes to system-owned areas when the operator answers `y` to the write-probe question. Run with the write probe to verify them |
| DWM1904 VOLATILE | Report: "value changes by itself (system-updated)" | DWM1904 spans M1904-M1935 (32 bits). M1912-M1935 lie in the Special Relay area (M1912-M2001), which the PLC updates itself |

**Table correction needed (FBs-Series):** the run used a non-retentive M row ending at 1911. Its last overlay start addresses overlap the Special Relay area: WM1904 covers M1904-M1919 and DWM1904 covers M1904-M1935 (the WM total of 239 shows WM1904 was tested too - it did not change during the probe, DWM1904 did). To keep the special relays untouched, end the row so the last start is WM1896 (end <= 1903) and DWM1872 (end <= 1887). `ascii_full_coverage_test.cpp` delivered with v1.2.0 already uses 1903 and 1887.

<a id="test-architecture"></a>

## TEST ARCHITECTURE

### Directory Structure

```text
Communication_API/
├── tests_full_coverage/
│   ├── CMakeLists.txt               ← Build configuration
│   ├── full_coverage_test.cpp       ← M-Series (binary) test program (FULL RANGE)
│   ├── ascii_full_coverage_test.cpp ← FBs-Series (ASCII) test program (FULL RANGE)
│   ├── TEST_DESCRIPTION.md          ← This file
│   ├── build/                       ← Build output
│   │   └── bin/
│   │       └── Release/
│   │           ├── full_coverage_test.exe
│   │           ├── ascii_full_coverage_test.exe
│   │           ├── test_report_M-Series (Advanced)_*.txt
│   │           └── ascii_test_report_*.txt
```

### Test Components

```text
full_coverage_test.cpp   (M-Series, binary)
│
├── TestConfig          → Configuration constants
├── TestResult          → Result tracking structure
├── TestReporter        → Report generation
│
├── ProtocolTests       → Protocol layer validation
│   ├── testAddressParser()      ✅ 60+ address formats
│   ├── testCRCCalculation()     ✅ CRC16-Modbus
│   └── testProtocolFrameBuilding() ✅ 11 commands
│
├── DeviceTypeCoverageTests  → All 28 device types
│   ├── testBitDevices()         ✅ 6 devices
│   ├── test16BitRegisters()     ✅ 11 devices
│   ├── test32BitRegisters()     ✅ 11 devices
│   └── testExtendedDeviceTypes() ✅ 16 devices
│
├── ThreadSafetyTests   → Concurrent operations
│   └── testConcurrentOperations() ✅ 4 threads × 50 ops
│
├── ErrorHandlingTests  → Error scenarios
│   ├── testInvalidAddresses()    ✅ 7 invalid formats
│   ├── testOutOfRangeAddresses() ✅ 40+ range checks
│   └── testErrorCodes()          ✅ 8 error codes
│
├── CppWrapperTests     → C++ wrapper validation
│   ├── testDeviceTypeEnums()     ✅ 28 enums
│   ├── testExtendedDeviceTypes() ✅ Classification
│   └── testDataTypeConversions() ✅ 5 data types
│
├── FULL RANGE TESTS    → Tests EVERY address
│   ├── testFullRange16Bit()      ✅ D, R, F, WX, WY, WM, WS, WT, WC, RT, RC
│   ├── testFullRange32Bit()      ✅ DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC
│   └── testFullRangeDiscrete()   ✅ X, Y, M, S, T, C
│
├── Auto-Detect PLC Model → Identifies PLC model
│   ├── readR35000()              ✅ Reads model code
│   ├── readD0toD9()              ✅ Reads model string
│   └── featureDetection()        ✅ Infers model from features
│
└── main()              → Test runner
```

```text
ascii_full_coverage_test.cpp   (FBs-Series, ASCII)
│
├── FBS_DEVICE_RANGES   → WinProladder range table (special areas not listed)
├── FakeFbsPlc          → Simulated FBs PLC for the --core self-test (no hardware)
├── hwProbeAddress()    → Per-address probe: read → write → read back → restore
│   └── statuses: PASS, FAIL, READ-ONLY, PROTECTED, VOLATILE, ABSENT, READ-OK
├── Report              → STATISTICS, DEVICE BREAKDOWN,
│                         RESERVED / PROTECTED (detected at run time),
│                         ABSENT / NOT ALLOCATED, DOCUMENTED vs OBSERVED
└── main()              → --core | --hardware
```


<a id="test-coverage-matrix"></a>

## TEST COVERAGE MATRIX

### Protocol Layer - Binary (11 tests)

| Command | Code | Test Coverage | Status |
| --- | --- | --- | --- |
| SYSTEM_STATUS | 0x40 | ✅ Query building & parsing | IMPLEMENTED |
| RUN_STOP | 0x41 | ✅ Control frame validation | IMPLEMENTED |
| SINGLE_DISCRETE | 0x42 | ✅ Single bit operation | IMPLEMENTED |
| READ_ENABLE | 0x43 | ✅ Enable status check | IMPLEMENTED |
| READ_DISCRETE | 0x44 | ✅ Batch bit reading | IMPLEMENTED |
| WRITE_DISCRETE | 0x45 | ✅ Batch bit writing | IMPLEMENTED |
| READ_REGISTER | 0x46 | ✅ Register reading | IMPLEMENTED |
| WRITE_REGISTER | 0x47 | ✅ Register writing | IMPLEMENTED |
| RANDOM_READ | 0x48 | ✅ Mixed type reading | IMPLEMENTED |
| RANDOM_WRITE | 0x49 | ✅ Mixed type writing | IMPLEMENTED |
| LOOPBACK | 0x4E | ✅ Echo test | IMPLEMENTED |

### Protocol Layer - ASCII (12 commands)

| Command | Code | Test Coverage | Status |
| --- | --- | --- | --- |
| System Status | "40" | ✅ Frame build / parse (`test_ascii_protocol`) | IMPLEMENTED |
| RUN/STOP | "41" | ✅ Control frame | IMPLEMENTED |
| Single Discrete | "42" | ✅ Single bit operation | IMPLEMENTED |
| Enable Status | "43" | ✅ Enable status check | IMPLEMENTED |
| Read Discrete | "44" | ✅ Bit reading | IMPLEMENTED |
| Write Discrete | "45" | ✅ Bit writing | IMPLEMENTED |
| Read Register | "46" | ✅ Register reading | IMPLEMENTED |
| Write Register | "47" | ✅ Register writing | IMPLEMENTED |
| Random Read | "48" | ✅ Per-item frames | IMPLEMENTED |
| Random Write | "49" | ✅ Per-item frames | IMPLEMENTED |
| Loopback | "4E" | ✅ Echo test (no ERR byte) | IMPLEMENTED |
| Detail Status | "53" | ✅ Extended status | IMPLEMENTED |

LRC known vectors and reference frames are covered by `test_ascii_lrc` and `test_ascii_known_vectors` (see [TEST_DESCRIPTION](TEST_DESCRIPTION.md)).

<a id="full-range-tests"></a>

### Device Type Coverage - M-Series (28 types)

"Addresses tested" counts the addresses actually probed (aligned overlays step by their alignment). Excluded areas are listed in the [Overview](#overview).

#### Bit Devices (6)

| Type | Tested range | Addresses tested | Access | Status |
| --- | --- | --- | --- | --- |
| X (Input) | X0-X1023 | 1,024 | Read | ✅ PASSED |
| Y (Output) | Y0-Y1023 | 1,024 | Read/Write | ✅ PASSED |
| M (Memory) | M0-M9119 | 9,120 | Read/Write | ✅ PASSED |
| S (Step) | S0-S3103 | 3,104 | Read | ✅ PASSED |
| T (Timer) | T0-T1023 | 1,024 | Read | ✅ PASSED |
| C (Counter) | C0-C1279 | 1,280 | Read | ✅ PASSED |

#### 16-bit Registers (11)

| Type | Tested range | Addresses tested | Access | Status |
| --- | --- | --- | --- | --- |
| D (Data) | D0-D7999 | 8,000 | Read/Write | ✅ PASSED |
| R (Register) | R0-R34767, R35024-R35279, R43224-R47319 | 39,120 | Read/Write | ⚠ PARTIAL (2,552 not allocated, 8 failed) |
| F (File) | F0-F32767 | 32,768 | Read/Write | ⚠ PARTIAL (2,560 not allocated) |
| WX (Word Input) | WX0-WX1023 (step 16) | 64 | Read | ✅ PASSED |
| WY (Word Output) | WY0-WY1023 (step 16) | 64 | Read/Write | ✅ PASSED |
| WM (Word Memory) | WM0-WM9119 (step 16) | 570 | Read/Write | ✅ PASSED |
| WS (Word Step) | WS0-WS3103 (step 16) | 194 | Read | ✅ PASSED |
| WT (Word Timer) | WT0-WT1023 (step 16) | 64 | Read | ✅ PASSED |
| WC (Word Counter) | WC0-WC1279 (step 16) | 80 | Read | ✅ PASSED |
| RT (Retentive Timer) | RT0-RT1023 (step 16) | 64 | Read | ✅ PASSED |
| RC (Retentive Counter) | RC0-RC1024 (step 16) | 65 | Read | ✅ PASSED |

#### 32-bit Registers (11)

| Type | Tested range | Addresses tested | Access | Status |
| --- | --- | --- | --- | --- |
| DD (Double Data) | DD0-DD7999 | 8,000 | Read/Write | ✅ PASSED |
| DR (Double Register) | DR0-DR34767, DR35024-DR35278, DR43224-DR47317 | 39,117 | Read/Write | ⚠ PARTIAL (2,555 not allocated, 5 failed) |
| DF (Double File) | DF0-DF32767 | 32,768 | Read/Write | ⚠ PARTIAL (2,560 not allocated) |
| DWX (Double Word Input) | DWX0-DWX960 (step 32) | 31 | Read | ✅ PASSED |
| DWY (Double Word Output) | DWY0-DWY960 (step 32) | 31 | Read/Write | ✅ PASSED |
| DWM (Double Word Memory) | DWM0-DWM9088 (step 32) | 285 | Read/Write | ✅ PASSED |
| DWS (Double Word Step) | DWS0-DWS3040 (step 32) | 96 | Read | ✅ PASSED |
| DWT (Double Word Timer) | DWT0-DWT960 (step 32) | 31 | Read | ✅ PASSED |
| DWC (Double Word Counter) | DWC0-DWC1216 (step 32) | 39 | Read | ✅ PASSED |
| DRT (Double Retentive Timer) | DRT0-DRT992 (step 32) | 32 | Read | ✅ PASSED |
| DRC (Double Retentive Counter) | DRC0-DRC224 (step 32) | 8 | Read | ✅ PASSED |

### Device Type Coverage - FBs-Series (24 types)

| Type | Tested range | Addresses tested | Verification | Status |
| --- | --- | --- | --- | --- |
| X, Y | X0-X255, Y0-Y255 | 256 each | X read, Y read/write | ✅ PASSED |
| M | M0-M1911 | 1,912 | Read/Write | ✅ PASSED |
| S, T, C | S0-S999, T0-T255, C0-C255 | 1,000 / 256 / 256 | Read | ✅ PASSED |
| D | D0-D4095 | 4,096 | Read/Write | ✅ PASSED |
| R | R0-R3839, R3840-R3967, R5000-R8071 | 7,040 | Read/Write (R3840-3967 read only) | ✅ PASSED |
| F | F0-F8071 | 8,072 | Read/Write | ✅ PASSED |
| DD, DF, DR | DD0-DD4094, DF0-DF8070, DR (see below) | 4,095 / 8,071 / 7,038 | Read/Write (DR3839-3966 read only) | ✅ PASSED |
| WX, WY, WM, WS, WT, WC | step 8 | 32 / 32 / 239 / 125 / 32 / 32 | WY, WM read/write; others read | ✅ PASSED |
| DWX, DWY, DWM, DWS, DWT, DWC | step 16 | 16 / 16 / 120 / 62 / 16 / 16 | DWY, DWM read/write; others read | ✅ PASSED (DWM1904 volatile) |

RT, RC, DRT, DRC are not in the WinProladder table and are not tested on the FBs-Series.

### Data Type Coverage (6 types)

| Type | C Type | Size | Test |
| --- | --- | --- | --- |
| BIT | bool | 1 bit | ✅ |
| BYTE | uint8_t | 8 bits | ✅ |
| WORD | uint16_t | 16 bits | ✅ |
| INT | int16_t | 16 bits | ✅ |
| DWORD | uint32_t | 32 bits | ✅ |
| FLOAT | float | 32 bits | ✅ |

<a id="protocol-layer-tests"></a>

## PROTOCOL LAYER TESTS

### Test 1: Address Parser - All Device Types ✅

Purpose: Validate address string parsing for all 28 device types

Test Cases: 60+ address formats

Results: 60/60 PASSED (100%)

Example Output:

```text
[PASS] Address Parser - All Device Types
  Details: 60/60 addresses parsed correctly
```

### Test 2: CRC Calculation - CRC16-Modbus ✅

Purpose: Validate CRC16-Modbus checksum calculation

Test Cases: 5 test vectors

Results: 5/5 PASSED (100%)

### Test 3: Protocol Frame Building ✅

Purpose: Validate protocol frame construction

Test Cases: 11 frame types

Results: 11/11 PASSED (100%)

<a id="device-type-coverage-tests"></a>

## DEVICE TYPE COVERAGE TESTS

### Test 4-9: Bit Device Coverage ✅

Devices: X, Y, M, S, T, C

Test Cases: 1 per device

Results: 6/6 PASSED (100%)

### Test 10-20: 16-bit Register Coverage ✅

Devices: D, R, F, WX, WY, WM, WS, WT, WC, RT, RC

Test Cases: 1 per device

Results: 11/11 PASSED (100%)

### Test 21-31: 32-bit Register Coverage ✅

Devices: DD, DR, DF, DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC

Test Cases: 1 per device

Results: 11/11 PASSED (100%)

<a id="thread-safety-tests"></a>

## THREAD SAFETY TESTS

### Test 32: Concurrent Read/Write Operations ✅

Purpose: Verify API thread safety with multiple concurrent operations

Configuration:

- Thread Count: 4
- Operations per Thread: 50
- Total Operations: 200

Results: 200/200 PASSED (100%)

<a id="error-handling-tests"></a>

## ERROR HANDLING TESTS

### Test 33: Invalid Address Format ✅

Purpose: Validate rejection of malformed addresses

Test Cases:

- Invalid address formats: 7 tested

Results: 7/7 rejected correctly (100%)

### Test 34: Out of Range Address Detection ✅

Purpose: Verify boundary checking on address ranges

Results: 40/40 PASSED (100%)

### Test 35: Protocol Error Codes ✅

Purpose: Validate error code descriptions

Error Codes Tested: 8 error codes

Results: 8/8 PASSED (100%)

<a id="cc-api-tests"></a>

## C/C++ API TESTS

### Test 36: Device Type Enumerations (C++) ✅

Purpose: Validate C++ wrapper enumerations

Results: 28/28 PASSED (100%)

### Test 37: Extended Device Type Classification ✅

Purpose: Verify device type classification functions

Results: 5/5 PASSED (100%)

### Test 38: Data Type Conversions ✅

Purpose: Validate PlcValue type conversions

Results: 5/5 PASSED (100%)

### Detection Methods

| Method | Description |
| --- | --- |
| D0-D9 String | Reads model string from data registers |
| Feature Detection | Infers model from available features |
| Fallback | Uses feature summary if no model code found |

### Detection Flow

```text
Connect to PLC
    │
    ▼
Read System Status (CMD 40H)
    │
    ▼
Feature Detection
    │
    ├── D, R, F, 32-bit, WX, WY, WM, DD, DR, DF
    │
    ▼
Set Model in Reporter & Config
    │
    ▼
Report: "✅ Detected PLC Model: M-Series (Advanced)"
```

### Example Output

```text
Detecting PLC model...
    PLC is RUNNING
    D0 read successful: 77
    R0 read successful: 0
    F0 read successful: 0
    DD0 read successful: 0
    ✅ Detected PLC Model: M-Series (Advanced)
    ✅ Features: D:✓ R:✓ F:✓ 32-bit:✓ WX:✓ WY:✓ WM:✓
    ✅ Using PLC Model: M-Series (Advanced) for testing
```

<a id="how-to-run-tests"></a>

## HOW TO RUN TESTS

### Prerequisites

- C++17 compiler (MSVC 2019+, GCC 7+, Clang 5+)
- CMake 3.10+
- Windows/Linux/macOS
- (Optional) Fatek M-Series PLC (binary) or FBs-Series PLC (ASCII) for full range hardware tests

### Quick Start

Both programs are built from the `tests_full_coverage` CMake project. The protocol of the build is chosen with `FATEK_PROTOCOL`.

#### Windows (MSVC)

```powershell
# Navigate to test directory
cd Communication_API\tests_full_coverage

# Create build directory
mkdir build
cd build

# --- M-Series (binary) ---
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=BINARY
cmake --build . --config Release --target full_coverage_test

# --- FBs-Series (ASCII) ---
cmake .. -DCMAKE_BUILD_TYPE=Release -DFATEK_PROTOCOL=ASCII
cmake --build . --config Release --target ascii_full_coverage_test

# Navigate to output directory
cd bin\Release

# Run the test
.\full_coverage_test.exe
.\ascii_full_coverage_test.exe
```

### Command Line Options (full_coverage_test.exe / ascii_full_coverage_test.exe)

| Option | Description |
| --- | --- |
| --core, -c | Run Core SDK Self-Test (No hardware required) |
| --hardware, -h | Run Full Coverage Hardware Test (PLC required) |
| -t 1\|2\|3 | Connection type (1=Ethernet, 2=Serial, 3=USB) |
| -i IP | PLC IP address (default: 192.168.2.4) |
| -p PORT | PLC port (default: 501) |
| -c COM | COM port (default: COM3) |
| -b BAUD | Baud rate (default: 9600) |
| -v | Verbose output |
| -q | Quiet output |
| --help | Show help |

### Examples

Core SDK Self-Test (No hardware required):

```bash
full_coverage_test.exe --core
```

Full Range Hardware Test (Ethernet):

```bash
full_coverage_test.exe --hardware -t 1 -i 192.168.2.4 -p 501
```

Full Range Hardware Test (USB):

```bash
full_coverage_test.exe --hardware -t 3 -c COM3 -b 115200
```

Full Range Hardware Test (Serial):

```bash
full_coverage_test.exe --hardware -t 2 -c COM3 -b 9600
```

FBs-Series (ASCII) tests:

```bash
ascii_full_coverage_test.exe --core
ascii_full_coverage_test.exe --hardware
```

Interactive Mode:

```bash
full_coverage_test.exe
# Then select option 1 or 2 from menu
```

### Expected Output (M-Series, Ethernet)

```text
==============================================================================
  M-PLC COMMUNICATION SDK - FULL RANGE TEST REPORT
==============================================================================
  Generated:    Fri Nov 27 14:25:52 2026
  PLC Model:    M-Series (Advanced)
  SDK Version:  V1.2.0
==============================================================================

TEST CONFIGURATION:
  Connection Type: Ethernet
  PLC IP: 192.168.2.4
  PLC Port: 501
  Timeout: 3000 ms
  Verbose: YES

STATISTICS:
  Total Tests:     178067
  Passed:          167827
  Failed:          13
  Skipped:         10227
  Reserved:        0
  Pass Rate:       99.99%
  Actual Success:  94.25%
  Duration:        169m 52s

FAILED ADDRESSES BY DEVICE (with expected/actual/error):
--------------------------------------------------------------------------------
DR  (5 total):
  DR17152  expected=0xb2a16800  actual=0x0  error="Value mismatch: wrote 0xb2a16800 read 0x0"
  ...
R  (8 total):
  R17152  expected=0x4301  actual=0x0  error="Value mismatch: wrote 0x4301 read 0x0"
  ...
--------------------------------------------------------------------------------

SKIPPED ADDRESSES:
------------------------------------------------------------
DF: 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 (2560 total)
DR: 17153-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 (2555 total)
F: 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 (2560 total)
R: 17156-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 (2552 total)
------------------------------------------------------------
```

### Expected Output (FBs-Series, Ethernet)

```text
==============================================================================
  M-PLC COMMUNICATION SDK - ASCII PROTOCOL FULL RANGE TEST REPORT
==============================================================================
  PLC Model:    FBs-60MCT2-AC
  SDK Version:  V1.2.0
  Protocol:     ASCII (FBs Series)
==============================================================================

STATISTICS:
  Total Tests:     43086
  Passed:          43085
  Failed:          0
  Skipped:         0
  Reserved:        1
  Pass Rate:       100.00%
  Actual Success:  100.00%
  Duration:        23m 19s

RESERVED / PROTECTED - DETECTED AT RUN TIME (the PLC itself refused, ignored or changed the write):
--------------------------------------------------------------------------------
  DWM  VOLATILE          1904  (1)
         reason: value changes by itself (system-updated)
--------------------------------------------------------------------------------
```

<a id="test-report-format"></a>

## TEST REPORT FORMAT

### M-Series report: `test_report_M-Series (Advanced)_*.txt`

```text
==============================================================================
  M-PLC COMMUNICATION SDK - FULL RANGE TEST REPORT
==============================================================================
  Generated:    Fri Nov 27 14:25:52 2026
  PLC Model:    M-Series (Advanced)
  SDK Version:  V1.2.0
==============================================================================

TEST CONFIGURATION:
  Connection Type: Ethernet
  PLC IP: 192.168.2.4
  PLC Port: 501
  Timeout: 3000 ms
  Verbose: YES

STATISTICS:
  Total Tests:     178067
  Passed:          167827
  Failed:          13
  Skipped:         10227
  Reserved:        0
  Pass Rate:       99.99%
  Actual Success:  94.25%
  Duration:        169m 52s

DEVICE BREAKDOWN:
----------------------------------------------------------------------------------------------------
Device      Total     Passed    Failed    Skipped   Reserved  Status
----------------------------------------------------------------------------------------------------
C           1280      1280      0         0         0         SUPPORTED - PASS
D           8000      8000      0         0         0         SUPPORTED - PASS
DD          8000      8000      0         0         0         SUPPORTED - PASS
DF          32768     30208     0         2560      0         SUPPORTED - PASS
DR          39117     36557     5         2555      0         SUPPORTED - PARTIAL
DRC         8         8         0         0         0         SUPPORTED - PASS
DRT         32        32        0         0         0         SUPPORTED - PASS
DWC         39        39        0         0         0         SUPPORTED - PASS
DWM         285       285       0         0         0         SUPPORTED - PASS
DWS         96        96        0         0         0         SUPPORTED - PASS
DWT         31        31        0         0         0         SUPPORTED - PASS
DWX         31        31        0         0         0         SUPPORTED - PASS
DWY         31        31        0         0         0         SUPPORTED - PASS
F           32768     30208     0         2560      0         SUPPORTED - PASS
M           9120      9120      0         0         0         SUPPORTED - PASS
R           39120     36560     8         2552      0         SUPPORTED - PARTIAL
RC          65        65        0         0         0         SUPPORTED - PASS
RT          64        64        0         0         0         SUPPORTED - PASS
S           3104      3104      0         0         0         SUPPORTED - PASS
T           1024      1024      0         0         0         SUPPORTED - PASS
WC          80        80        0         0         0         SUPPORTED - PASS
WM          570       570       0         0         0         SUPPORTED - PASS
WS          194       194       0         0         0         SUPPORTED - PASS
WT          64        64        0         0         0         SUPPORTED - PASS
WX          64        64        0         0         0         SUPPORTED - PASS
WY          64        64        0         0         0         SUPPORTED - PASS
X           1024      1024      0         0         0         SUPPORTED - PASS
Y           1024      1024      0         0         0         SUPPORTED - PASS
----------------------------------------------------------------------------------------------------

FAILED ADDRESSES BY DEVICE (with expected/actual/error):
--------------------------------------------------------------------------------
DR  (5 total):
  DR17152  expected=0xb2a16800  actual=0x0  error="Value mismatch: wrote 0xb2a16800 read 0x0"
  DR21504  expected=0x2c5f6000  actual=0x0  error="Value mismatch: wrote 0x2c5f6000 read 0x0"
  DR21505  expected=0x3e93b678  actual=0x0  error="Value mismatch: wrote 0x3e93b678 read 0x0"
  DR21506  expected=0x50c80cf0  actual=0x0  error="Value mismatch: wrote 0x50c80cf0 read 0x0"
  DR21507  expected=0x62fc6368  actual=0x0  error="Value mismatch: wrote 0x62fc6368 read 0x0"

R  (8 total):
  R17152  expected=0x4301  actual=0x0  error="Value mismatch: wrote 0x4301 read 0x0"
  R17153  expected=0x4302  actual=0x0  error="Value mismatch: wrote 0x4302 read 0x0"
  R17154  expected=0x4303  actual=0x0  error="Value mismatch: wrote 0x4303 read 0x0"
  R17155  expected=0x4304  actual=0x0  error="Value mismatch: wrote 0x4304 read 0x0"
  R21504  expected=0x5401  actual=0x0  error="Value mismatch: wrote 0x5401 read 0x0"
  R21505  expected=0x5402  actual=0x0  error="Value mismatch: wrote 0x5402 read 0x0"
  R21506  expected=0x5403  actual=0x0  error="Value mismatch: wrote 0x5403 read 0x0"
  R21507  expected=0x5404  actual=0x0  error="Value mismatch: wrote 0x5404 read 0x0"

--------------------------------------------------------------------------------

SKIPPED ADDRESSES:
------------------------------------------------------------
DF: 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 (2560 total)
DR: 17153-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 (2555 total)
F: 17152-17663, 17920-18175, 19712-19967, 20992-21759, 22272-23039 (2560 total)
R: 17156-17663, 17920-18175, 19712-19967, 20992-21503, 21508-21759, 22272-23039 (2552 total)
------------------------------------------------------------


==============================================================================
```

Sections: TEST CONFIGURATION, STATISTICS, DEVICE BREAKDOWN, FAILED ADDRESSES BY DEVICE (expected / actual / error), SKIPPED ADDRESSES, and - only when addresses were marked reserved - RESERVED ADDRESSES (System Reserved).

### FBs-Series report: `ascii_test_report_*.txt`

```text
==============================================================================
  M-PLC COMMUNICATION SDK - ASCII PROTOCOL FULL RANGE TEST REPORT
==============================================================================
  PLC Model:    FBs-60MCT2-AC
  SDK Version:  V1.2.0
  Protocol:     ASCII (FBs Series)
==============================================================================

TEST CONFIGURATION:
  Connection Type: Ethernet
  COM Port: COM7
  Baud Rate: 9600
  PLC IP: 192.168.2.3
  PLC Port: 500
  Verbose: YES

STATISTICS:
  Total Tests:     43086
  Passed:          43085
  Failed:          0
  Skipped:         0
  Reserved:        1
  Pass Rate:       100.00%
  Actual Success:  100.00%
  Duration:        23m 19s

DEVICE BREAKDOWN:
----------------------------------------------------------------------------------------------------
Device      Total     Passed    Failed    Skipped   Reserved  Status
----------------------------------------------------------------------------------------------------
C           256       256       0         0         0         SUPPORTED - PASS
D           4096      4096      0         0         0         SUPPORTED - PASS
DD          4095      4095      0         0         0         SUPPORTED - PASS
DF          8071      8071      0         0         0         SUPPORTED - PASS
DR          7038      7038      0         0         0         SUPPORTED - PASS
DWC         16        16        0         0         0         SUPPORTED - PASS
DWM         120       119       0         0         1         SUPPORTED - PASS
DWS         62        62        0         0         0         SUPPORTED - PASS
DWT         16        16        0         0         0         SUPPORTED - PASS
DWX         16        16        0         0         0         SUPPORTED - PASS
DWY         16        16        0         0         0         SUPPORTED - PASS
F           8072      8072      0         0         0         SUPPORTED - PASS
M           1912      1912      0         0         0         SUPPORTED - PASS
R           7040      7040      0         0         0         SUPPORTED - PASS
S           1000      1000      0         0         0         SUPPORTED - PASS
T           256       256       0         0         0         SUPPORTED - PASS
WC          32        32        0         0         0         SUPPORTED - PASS
WM          239       239       0         0         0         SUPPORTED - PASS
WS          125       125       0         0         0         SUPPORTED - PASS
WT          32        32        0         0         0         SUPPORTED - PASS
WX          32        32        0         0         0         SUPPORTED - PASS
WY          32        32        0         0         0         SUPPORTED - PASS
X           256       256       0         0         0         SUPPORTED - PASS
Y           256       256       0         0         0         SUPPORTED - PASS
----------------------------------------------------------------------------------------------------


RESERVED / PROTECTED - DETECTED AT RUN TIME (the PLC itself refused, ignored or changed the write):
--------------------------------------------------------------------------------
  DWM  VOLATILE          1904  (1)
         reason: value changes by itself (system-updated)
--------------------------------------------------------------------------------

DOCUMENTED vs OBSERVED (ranges that are not plain read/write;
READ-OK = readable, write probe was not enabled):
--------------------------------------------------------------------------------
  X0-255  Input Contact
      documented: READ-ONLY   observed:  READ-OK=256
  S0-499  Step Relay (Non-Retentive)
      documented: UNVERIFIED   observed:  READ-OK=500
  S500-999  Step Relay (Retentive)
      documented: UNVERIFIED   observed:  READ-OK=500
  T0-49  Timer 0.01s
      documented: UNVERIFIED   observed:  READ-OK=50
  T50-199  Timer 0.1s
      documented: UNVERIFIED   observed:  READ-OK=150
  T200-255  Timer 1s
      documented: UNVERIFIED   observed:  READ-OK=56
  C0-139  Counter 16-bit (Retentive)
      documented: UNVERIFIED   observed:  READ-OK=140
  C140-199  Counter 16-bit (Non-Retentive)
      documented: UNVERIFIED   observed:  READ-OK=60
  C200-239  Counter 32-bit (Retentive)
      documented: UNVERIFIED   observed:  READ-OK=40
  C240-255  Counter 32-bit (Non-Retentive)
      documented: UNVERIFIED   observed:  READ-OK=16
  R3840-3903  Input Register
      documented: SYSTEM   observed:  READ-OK=64
  R3904-3967  Output Register
      documented: SYSTEM   observed:  READ-OK=64
  WX0-248  Word Input
      documented: READ-ONLY   observed:  READ-OK=32
  WS0-992  Word Step
      documented: UNVERIFIED   observed:  READ-OK=125
  WT0-248  Word Timer
      documented: UNVERIFIED   observed:  READ-OK=32
  WC0-248  Word Counter
      documented: UNVERIFIED   observed:  READ-OK=32
  DR3839-3903  Double over Input Register
      documented: SYSTEM   observed:  READ-OK=65
  DR3904-3966  Double over Output Register
      documented: SYSTEM   observed:  READ-OK=63
  DWX0-240  Double Word Input
      documented: READ-ONLY   observed:  READ-OK=16
  DWM1400-1911  Double Word Internal (Non-Retentive)
      documented: READ/WRITE   observed:  PASS=31  VOLATILE=1
  DWS0-984  Double Word Step
      documented: UNVERIFIED   observed:  READ-OK=62
  DWT0-240  Double Word Timer
      documented: UNVERIFIED   observed:  READ-OK=16
  DWC0-240  Double Word Counter
      documented: UNVERIFIED   observed:  READ-OK=16
--------------------------------------------------------------------------------

================================================================================
```

Sections: TEST CONFIGURATION, STATISTICS, DEVICE BREAKDOWN, RESERVED / PROTECTED (detected at run time), ABSENT / NOT ALLOCATED (only when the PLC rejects addresses), DOCUMENTED vs OBSERVED. `READ-OK` means the range was read successfully but the write probe was not enabled.

Known cosmetic point: the ASCII report prints `COM Port` and `Baud Rate` even when the connection type is Ethernet; only the IP/port lines apply.

<a id="troubleshooting"></a>

## TROUBLESHOOTING

### Common Issues and Solutions

| Issue | Solution |
| --- | --- |
| Connection fails | Verify PLC IP, port (501 binary, 500 ASCII), and network connection |
| All tests skipped | Check if PLC is in STOP mode |
| Many addresses skipped in the same address window | The PLC does not allocate that memory - see [Understanding Skipped and Failed Results](#understanding-results) |
| Failed: "Value mismatch: ... read 0x0" | The PLC accepted the write but does not retain it (unallocated or protected area). Repeat with the PLC in STOP; compare with the previous report |
| VOLATILE address | The location is changed by the PLC itself (special relay / system area). Check that the range table does not overlap a special area |
| Ethernet vs USB differences | DELAY_MS ensures consistent behavior |
| Emergency stop triggered | Do not write to special areas - they are excluded from the tables |

### Hardware Test Fails

Symptom: "Cannot connect to PLC"

Solution:

- Verify PLC IP: ping 192.168.2.4
- Check firewall allows port 501 (binary) / 500 (ASCII)
- Verify PLC is running and network is working
- Try loopback test first

### Skipped Addresses Reported

Symptom: "Write failed: Illegal format" / illegal address on specific addresses

Solution:

- The PLC itself rejected the address - it is not allocated in this PLC. This is not a communication failure
- Check the SKIPPED ADDRESSES (or ABSENT) section: contiguous ranges that start and end on 256-address boundaries point to unallocated memory pages
- Do not quote "Pass Rate" for these runs; quote "Actual Success" and the number of skipped addresses

### Ethernet vs USB Differences

Symptom: Different results between Ethernet and USB

Solution:

- DELAY_MS ensures consistent behavior
- Ethernet is faster, may need more delay
- USB is slower, may need less delay

## VERSION HISTORY

| Version | Date | Changes |
| --- | --- | --- |
| 1.2.0 | 2026-11-28 | ASCII full coverage test (FBs-Series), special relay / special register ranges excluded, range tables trimmed to measured limits, Input Register no longer tested, "Pass Rate" / "Actual Success" defined, skipped and failed addresses explained from the reports |
| 1.1.0 | 2026-11-14 | ASCII protocol (FBs-Series) integrated; protocol dispatch (BINARY/ASCII/COMBINED); alignment enforcement |
| 1.0.11 | 2026-09-04 | Reserved address handling, DELAY_MS implementation, DWM range correction, Ethernet/USB consistency, report enhancements |
| 1.0.10 | 2026-08-13 | Full coverage test using ethernet and usb |
| 1.0.9 | 2026-08-06 | Updated documentation |
| 1.0.8 | 2026-07-30 | Full range device testing for all 28 device types, Boundary/error condition tests, Error code verification, DLL exports documentation, Comprehensive test coverage expanded to 162 test cases |
| 1.0.7 | 2026-07-14 | Multi-thread test suite added, Auto-spaced 32-bit batch operations, USB COM port enumeration, Test reports folder, Documentation updates |
| 1.0.6 | 2026-07-09 | Pattern limit, Enhanced error handling, Cleaner folder structure, Updated documentation |
| 1.0.5 | 2026-06-26 | Complete API cleanup, removed ambiguous APIs, updated examples, added version info to all binaries |
| 1.0.3 | 2026-06-15 | Added USB communication, extended 32-bit devices (RT/RC), complete documentation |
| 1.0.2 | 2026-05-20 | Added serial communication support |
| 1.0.1 | 2026-05-10 | Initial release |

## CONTACT
Website: [https://www.fatek.com/en](https://www.fatek.com/en)

Generated: 2026-11-28

Version: 1.2.0