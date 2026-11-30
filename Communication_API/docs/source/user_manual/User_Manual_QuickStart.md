# Quick Start Guide

**Version:** 1.2.0  
**Company:** Fatek Automation Corporation  
**Last Updated:** 2026-11-28

## Table of Contents

1. [Quick Start Guide](#quick-start-guide)
   - [C API](#quick-start-c-api)
   - [C++ API](#quick-start-cpp-api)
   - [Python API](#quick-start-python-api)
   - [C# API](#quick-start-csharp-api)
2. [Your First Program](#your-first-program)
3. [Understanding Device Types](#understanding-device-types)
4. [Choosing a Protocol](#choosing-a-protocol)

---
## Choosing a Protocol

Two PLC families, two protocols, one API:

| Family | Protocol | Checksum | Installer |
|---|---|---|---|
| M-Series | Binary | CRC16-Modbus | `MPlcSDK_Binary_Setup_V1.2.0.exe` |
| FBs-Series | ASCII | LRC (sum mod 256) | `FBsSDK_ASCII_Setup_V1.2.0.exe` |

Both SDKs install the same `plc_client.h` / `plc_client.dll` shape — the protocol is selected by the installer you run (or by `-DFATEK_PROTOCOL=` if you build from source). The API calls look identical; only the connection defaults differ:

| Setting | Binary (M-Series) | ASCII (FBs-Series) |
|---|---|---|
| Ethernet port | 501 | 500 |
| Serial data bits | 8 | 7 |
| Serial parity | N | E |
| Serial stop bits | 1 | 1 |
| Serial baud rate | 9600 | 9600 |
| Alignment stride for `WX`/`WY`/`WM` | 16 | 8 |
| Alignment stride for `DWX`/`DWY`/`DWM` | 32 | 16 |

The wrapper convenience methods use the right defaults automatically:
- `connectSerial(port)` → `9600 7E1` (FBs / ASCII)
- `connectEthernet(ip)` → port `500` for both

For M-Series binary over serial, pass `8, 1, 'N'` explicitly.

---

## Quick Start Guide

### [`Quick Start C API`](../client_lib/client_lib.md)

#### Step 1: Include the Header

```c
#include "plc_client.h"
```

#### Step 2: [`Create and Connect Client`](../client_lib/plc_client.md#plc_client_create)

```c
PlcClient* client = plc_client_create();

ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

if (plc_client_connect(client, &params) == 0) {
    printf("Connected to PLC!\n");
}
```

#### Step 3: [`Read a Register (D100)`](../client_lib/plc_client.md#plc_client_read_string)

```c
uint32_t value;
if (plc_client_read_string(client, "D100", &value) == 0) {
    printf("D100 = %u\n", value);
}
```

#### Step 4: [`Write a Register (D200)`](../client_lib/plc_client.md#plc_client_write_string)

```c
if (plc_client_write_string(client, "D200", 12345) == 0) {
    printf("D200 = 12345 written\n");
}
```

#### Step 5: [`Disconnect and Cleanup`](../client_lib/plc_client.md#plc_client_disconnect)

```c
plc_client_disconnect(client);
plc_client_destroy(client);
```

#### Complete C Example (binary / M-Series)
```c
#include <stdio.h>
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();

    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;

    if (plc_client_connect(client, &params) == 0) {
        uint32_t value;
        plc_client_read_string(client, "D100", &value);
        printf("D100 = %u\n", value);
        plc_client_disconnect(client);
    }

    plc_client_destroy(client);
    return 0;
}
```

#### Complete C Example (ASCII / FBs-Series over serial)
```c
#include <stdio.h>
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();

    /* FBs-Series defaults: COM7, 9600, 7E1, station 1 */
    if (plc_client_connect_serial(client, "COM7", 9600, 7, 1, 'E', 1, 3000) == 0) {
        uint32_t value;
        plc_client_read_string(client, "D100", &value);
        printf("D100 = %u\n", value);
        plc_client_disconnect(client);
    }

    plc_client_destroy(client);
    return 0;
}
```
---

### [`Quick Start Cpp API`](../cpp_wrapper/MPlcClient.md)
#### Step 1: Include the Header

```cpp
#include "MPlcClient.hpp"
```

#### Step 2: [`Create and Connect Client`](../cpp_wrapper/MPlcClient.md#connect)
```cpp
MPlc::Client client;
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
client.connect(params);
```

#### Step 3: [`Read a Register`](../cpp_wrapper/MPlcClient.md#readuint16)

```cpp
uint16_t value = client.readUInt16("D100");
std::cout << "D100 = " << value << std::endl;
```

#### Step 4: [`Write a Register`](../cpp_wrapper/MPlcClient.md#writeuint16)

```cpp
client.writeUInt16("D200", 12345);
```

#### Step 5: [`Using Callbacks (Monitoring)`](../cpp_wrapper/MPlcClient.md#subscriberegisterex)

```cpp
auto handle = client.subscribeRegisterEx(0x44, 100,
    [](const std::string& addr, uint32_t val) {
        std::cout << addr << " changed to: " << val << std::endl;
    }, 500);
```

#### Complete C++ Example

```cpp
#include <iostream>
#include "MPlcClient.hpp"

int main() {
    try {
        MPlc::Client client;
        MPlc::ConnectionParams params;
        params.ipAddress = "192.168.2.4";
        client.connect(params);

        uint16_t value = client.readUInt16("D100");
        std::cout << "D100 = " << value << std::endl;

        client.disconnect();
    } catch (const MPlc::PlcException& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return 0;
}
```

---

### [`Quick Start Python API`](../python_binding/mplc_bindings.md)

#### Step 1: Import the Module

```python
import mplc
```

#### Step 2: [`Create and Connect Client`](../python_binding/mplc_bindings.md#connect)

```python
client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
client.connect(params)
```

#### Step 3: [`Read a Register`](../python_binding/mplc_bindings.md#read_uint16_str)

```python
value = client.read_uint16_str("D100")
print(f"D100 = {value}")
```

#### Step 4: [`Write a Register`](../python_binding/mplc_bindings.md#write_uint16_str)

```python
client.write_uint16_str("D200", 12345)
```

#### Complete Python Example

```python
import mplc

client = mplc.Client()
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"

try:
    client.connect(params)
    value = client.read_uint16_str("D100")
    print(f"D100 = {value}")
    client.disconnect()
except mplc.PlcException as e:
    print(f"Error: {e}")
```

---

### [`Quick Start Csharp API`](../csharp_binding/csharp_MPlcClient.md)

#### Step 1: Add Using Directive

```csharp
using MPlc;
```

#### Step 2: [`Create and Connect Client`](../csharp_binding/csharp_MPlcClient.md#connect)

```csharp
var client = new PlcClient();
var params = new ConnectionParams();
params.ipAddress = "192.168.2.4";
params.port = 501;
client.Connect(params);
```

#### Step 3: [`Read a Register`](../csharp_binding/csharp_MPlcClient.md#readuint16_str)

```csharp
ushort value = client.ReadUInt16("D100");
Console.WriteLine($"D100 = {value}");
```

#### Step 4: [`Write a Register`](../csharp_binding/csharp_MPlcClient.md#writeuint16_str)

```csharp
client.WriteUInt16("D200", 12345);
```

#### Complete C# Example

```csharp
using MPlc;
using System;

class Program {
    static void Main() {
        using (var client = new PlcClient()) {
            var params = new ConnectionParams();
            params.ipAddress = "192.168.2.4";

            try {
                client.Connect(params);
                ushort value = client.ReadUInt16("D100");
                Console.WriteLine($"D100 = {value}");
                client.Disconnect();
            } catch (Exception ex) {
                Console.WriteLine($"Error: {ex.Message}");
            }
        }
    }
}
```

## Your First Program

### Scenario
You want to read the value of register **D100** from the PLC at IP **192.168.2.4** and print it.

### Step-by-Step

#### Step 1: Set Up Your Project

**Visual Studio (Windows):**
1. Create a new C++ Console Application
2. Project → Properties → C/C++ → General → Additional Include Directories
   - Add: `C:\Program Files\MPlcSDK_V1.0.11\include`
3. Project → Properties → Linker → General → Additional Library Directories
   - Add: `C:\Program Files\MPlcSDK_V1.0.11\library`
4. Project → Properties → Linker → Input → Additional Dependencies
   - Add: `client_lib.lib`

```c
#include <stdio.h>
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();
    if (!client) {
        printf("Failed to create client\n");
        return 1;
    }

    ConnectionParams params;
    params.ipAddress = "192.168.2.4";
    params.port = 501;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;

    if (plc_client_connect(client, &params) != 0) {
        printf("Connection failed: %s\n", plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }
    printf("✅ Connected to PLC!\n");

    uint32_t value;
    if (plc_client_read_string(client, "D100", &value) == 0) {
        printf("D100 = %u\n", value);
    } else {
        printf("Read failed: %s\n", plc_client_get_last_error_string(client));
    }

    plc_client_disconnect(client);
    plc_client_destroy(client);

    return 0;
}
```

#### Step 3: Build and Run
```
Build: Compile your program
Run: ./myapp
Output: D100 = 12345
```
---

## Understanding Device Types

### Device Type Reference Table

| Device | Type Code | Size | Description | Example |
|--------|-----------|------|-------------|---------|
| **X** | 0x58 | 1 bit | Input Bit | X0, X10, X255 |
| **Y** | 0x59 | 1 bit | Output Bit | Y0, Y20, Y377 |
| **M** | 0x4D | 1 bit | Internal Relay | M0, M100, M999 |
| **S** | 0x53 | 1 bit | Step Relay | S0, S10, S1023 |
| **T** | 0x54 | 1 bit | Timer Contact | T0, T255 |
| **C** | 0x43 | 1 bit | Counter Contact | C0, C255 |
| **D** | 0x44 | 16-bit | Data Register | D0, D100, D9999 |
| **R** | 0x52 | 16-bit | General Register | R0, R100, R4095 |
| **F** | 0x46 | 16-bit | File Register | F0, F100, F4095 |
| **WX** | 0x5758 | 16-bit | Word Input | WX0, WX100 |
| **WY** | 0x5759 | 16-bit | Word Output | WY0, WY100 |
| **WM** | 0x574D | 16-bit | Word Internal | WM0, WM100 |
| **WS** | 0x5753 | 16-bit | Word Step | WS0, WS100 |
| **WT** | 0x5754 | 16-bit | Word Timer | WT0, WT255 |
| **WC** | 0x5743 | 16-bit | Word Counter | WC0, WC255 |
| **RT** | 0x5254 | 16-bit | Retentive Timer | RT0, RT255 |
| **RC** | 0x5243 | 16-bit | Retentive Counter | RC0, RC255 |
| **DD** | 0x4444 | 32-bit | Double Data | DD0, DD100 |
| **DR** | 0x4452 | 32-bit | Double Register | DR0, DR100 |
| **DF** | 0x4446 | 32-bit | Double File | DF0, DF100 |
| **DWX** | 0x445758 | 32-bit | Double Word Input | DWX0, DWX100 |
| **DWY** | 0x445759 | 32-bit | Double Word Output | DWY0, DWY100 |
| **DWM** | 0x44574D | 32-bit | Double Word Internal | DWM0, DWM100 |
| **DWS** | 0x445753 | 32-bit | Double Word Step | DWS0, DWS100 |
| **DWT** | 0x445754 | 32-bit | Double Word Timer | DWT0, DWT255 |
| **DWC** | 0x445743 | 32-bit | Double Word Counter | DWC0, DWC255 |
| **DRT** | 0x445254 | 32-bit | Double Retentive Timer | DRT0, DRT255 |
| **DRC** | 0x445243 | 32-bit | Double Retentive Counter | DRC0, DRC255 |

### Using Device Types in Code

#### [`C API (String Address)`](../client_lib/plc_client.md)

```c
plc_client_read_string(client, "D100", &value);   // Read D100
plc_client_read_string(client, "WS100", &value);  // Read WS100
plc_client_read_string(client, "DD200", &value);  // Read DD200
```

#### [`C++ API (String Address)`](../cpp_wrapper/MPlcClient.md#convenience-string-methods)

```cpp
uint16_t d100 = client.readUInt16("D100");
uint16_t ws100 = client.readUInt16("WS100");
uint32_t dd100 = client.readUInt32("DD100");
```

#### C++ API (Explicit Type)

```cpp
uint16_t d100 = client.readUInt16(MPlc::ExtendedDeviceType::D, 100);
uint16_t ws100 = client.readUInt16(MPlc::ExtendedDeviceType::WS, 100);
uint32_t dd100 = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
```

### Alignment Note
- `WX`, `WY`, `WM`, `DWX`, `DWY`, `DWM` require aligned addresses. See the tables at the top of this page. A misaligned read/write throws `MPlc::PlcException` (C++) or returns -1 (C) with the message `"Address not aligned for device 0x.."`.

### Continue Reading
- [`Reference Guide`](user_manual_reference.md) → - Connection guide, API reference, tools, troubleshooting

Copyright © 2026 Fatek Automation Corporation. All rights reserved.
