# **6. Serial Communication OverView**
[![Version](https://img.shields.io/badge/version-1.0.10-blue)]()

## Overview

The M-PLC SDK supports serial (RS-232/RS-485) communication in addition to Ethernet. This guide explains how to configure and use serial communication with M-PLC devices.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

**Related Documentation:**
- [Serial Transport API](client_lib/serial_transport.md)
- [Client Library](client_lib/plc_client.md)
- [USB Communication Guide](USB_COMMUNICATION.md)

## Supported Serial Parameters

| Parameter | Supported Values | Default |
|-----------|-----------------|---------|
| **COM Port** | COM1, COM2, COM3, COM4 (Windows) /dev/ttyS0, /dev/ttyUSB0 (Linux) | COM1 |
| **Baud Rate** | 9600, 19200, 38400, 57600, 115200 | 9600 |
| **Data Bits** | 7, 8 | 8 |
| **Stop Bits** | 1, 2 | 1 |
| **Parity** | None (N), Even (E), Odd (O) | None |

## Hardware Setup

### Wiring (RS-485)
```sh
PC (USB-to-RS485) M-PLC (COM Port)
TX+ ------------------- RX+
TX- ------------------- RX-
GND ------------------- GND
```
### Wiring (RS-232)
```sh
PC (COM Port) M-PLC (COM Port)
TXD ------------------- RXD
RXD ------------------- TXD
GND ------------------- GND
```


## C API Usage

### Step 1: Create Extended Connection Parameters

```c
#include "plc_client.h"

ExtendedConnectionParams params;
params.type = CONNECTION_SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

// Configure serial parameters
strcpy(params.connection.serial.portName, "COM3");
params.connection.serial.baudRate = 9600;
params.connection.serial.dataBits = 8;
params.connection.serial.stopBits = 1;
params.connection.serial.parity = 'N';
```

### Step 2: Connect to PLC
```c
PlcClient* client = plc_client_create();

if (plc_client_connect_ex(client, &params) == 0) {
    printf("Connected via Serial!\n");
} else {
    printf("Connection failed: %s\n", 
           plc_client_get_last_error_string(client));
}
```

#### Complete Example
```c
#include <stdio.h>
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();
    
    ExtendedConnectionParams params;
    params.type = CONNECTION_SERIAL;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    // Configure for COM3 at 9600 baud
    strcpy(params.connection.serial.portName, "COM3");
    params.connection.serial.baudRate = 9600;
    params.connection.serial.dataBits = 8;
    params.connection.serial.stopBits = 1;
    params.connection.serial.parity = 'N';
    
    if (plc_client_connect_ex(client, &params) == 0) {
        printf("Connected to PLC via Serial!\n");
        
        uint16_t value;
        plc_client_read_register(client, 100, &value);
        printf("D100 = %d\n", value);
        
        plc_client_disconnect(client);
    }
    
    plc_client_destroy(client);
    return 0;
}
```
---

## C++ API Usage
```cpp
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;
    
    // Extended connection parameters for serial
    ExtendedConnectionParams params;
    params.type = CONNECTION_SERIAL;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    
    // Configure serial
    strcpy(params.connection.serial.portName, "COM3");
    params.connection.serial.baudRate = 9600;
    params.connection.serial.dataBits = 8;
    params.connection.serial.stopBits = 1;
    params.connection.serial.parity = 'N';
    
    // Connect using extended function
    if (plc_client_connect_ex(client.get(), &params) == 0) {
        std::cout << "Connected via Serial!" << std::endl;
    }
    
    return 0;
}
```
---

## Python API Usage
```python
import mplc

client = mplc.Client()

# Serial connection parameters
params = mplc.ExtendedConnectionParams()
params.type = mplc.CONNECTION_SERIAL
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1

# Configure serial
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'

# Connect
client.connect_ex(params)
print("Connected via Serial!")
```
---

## C# API Usage
```csharp
using MPlc;

var client = new PlcClient();

var params = new ExtendedConnectionParams();
params.type = ConnectionType.SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

// Configure serial
params.serial.portName = "COM3";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';

client.ConnectEx(params);
Console.WriteLine("Connected via Serial!");
```

## Using the Debug Tool

- 1. Launch `MPlcDebugTool.exe`
- 2. Go to Connection tab
- 3. Select Serial/COM radio button
- 4. Configure:
    - COM Port (e.g., COM3)
    - Baud Rate (e.g., 9600)
    - Data Bits, Stop Bits, Parity
- 5. Click Connect

**Full documentation**: [`DEBUG_TOOL`](DEBUG_TOOL.md)
## Using the Interactive Test

- 1. Run `mplc_interactive_test_CLI.exe`
- 2. Select option 1 (Connect to PLC)
- 3. Choose 2 (Serial)
- 4. Enter COM port and parameters
- 5. Test read/write operations

## Troubleshooting
|         Issue           |	     Solution        |
|-------------------------|----------------------|
|**Connection timeout**   | Check cable connection, verify baud rate matches PLC|
|**COM port not found**   |	Check Device Manager for correct COM port number|
|**Data errors**          |	Verify parity, data bits, stop bits match PLC settings|
|**No response**	      | Ensure PLC is in RUN mode and COM port is enabled|
