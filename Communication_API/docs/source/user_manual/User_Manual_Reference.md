# Reference Guide

**Version:** 1.2.0  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-09-04

## Table of Contents

1. [Connection Guide](#connection-guide)
   - [Ethernet Connection](#ethernet-connection)
   - [Serial Connection](#serial-connection)
   - [USB Connection](#usb-connection)
   - [Choosing a Protocol](#choosing-a-protocol)
2. [API Reference](#api-reference)
   - [Register Operations](#register-operations)
   - [Discrete Operations](#discrete-operations)
   - [PLC Control](#plc-control)
   - [Random Access](#random-access)
3. [Tools & Utilities](#tools--utilities)
   - [Interactive Test Tool](#interactive-test-tool)
   - [Qt Debug Tool](#qt-debug-tool)
   - [Full Coverage Test Suites](#full-coverage-test-suites)
4. [Example Programs](#example-programs)
5. [Troubleshooting](#troubleshooting)
6. [FAQs](#faqs)
7. [Support & Resources](#support--resources)
8. [Version History](#version-history)

---

## Example Programs
> **💡 Note:** All example source files are installed with the SDK.
```text
Binary:   C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/
ASCII:    C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/
```
--- 

## Connection Guide

### Choosing a Protocol

| PLC Family | Protocol | Installer | Wire format |
|---|---|---|---|
| M-Series | Binary (`packet_maker`) | `MPlcSDK_Binary_Setup_V1.2.0.exe` | Binary frames + CRC16-Modbus |
| FBs-Series | ASCII (`ascii_protocol`) | `FBsSDK_ASCII_Setup_V1.2.0.exe` | `STX…ETX` + LRC |

Protocol is fixed at compile time (`-DFATEK_PROTOCOL=BINARY|ASCII|COMBINED`). COMBINED builds allow runtime selection via `plc_client_set_protocol()` (C), `Client::setProtocol()` (C++), `client.set_protocol()` (Python), `PlcClient.SetProtocol()` (C#).

### Connection Defaults per Protocol

| Setting | Binary (M-Series) | ASCII (FBs-Series) |
|---|---|---|
| Default Ethernet port | 501 | 500 |
| Default Serial baud | 9600 | 9600 |
| Default Serial data bits | 8 | 7 |
| Default Serial stop bits | 1 | 1 |
| Default Serial parity | `N` | `E` |
| Alignment `WX`/`WY`/`WM` stride | 16 | 8 |
| Alignment `DWX`/`DWY`/`DWM` stride | 32 | 16 |

### Ethernet Connection

#### Default Settings

- **IP Address:** 192.168.2.4 (set in PLC)
- **Port:** 501 (binary), 500 (ASCII)
- **Timeout:** 3000ms

#### C API

```c
ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

plc_client_connect(client, &params);
```

#### C++ API

```cpp
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
client.connect(params);
```

#### Python API

```python
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
client.connect(params)
```

#### C# API

```csharp
var params = new ConnectionParams();
params.ipAddress = "192.168.2.4";
params.port = 501;
client.Connect(params);
```

---

### Serial Connection
- **When to use**: You have a serial (RS-232/485) connection to the PLC.
> ⚠️ IMPORTANT: Serial requires a USB-to-Serial adapter

#### Default Settings

| Protocol | Port | Baud | Data | Stop | Parity |
|---|---|---|---|---|---|
| Binary (M-Series) | COM3 | 9600 | 8 | 1 | N |
| ASCII (FBs-Series) | COM7 | 9600 | 7 | 1 | E |

#### C API

**Binary:**

```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM3");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';

plc_client_connect_ex(client, &params);
```

**ASCII (COMBINED build):**

```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM7");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 7;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'E';
#if FATEK_HAS_BOTH_PROTOCOLS
    params.protocol = PROTOCOL_ASCII;
#endif

plc_client_connect_ex(client, &params);
```

#### C++ API

```cpp
MPlc::ExtendedConnectionParams params;
params.type = MPlc::ConnectionType::SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM7";
params.serial.baudRate = 9600;
params.serial.dataBits = 7;
params.serial.stopBits = 1;
params.serial.parity = 'E';

client.connectEx(params);
```

#### Python API

```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.SERIAL
params.serial.port_name = "COM7"
params.serial.baud_rate = 9600
params.serial.data_bits = 7
params.serial.stop_bits = 1
params.serial.parity = 'E'
client.connect_ex(params)
```

---

### USB Connection

USB uses the same connection as Serial but with `CONNECTION_USB` type and automatic device enumeration.

#### C API

```c
ExtendedConnectionParams params;
memset(&params, 0, sizeof(params));
params.type = CONNECTION_USB;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
strcpy(params.connection.serial.portName, "COM5");  // USB COM port
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';

plc_client_connect_ex(client, &params);
```

---

## API Reference

### Register Operations

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Read 16-bit** | `plc_client_read_string("D100", &value)` | `readUInt16("D100")` | `read_uint16_str("D100")` | `ReadUInt16("D100")` |
| **Write 16-bit** | `plc_client_write_string("D200", 12345)` | `writeUInt16("D200", 12345)` | `write_uint16_str("D200", 12345)` | `WriteUInt16("D200", 12345)` |
| **Read 32-bit** | `plc_client_read_string("DD100", &value)` | `readUInt32("DD100")` | `read_uint32_str("DD100")` | `ReadUInt32("DD100")` |
| **Write 32-bit** | `plc_client_write_string("DD200", 0x12345678)` | `writeUInt32("DD200", 0x12345678)` | `write_uint32_str("DD200", 0x12345678)` | `WriteUInt32("DD200", 0x12345678)` |
| **Read Float** | `plc_client_read_typed("DR100", DATA_TYPE_FLOAT, &value)` | `readFloat("DR100")` | `read_float_str("DR100")` | `ReadFloat("DR100")` |
| **Write Float** | `plc_client_write_typed("DR200", DATA_TYPE_FLOAT, &value)` | `writeFloat("DR200", 123.456)` | `write_float_str("DR200", 123.456)` | `WriteFloat("DR200", 123.456)` |

---

### Discrete Operations

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Read Bit** | `plc_client_read_discrete_single(0x58, 0, &value)` | `readBit("X0")` | `read_bit_str("X0")` | `ReadBit("X0")` |
| **Write Bit** | `plc_client_write_discrete_single(0x59, 10, 1)` | `writeBit("Y10", true)` | `write_bit_str("Y10", True)` | `WriteBit("Y10", true)` |

---

### PLC Control

| Operation | C API | C++ API | Python | C# |
|-----------|-------|---------|--------|-----|
| **Get Status** | `plc_client_get_system_status(client, &status)` | `getSystemStatus()` | `get_system_status()` | `GetSystemStatus()` |
| **RUN PLC** | `plc_client_set_run_stop(client, 1)` | `setRunStop(true)` | `set_run_stop(True)` | `SetRunStop(true)` |
| **STOP PLC** | `plc_client_set_run_stop(client, 0)` | `setRunStop(false)` | `set_run_stop(False)` | `SetRunStop(false)` |

---

### Random Access

Read multiple types in one request.

#### C API

```c
RandomReadItem items[3];
items[0] = (RandomReadItem){0x44, 100, 0};    // D100
items[1] = (RandomReadItem){0x4D, 50, 1};     // M50
items[2] = (RandomReadItem){0x4444, 200, 0};  // DD200

RandomReadResult results[3];
plc_client_random_read(client, items, 3, results);
```

**Note:** in ASCII builds, `plc_client_random_read()` expands to one frame per item (CMD 44H/46H). Result layout unchanged.

---

## Tools & Utilities

### Interactive Test Tool

The Interactive Test Tool (`mplc_interactive_test_CLI.exe`) is a command-line utility that lets you test all SDK functionality interactively.

**Location:**

- Binary: `C:\Program Files\MPlcSDK_Binary_V1.2.0\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe`
- ASCII: `C:\Program Files\MPlcSDK_ASCII_V1.2.0\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe`

#### How to Use

1. Open Command Prompt
2. Navigate to the tools folder or run from Start Menu
3. Follow the on-screen menu

#### Features

- Connect via Ethernet, Serial, or USB
- Read/Write 16-bit and 32-bit registers
- Read/Write Float values (IEEE 754)
- Batch operations
- Discrete I/O operations
- PLC RUN/STOP control
- Random mixed access
- Loopback test
- Comprehensive test suite

#### Menu Overview

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    M-PLC SDK - COMPLETE INTERACTIVE TEST                    │
├─────────────────────────────────────────────────────────────────────────────┤
│  1. Connect to PLC               │  7. Read 32-bit Register                 │
│  2. Disconnect from PLC          │  8. Write 32-bit Register                │
│  3. Read 16-bit Register         │  9. Batch Read 32-bit                    │
│  4. Write 16-bit Register        │ 10. Batch Write 32-bit                   │
│  5. Batch Read 16-bit            │ 11. Read Float                           │
│  6. Batch Write 16-bit           │ 12. Write Float                          │
└─────────────────────────────────────────────────────────────────────────────┘
.... and more
```

---

### Qt Debug Tool

The Qt Debug Tool (`MPlcDebugTool.exe`) is a graphical utility with 7 tabs for testing all SDK functionality. It auto-detects which protocol DLL is present next to `client_lib.dll` at load time.

**Location:**

- Binary: `C:\Program Files\MPlcSDK_Binary_V1.2.0\M_PLC_Debug_tools\MPlcDebugTool.exe`
- ASCII: `C:\Program Files\MPlcSDK_ASCII_V1.2.0\M_PLC_Debug_tools\MPlcDebugTool.exe`

**Launch via:** Start Menu → M-PLC SDK → Debug Tool

#### Tabs Overview

| Tab | Features |
|-----|----------|
| **Connection** | Ethernet/Serial/USB connection configuration |
| **Registers** | Read/Write single/batch registers (16-bit, 32-bit, Float) |
| **Discrete** | Read/Write discrete I/O with LED indicators |
| **Control** | PLC RUN/STOP, System Status, Single Discrete Control |
| **Random** | Random mixed read/write with dynamic items |
| **Diagnostics** | Loopback test, Enable status read |
| **Log** | Real-time logging with save to file |

**Status Bar Feedback*:

-   ✅ Green: Operation successful
-   ❌ Red: Operation failed
-   ℹ️ Blue: Information message
-   Messages auto-clear after 1.5 seconds

#### Quick Test Guide

1. Launch `MPlcDebugTool.exe`
2. Go to **Connection** tab
3. Select connection type (Ethernet/Serial/USB)
4. Enter PLC IP (e.g., `192.168.2.4`) or COM port
5. Click **Connect**
6. Go to **Registers** tab
7. Enter address `100` and click **Read**
8. You should see the value!

---

### Full Coverage Test Suites

Two hardware sweep suites for end-to-end validation:

| Test | Binary / ASCII | Location |
|------|----------------|----------|
| **full_coverage_test.exe** | Binary (M-Series) | `tests_full_coverage/build/bin/Release/` |
| **ascii_full_coverage_test.exe** | ASCII (FBs-Series) | `tests_full_coverage/build/bin/Release/` |

Build commands:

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

See `tests/ascii_full_coverage_test` and `tests/full_coverage_test` for full documentation.

---

### C Examples — Binary

| Example | Description | Location |
|---------|-------------|----------|
| **basic_read.c** | Read registers from PLC | `MPLC_examples/c/` |
| **basic_write.c** | Write registers to PLC | `MPLC_examples/c/` |
| **batch_operations.c** | Batch operations | `MPLC_examples/c/` |
| **discrete_operations.c** | Discrete I/O operations | `MPLC_examples/c/` |
| **random_access.c** | Random mixed access | `MPLC_examples/c/` |
| **plc_control.c** | PLC control commands | `MPLC_examples/c/` |
| **loopback_test.c** | Communication test | `MPLC_examples/c/` |
| **mplc_interactive_test_CLI.c** | Interactive test program | `MPLC_examples/c/` |

### C Examples — ASCII

| Example | Description | Location |
|---------|-------------|----------|
| **ascii_basic_read.c** | Read a register over ASCII | `ASCII_examples/c/` |
| **ascii_basic_write.c** | Write a register over ASCII | `ASCII_examples/c/` |
| **ascii_discrete.c** | Discrete I/O over ASCII | `ASCII_examples/c/` |
| **ascii_loopback.c** | Loopback over ASCII | `ASCII_examples/c/` |

### C++ Examples

| Example | Description | Location |
|---------|-------------|----------|
| **cpp_example.cpp** | Modern C++ with RAII | `MPLC_examples/cpp/` |
| **cpp_callbacks_example.cpp** | Lambda callbacks and subscriptions | `MPLC_examples/cpp/` |
| **ascii_cpp_example.cpp** | ASCII protocol C++ example | `ASCII_examples/cpp/` |

### Python Examples

| Example | Description | Location |
|---------|-------------|----------|
| **python_example.py** | Python bindings example | `MPLC_examples/python/` (or `ASCII_examples/python/`) |

### C# Examples

| Example | Description | Location |
|---------|-------------|----------|
| **Program.cs** | C# .NET example | `MPLC_examples/csharp/` (or `ASCII_examples/csharp/`) |

---

## Troubleshooting

### Connection Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Connection timeout | Wrong IP address | Verify PLC IP in UperLogic (M) / WinProladder (FBs) |
| Connection timeout | Wrong port | 501 for binary, 500 for ASCII |
| Connection timeout | Cable disconnected | Check Ethernet connection |
| Connection timeout | Firewall blocking | Allow port in Windows Firewall |
| COM port not found | Wrong COM port | Check Device Manager |
| USB device not found | Driver issues | Install USB-to-Serial drivers |
| Garbled ASCII responses | Data bits / parity mismatch | FBs default is 9600 7E1 — set `dataBits=7`, `parity='E'` |
| No response after RUN command | Wrong protocol | Verify `client->protocol` (COMBINED) or rebuild for correct protocol |

### Read/Write Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Illegal address error | Address out of range | Check device type address range |
| Illegal value error | Value out of range | Check value range for device |
| No response | PLC in STOP mode | Set PLC to RUN |
| No response | Connection lost | Reconnect and retry |
| "Address not aligned for device 0x.." | `WX`/`WY`/`WM`/`DWX`/`DWY`/`DWM` misaligned | Use a multiple of 16 (binary) / 8 (ASCII) for word overlays, 32 / 16 for double-word |

### Common Error Codes

| Error Code | Description | Solution |
|------------|-------------|----------|
| **0x00** | No error | Success |
| **0x02** | Illegal value | Check value range |
| **0x04** | Illegal format | Check command format |
| **0x05** | Checksum error | Check CRC / LRC calculation |
| **0x06** | ID mismatch | Check PLC ID |
| **0x07** | Syntax error | Check PLC program |
| **0x09** | Function not supported | Check command support |
| **0x0A** | Illegal address | Check address range |

In ASCII builds, the FATEK character codes (`'0'`, `'2'`, `'4'`, `'5'`, `'6'`, `'7'`, `'9'`, `'A'`) are translated internally to the numeric codes above by the C library.

### Common Error Scenarios

#### Scenario 1: DD500 shows 0x1234AABB
```
Cause: You wrote DD500, DD501, DD502 individually (they overlap)
Solution: Use batch write: plc_client_write_registers_32(..., 500, 3, values)
```

#### Scenario 2: Serial shows "Connected" but no response

```
Cause: Your adapter is USB-to-Ethernet, not USB-to-Serial
Solution: Use Ethernet connection or get a USB-to-Serial adapter
```

#### Scenario 3: Y10 turns ON but immediately turns OFF

```
Cause: PLC ladder program is writing to Y10
Solution: Use M (internal) bit for testing, or STOP the PLC first
```
---

## FAQs

### Q1: What PLC models are supported?

**A:** The SDK supports all Fatek M-Series PLCs (binary protocol) and FBs-Series PLCs (ASCII protocol). Examples:

- M Series — binary
- FBs Series — ASCII

---

### Q2: Do I need to install any additional software?

**A:** No. The SDK has **zero external dependencies**. Everything is included in the installer.

---

### Q3: Can I use this SDK in commercial applications?

**A:** Yes. The SDK is licensed for commercial use. See the license agreement for details.

---

### Q4: How do I find my PLC's IP address?

**A:** Use UperLogic (M-Series) or WinProladder (FBs-Series) to check the PLC's communication settings. The default IP is `192.168.2.4` with port `501` (binary) / `500` (ASCII).

---

### Q5: What is the default station ID?

**A:** The default station ID is `1` for both protocols.

---

### Q6: How do I read a Float value?

**A:** Use the typed read functions:

```c
float value;
plc_client_read_typed(client, "DR100", DATA_TYPE_FLOAT, &value);
```

Or in C++:

```cpp
float value = client.readFloat("DR100");
```

The ASCII wire semantics (`NUM=01` on the literal `DRn` address vs `NUM=02` on binary) are handled internally — no code change needed.

---

### Q7: How do I convert a Float value to a DWord?

**A:** Float values are stored as IEEE 754 32-bit floats. You can read the raw value:

```cpp
uint32_t raw = client.readUInt32("DR100");  // Raw hex value
float value = client.readFloat("DR100");    // Interpreted as float
```

---

### Q8: Is the SDK thread-safe?

**A:** Yes. All API functions are **thread-safe** with internal mutex protection.

---

### Q9: Can I connect to multiple PLCs simultaneously?

**A:** Yes. Create a separate client instance for each PLC connection.

---

### Q10: Can I use both binary and ASCII in one program?

**A:** Only in a **COMBINED** build. In COMBINED builds call `plc_client_set_protocol()` (or `setProtocol()` in C++) before each operation group. In single-protocol builds, the protocol is fixed at compile time.

---

### Q11: Where can I find more examples?

**A:** All examples are installed to:

```text
C:\Program Files\MPlcSDK_Binary_V1.2.0\MPLC_examples\
C:\Program Files\MPlcSDK_ASCII_V1.2.0\ASCII_examples\
```

---

## Support & Resources

### Documentation

Full documentation is available at:
```text
- C:\Program Files\MPlcSDK_Binary_V1.2.0\docs\index.html
- C:\Program Files\MPlcSDK_ASCII_V1.2.0\docs\index.html
- Start Menu → M-PLC SDK → Documentation
```

### Technical Support

- **Email:** support@fatek.com
- **Website:** https://fatek.com
- **Documentation:** [`Full Documentation`](https://www.fatek.com/en/download.php)

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| **1.1.0** | 2026-11-28 | ASCII protocol (FBs-Series) fully integrated; protocol dispatch (BINARY/ASCII/COMBINED); runtime protocol selection; alignment enforcement; ASCII full-coverage test suite; unified protocol-aware documentation |
| **1.0.11** | 2026-09-04 | Full coverage test using ethernet and usb |
| **1.0.10** | 2026-08-13 | Added FULL RANGE testing for all 28 device types |
| **1.0.9** | 2026-08-06 |updated the documentation|
| **1.0.8** | 2026-07-30 |Full range device testing for all 28 device types, Boundary/error condition tests, Error code verification, DLL exports documentation, Comprehensive test coverage expanded to 162 test cases|
| **1.0.7** | 2026-07-14 |Multi-thread test suite added, Auto-spaced 32-bit batch operations, USB COM port enumeration, Test reports folder, Documentation updates|
| **1.0.6** | 2026-07-09 | pattern limit, Enhanced error handling, Cleaner folder structure, Updated documentation |
| **1.0.5** | 2026-06-26 | Complete API cleanup, removed ambiguous APIs, updated examples, added version info to all binaries |
| **1.0.3** | 2026-06-15 | Added USB communication, extended 32-bit devices (RT/RC), complete documentation |
| **1.0.2** | 2026-05-20 | Added serial communication support |
| **1.0.1** | 2026-05-10 | Initial release |
---

## Copyright & License

**Fatek Communication SDK - Version 1.2.0**

**Last Updated:** 2026-11-28 

Copyright © 2026 Fatek Automation Corporation. All rights reserved.