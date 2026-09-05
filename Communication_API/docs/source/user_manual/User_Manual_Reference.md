# Reference Guide

**Version:** 1.0.11  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-09-04

## Table of Contents

1. [Connection Guide](#connection-guide)
   - [Ethernet Connection](#ethernet-connection)
   - [Serial Connection](#serial-connection)
   - [USB Connection](#usb-connection)
2. [API Reference](#api-reference)
   - [Register Operations](#register-operations)
   - [Discrete Operations](#discrete-operations)
   - [PLC Control](#plc-control)
   - [Random Access](#random-access)
3. [Tools & Utilities](#tools--utilities)
   - [Interactive Test Tool](#interactive-test-tool)
   - [Qt Debug Tool](#qt-debug-tool)
4. [Example Programs](#example-programs)
5. [Troubleshooting](#troubleshooting)
6. [FAQs](#faqs)
7. [Support & Resources](#support--resources)
8. [Version History](#version-history)

---

## Connection Guide

### Ethernet Connection

#### Default Settings

- **IP Address:** 192.168.2.4 (set in PLC)
- **Port:** 501 (default Fatek port)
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

- **Port:** COM3 (change to your COM port)
- **Baud Rate:** 9600
- **Data Bits:** 8
- **Stop Bits:** 1
- **Parity:** None

#### C API

```c
ExtendedConnectionParams params;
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

#### C++ API

```cpp
MPlc::ExtendedConnectionParams params;
params.type = MPlc::ConnectionType::SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM3";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';

client.connectEx(params);
```

#### Python API

```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.SERIAL
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'
client.connect_ex(params)
```

---

### USB Connection

USB uses the same connection as Serial but with `CONNECTION_USB` type and automatic device enumeration.

#### C API

```c
ExtendedConnectionParams params;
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

---

## Tools & Utilities

### Interactive Test Tool

The Interactive Test Tool (`mplc_interactive_test_CLI.exe`) is a command-line utility that lets you test all SDK functionality interactively.

**Location:** `C:\Program Files\MPlcSDK_V1.0.11\M_PLC_Debug_tools\mplc_interactive_test_CLI.exe`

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

The Qt Debug Tool `(`MPlcDebugTool.exe`)` is a graphical utility with 7 tabs for testing all SDK functionality.

**Location:** `C:\Program Files\MPlcSDK_V1.0.11\M_PLC_Debug_tools\MPlcDebugTool.exe`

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

## Example Programs

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.11/MPLC_examples/)
```

### C Examples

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

### C++ Examples

| Example | Description | Location |
|---------|-------------|----------|
| **cpp_example.cpp** | Modern C++ with RAII | `MPLC_examples/cpp/` |
| **cpp_callbacks_example.cpp** | Lambda callbacks and subscriptions | `MPLC_examples/cpp/` |

### Python Examples

| Example | Description | Location |
|---------|-------------|----------|
| **python_example.py** | Python bindings example | `MPLC_examples/python/` |

### C# Examples

| Example | Description | Location |
|---------|-------------|----------|
| **Program.cs** | C# .NET example | `MPLC_examples/csharp/` |

---

## Troubleshooting

### Connection Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Connection timeout | Wrong IP address | Verify PLC IP in UperLogic |
| Connection timeout | Wrong port | Check PLC communication port (default 501) |
| Connection timeout | Cable disconnected | Check Ethernet connection |
| Connection timeout | Firewall blocking | Allow port in Windows Firewall |
| COM port not found | Wrong COM port | Check Device Manager |
| USB device not found | Driver issues | Install USB-to-Serial drivers |

### Read/Write Issues

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| Illegal address error | Address out of range | Check device type address range |
| Illegal value error | Value out of range | Check value range for device |
| No response | PLC in STOP mode | Set PLC to RUN |
| No response | Connection lost | Reconnect and retry |

### Common Error Codes

| Error Code | Description | Solution |
|------------|-------------|----------|
| **0x00** | No error | Success |
| **0x02** | Illegal value | Check value range |
| **0x04** | Illegal format | Check command format |
| **0x05** | Checksum error | Check CRC calculation |
| **0x06** | ID mismatch | Check PLC ID |
| **0x07** | Syntax error | Check PLC program |
| **0x09** | Function not supported | Check command support |
| **0x0A** | Illegal address | Check address range |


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

**A:** The SDK supports all Fatek M-Series PLCs including:

- M Series
- FB's Series

---

### Q2: Do I need to install any additional software?

**A:** No. The SDK has **zero external dependencies**. Everything is included in the installer.

---

### Q3: Can I use this SDK in commercial applications?

**A:** Yes. The SDK is licensed for commercial use. See the license agreement for details.

---

### Q4: How do I find my PLC's IP address?

**A:** Use UperLogic software to check the PLC's communication settings. The default IP is `192.168.2.4` with port `501`.

---

### Q5: What is the default station ID?

**A:** The default station ID is `1`.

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

### Q10: Where can I find more examples?

**A:** All examples are installed to:

```
C:\Program Files\MPlcSDK_V1.0.11\MPLC_examples\
```

---

## Support & Resources

### Documentation

Full documentation is available at:
```
- `C:\Program Files\MPlcSDK_V1.0.11\docs\index.html`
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

**M-PLC Communication SDK - Version 1.0.11**

**Last Updated:** 2026-09-04 

Copyright © 2026 Fatek Automation Corporation. All rights reserved.