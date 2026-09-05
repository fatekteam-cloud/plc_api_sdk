# **7. USB Communication Implementation**
[![Version](https://img.shields.io/badge/version-1.0.11-blue)]()

## Overview

The M-PLC SDK supports USB connectivity for Fatek PLCs that have USB ports or use USB-to-Serial converters. USB communication is treated as a specialized form of serial communication over USB, providing plug-and-play connectivity with automatic device detection.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)


**Related Documentation:**
- [Serial Communication Guide](SERIAL_COMMUNICATION.md)
- [Serial Transport API](client_lib/serial_transport.md)
- [Client Library](client_lib/plc_client.md)

## USB vs Serial Communication

| Feature | Serial (COM) | USB |
|---------|-------------|-----|
| Connection Type | `CONNECTION_SERIAL` | `CONNECTION_USB` |
| Device Selection | Manual COM port selection | Automatic device enumeration |
| Hot-plug Support | No | Yes (with refresh) |
| VID/PID Detection | No | Yes |
| Device Description | Limited | Full description available |
| Typical Usage | Legacy RS-232 ports | Modern USB-to-Serial adapters |

## USB Connection Types Supported

The SDK supports two approaches for USB connectivity:

### 1. Direct USB Connection (CONNECTION_USB)

Used when the PLC has a native USB port or when using USB-to-Serial adapters. This mode treats the USB device as a serial device but with enhanced device enumeration.

### 2. Automatic USB Device Detection

The SDK can automatically enumerate all available USB serial devices and display their:
- COM port name (e.g., COM3, COM5)
- Device description (e.g., "USB Serial Port")
- Vendor ID (VID)
- Product ID (PID)
- Serial number


## API Reference

### C API (Core SDK)
**Full documentation:** [`Client_ Library`](client_lib/plc_client.md#plc_client_connect_ex)

```c
// Connection type enum
typedef enum {
    CONNECTION_ETHERNET = 0,
    CONNECTION_SERIAL = 1,
    CONNECTION_USB = 2
} ConnectionType;

// USB device information structure
typedef struct {
    char portName[32];      // COM port or /dev/ttyUSBx
    char description[128];  // Device description
    char serialNumber[64];  // USB serial number
    uint16_t vid;           // Vendor ID
    uint16_t pid;           // Product ID
} UsbDeviceInfo;

// Enumerate available USB devices
int plc_client_enum_usb_devices(UsbDeviceInfo* devices, int maxDevices);

// Connect using extended parameters (supports USB)
int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params);
```
---

### C++ API
**Full documentation:** [`Cpp_Wrapper`](cpp_wrapper/MPlcClient.md#connectex)
```cpp
// Connection type enum
enum class ConnectionType : int {
    ETHERNET = 0,
    SERIAL = 1,
    USB = 2
};

// Serial/USB parameters structure
struct SerialParams {
    std::string portName = "COM1";
    int baudRate = 9600;
    int dataBits = 8;
    int stopBits = 1;
    char parity = 'N';
};

// Extended connection parameters (supports USB)
struct ExtendedConnectionParams {
    ConnectionType type = ConnectionType::ETHERNET;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
    
    // Ethernet parameters
    std::string ipAddress = "192.168.2.4";
    int port = 501;
    
    // Serial/USB parameters
    SerialParams serial;
};

// Connect with extended parameters (supports USB)
void connectEx(const ExtendedConnectionParams& params);
```
---

### C# API
**Full documentation:** [`Csharp_bindings`](csharp_binding/csharp_MPlcClient.md#csharp_connect_ex)

```csharp
// Connection type enum
public enum ConnectionType : int
{
    ETHERNET = 0,
    SERIAL = 1,
    USB = 2
}

// Serial parameters
public struct SerialParams
{
    public string portName;
    public int baudRate;
    public int dataBits;
    public int stopBits;
    public char parity;
}

// Extended connection parameters
public struct ExtendedConnectionParams
{
    public ConnectionType type;
    public int timeoutMs;
    public int retryCount;
    public byte stationId;
    public string ipAddress;
    public int port;
    public SerialParams serial;
}

// Connect with extended parameters
public void ConnectEx(ExtendedConnectionParams parameters);
```
---

### Python API
**Full documentation:** [`Python_bindings`](python_binding/mplc_bindings.md#python_connect_ex)

```py
# Connection type enum
class ConnectionType(Enum):
    ETHERNET = 0
    SERIAL = 1
    USB = 2

# Serial parameters
class SerialParams:
    port_name: str
    baud_rate: int
    data_bits: int
    stop_bits: int
    parity: str

# Extended connection parameters
class ExtendedConnectionParams:
    type: ConnectionType
    timeout_ms: int
    retry_count: int
    station_id: int
    ip_address: str
    port: int
    serial: SerialParams

# Connect with extended parameters
client.connect_ex(params)
```

## Usage Examples
### C Example - USB Connection
**Full documentation:** [`Client_ Library`](client_lib/plc_client.md#plc_client_connect_ex)
```c
#include "plc_client.h"

int main() {
    PlcClient* client = plc_client_create();
    
    // Method 1: Connect to specific USB device by COM port
    ExtendedConnectionParams params;
    params.type = CONNECTION_USB;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    strcpy(params.connection.serial.portName, "COM3");
    params.connection.serial.baudRate = 9600;
    params.connection.serial.dataBits = 8;
    params.connection.serial.stopBits = 1;
    params.connection.serial.parity = 'N';
    
    if (plc_client_connect_ex(client, &params) == 0) {
        printf("Connected via USB!\n");
    }
    
    // Method 2: Auto-detect Fatek USB device
    if (plc_client_connect_fatek_usb(client, 9600, 3000) == 0) {
        printf("Auto-connected to Fatek USB device!\n");
    }
    
    // Method 3: Enumerate and select
    UsbDeviceInfo devices[32];
    int count = plc_client_enum_usb_devices(devices, 32);
    
    for (int i = 0; i < count; i++) {
        printf("%d: %s - %s\n", i + 1, devices[i].portName, devices[i].description);
    }
    
    plc_client_destroy(client);
    return 0;
}
```
---

### C++ Example - USB Connection
**Full documentation:** [`Cpp_Wrapper`](cpp_wrapper/MPlcClient.md#connectex)
```cpp
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;
    
    // Configure USB connection
    MPlc::ExtendedConnectionParams params;
    params.type = MPlc::ConnectionType::USB;
    params.timeoutMs = 3000;
    params.retryCount = 3;
    params.stationId = 1;
    params.serial.portName = "COM3";
    params.serial.baudRate = 9600;
    params.serial.dataBits = 8;
    params.serial.stopBits = 1;
    params.serial.parity = 'N';
    
    try {
        client.connectEx(params);
        
        // Read from PLC
        uint16_t value = client.readRegister(100);
        printf("D100 = %d\n", value);
        
        client.disconnect();
    } catch (const MPlc::PlcException& e) {
        printf("Error: %s\n", e.what());
    }
    
    return 0;
}
```
---

### C# Example - USB Connection
**Full documentation:** [`Csharp_bindings`](csharp_binding/csharp_MPlcClient.md#csharp_connect_ex)
```csharp
using MPlc;

class Program {
    static void Main() {
        using (var client = new PlcClient()) {
            // Configure USB connection
            var params = new ExtendedConnectionParams {
                type = ConnectionType.USB,
                timeoutMs = 3000,
                retryCount = 3,
                stationId = 1
            };
            params.serial.portName = "COM3";
            params.serial.baudRate = 9600;
            params.serial.dataBits = 8;
            params.serial.stopBits = 1;
            params.serial.parity = 'N';
            
            try {
                client.ConnectEx(params);
                
                // Read from PLC
                ushort value = client.ReadRegister(100);
                Console.WriteLine($"D100 = {value}");
                
                client.Disconnect();
            } catch (Exception ex) {
                Console.WriteLine($"Error: {ex.Message}");
            }
        }
    }
}
```
---

### Python Example - USB Connection
**Full documentation:** [`Python_bindings`](python_binding/mplc_bindings.md#python_connect_ex)
```py
import mplc

# Create client
client = mplc.Client()

# Configure USB connection
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.USB
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'

try:
    client.connect_ex(params)
    
    # Read from PLC
    value = client.read_register(100)
    print(f"D100 = {value}")
    
    client.disconnect()
except mplc.PlcException as e:
    print(f"Error: {e}")
```
---

## USB Baud Rates
- Common baud rates for Fatek PLC USB communication:

|Baud Rate	   |     Usage                              |
|--------------|-----------------------------------------|
|9600	       |     Default for most Fatek PLCs        |
|19200	       |     High-speed communication|
|38400	       |     Fast communication|
|57600	       |     Very fast (if supported)|
|115200	       |     Maximum speed (if supported)|

## USB Communication Parameters
|Parameter	 |   Default	  |      Description           |
|------------|----------------|----------------------------|
|Data Bits	 |     8	      |  Standard for USB serial|
|Stop Bits	 |     1	      |  Standard for USB serial|
|Parity	     |   None (N)	  |  Standard for USB serial|
|Timeout	 |   3000 ms	  |  Response timeout|
|Retry Count |	   3	      |  Number of retry attempts|
|Station ID	 |     1	      |  PLC station address|


## USB Device Enumeration in Debug Tool
**Full documentation**: [`DEBUG_TOOL`](DEBUG_TOOL.md)
- The debug tool automatically:
    1. Lists all available USB serial devices
    2. Shows device descriptions and VID/PID
    3. Allows refresh to detect newly connected devices
    4. Provides auto-selection for Fatek devices

---
## Testing USB Communication
- Using `mplc_interactive_test_CLI`

```sh
# Run the interactive test tool
./mplc_interactive_test_CLI.exe

# Select connection type
Connection Type:
  1. Ethernet (TCP/IP)
  2. Serial (COM port)
  3. USB (USB-to-Serial)
Choose (1-3): 3

# Enter USB parameters
Enter USB COM port [COM3]: COM3
Enter baud rate (9600, 19200, 38400, 57600, 115200) [9600]: 9600

# Run comprehensive test
Enter choice: 19
```
---
## [`Using Debug Tool`](DEBUG_TOOL.md)

- 1. Launch `MPlcDebugTool.exe`
- 2. Select "USB" radio button
- 3. Choose USB device from dropdown
- 4. Select baud rate
- 5. Click "Connect"
- 6. Use Register/Discrete tabs to test communication

### Troubleshooting Checklist

- USB cable connected properly
- Device drivers installed
- Correct COM port selected
- No other application using COM port
- Baud rate matches PLC setting
- Data bits = 8, Stop bits = 1, Parity = None
- USB device appears in Device Manager
- Try different USB port
- Try different USB cable





