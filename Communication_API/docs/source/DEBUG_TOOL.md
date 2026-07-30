# **5. M-PLC Debug Tool - GUI Application**
[![Version](https://img.shields.io/badge/version-1.0.8-blue)]()

## Overview

The M-PLC Debug Tool is a Qt-based graphical application that provides a user-friendly interface for testing and debugging all SDK functionality with actual PLC hardware.

SDK User Manual:[` User_Manual`](user_manual/User_Manual.md)

**Related Documentation:**
- [Client Library API](client_lib/plc_client.md)
- [Serial Communication Guide](SERIAL_COMMUNICATION.md)
- [USB Communication Guide](USB_COMMUNICATION.md)

## Features

### 1. Connection Tab
- **Ethernet Connection**: Configure IP address and port
- **Serial/COM Connection**: Configure COM port, baud rate, data bits, stop bits, parity
- **USB Connection**: Automatic USB device enumeration with VID/PID detection
- Real-time connection status indicator
- Refresh button for USB/COM port detection

### 2. Register Operations Tab

#### 16-bit Register Operations (D)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read Single | Read one 16-bit register | Quick value check |
| Write Single | Write one 16-bit register | Set a single value |
| Batch Read | Read multiple contiguous registers | Data logging |
| Batch Write | Write multiple contiguous registers | Bulk configuration |

#### 16-bit Word Device Operations (WX, WY, WM, WS, WT, WC, RT, RC)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read Word | Read 16-bit word device | Read from WX, WM, WS, etc. |
| Write Word | Write to writable word devices | Write to WY, WM, WS |

#### 32-bit Register Operations (DD)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read 32-bit | Read 32-bit unsigned integer | Large value reading |
| Write 32-bit | Write 32-bit unsigned integer | Large value writing |

#### Extended 32-bit Device Operations (DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read 32-bit | Read extended 32-bit device | Read from DWX, DWM, DRT, etc. |
| Write 32-bit | Write to writable extended devices | Write to DWY, DWM, DWS |


#### Float Operations (IEEE 754)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read Float | Read 32-bit floating point | Temperature, pressure readings |
| Write Float | Write 32-bit floating point | Set analog values |


### 3. Discrete Tab
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read Single | Read one discrete point (X, Y, M) | Check input status |
| Write Single | Write one discrete point | Control single output |
| Batch Read | Read Y0-Y7 as pattern | Visual status check |
| Batch Write | Write pattern to Y0-Y7 | Test multiple outputs |
| LED Display | Visual indicators for Y0-Y7 | Real-time status monitoring |

### 4. Random Access Tab (CMD 48H/49H)

#### Random Read (CMD 48H)
Read multiple non-contiguous items of different types in ONE request:

```sh
Item 1: D100 (16-bit register)
Item 2: M50 (bit)
Item 3: DD200 (32-bit register)
Item 4: Y10 (bit)
Item 5: WS100 (16-bit word device)
```

#### **Supported Device Types:**
**Full documentation** :[`Packet_maker`](packet_maker/address_parser.md)
| Type | Code | Size | Description |
|------|------|------|-------------|
| D | 0x44 | 2 bytes | 16-bit Data Register |
| R | 0x52 | 2 bytes | 16-bit Register |
| F | 0x46 | 2 bytes | 16-bit File Register |
| DD | 0x4444 | 4 bytes | 32-bit Double Word |
| DR | 0x4452 | 4 bytes | 32-bit Double Register |
| DF | 0x4446 | 4 bytes | 32-bit Double File |
| WX | 0x5758 | 2 bytes | Word Input |
| WY | 0x5759 | 2 bytes | Word Output |
| WM | 0x574D | 2 bytes | Word Internal |
| WS | 0x5753 | 2 bytes | Word Step |
| WT | 0x5754 | 2 bytes | Word Timer |
| WC | 0x5743 | 2 bytes | Word Counter |
| RT | 0x5254 | 2 bytes | Retentive Timer |
| RC | 0x5243 | 2 bytes | Retentive Counter |
| DWX | 0x445758 | 4 bytes | Double Word Input |
| DWY | 0x445759 | 4 bytes | Double Word Output |
| DWM | 0x44574D | 4 bytes | Double Word Internal |
| DWS | 0x445753 | 4 bytes | Double Word Step |
| DWT | 0x445754 | 4 bytes | Double Word Timer |
| DWC | 0x445743 | 4 bytes | Double Word Counter |
| DRT | 0x445254 | 4 bytes | Double Retentive Timer |
| DRC | 0x445243 | 4 bytes | Double Retentive Counter |
| X | 0x58 | 1 byte | Input Bit |
| Y | 0x59 | 1 byte | Output Bit |
| M | 0x4D | 1 byte | Internal Relay Bit |
| S | 0x53 | 1 byte | Step Relay Bit |
| T | 0x54 | 1 byte | Timer Contact |
| C | 0x43 | 1 byte | Counter Contact |

- **Features:**
- Add/Remove items dynamically
- Select device type from dropdown
- Edit addresses as needed
- View results in the same table
- Predefined templates for quick testing

#### Random Write (CMD 49H)
Write multiple non-contiguous items in ONE request:

```sh
Item 1: D300 = 9999
Item 2: M100 = ON
Item 3: Y20 = OFF
Item 4: DD400 = 0x12345678
Item 5: WS200 = 4321
```

### 5. PLC Control Tab
| Operation | Description | Notes |
|-----------|-------------|-------|
| Get System Status | Read PLC operating status | RUN/STOP, Battery, SD Card |
| RUN PLC | Start PLC program execution | **Use with caution** |
| STOP PLC | Stop PLC program execution | **Use with caution** |
| Single Discrete Control | SET/RESET/ENABLE/DISABLE | Controls individual points |

- **System Status Display:**

```sh
┌─────────────────────────────┐
│ RUN: RUNNING                │
│ Battery Low: OK             │
│ Checksum Err: OK            │
│ SD Card: Present            │
│ WDT Timeout: OK             │
│ ID Set: Set                 │
│ Emergency Stop: Normal      │
└─────────────────────────────┘
```

### 6. Diagnostics Tab
| Operation | Description |
|-----------|-------------|
| Loopback Test (CMD 4EH) | Verify communication - PLC echoes sent data |
| Enable Status (CMD 43H) | Read ENABLE/DISABLE status of Y0-Y7 |

- **Loopback Test:**
- Send any message to PLC
- PLC echoes back exact same data
- Verifies bidirectional communication

- **Enable Status:**
- ENABLE (0x00): Point is active and controllable
- DISABLE (0x01): Point is forced OFF


### 7. Log Tab
- Real-time logging of all operations
- Timestamped entries with colored levels (INFO, SUCCESS, WARNING, ERROR)
- Auto-scroll option
- Save log to file
- Clear log functionality

## Installation

The Debug Tool is included in the SDK installer and installed to:

```sh
C:\Program Files\MPlcSDK\tools\debug_tool\MPlcDebugTool.exe
```


## Quick Start Guide

### Step 1: Connect to PLC

#### Ethernet Connection:
1. Select **Ethernet** radio button
2. Enter PLC IP address (e.g., 192.168.2.4)
3. Enter Port (e.g., 501)
4. Click **Connect**

**Documentation**: [`Client_library`](client_lib/plc_client.md#plc_client_connect)

#### Serial Connection:
1. Select **Serial/COM** radio button
2. Select COM port (e.g., COM3)
3. Select Baud Rate (e.g., 9600)
4. Configure Data Bits, Stop Bits, Parity
5. Click **Connect**

**Documentation:** [`Serial_communication`](SERIAL_COMMUNICATION.md)

#### USB Connection:
1. Select **USB** radio button
2. Click **Refresh** to enumerate USB devices
3. Select USB device from dropdown
4. Select Baud Rate (e.g., 9600)
5. Click **Connect**

**Documentation**: [`USB_communication`](USB_COMMUNICATION.md)

### Step 2: Test 16-bit Register Operations
1. Go to **Registers** tab
2. Select device type (D, R, F)
3. Enter address
4. Click **Read** to read value
5. Enter new value and click **Write** to write
6. Use **Batch Read** to read multiple registers

### Step 3: Test 16-bit Word Device Operations
1. Go to **Registers** tab
2. Go to "16-bit Word Devices" section
3. Select device type (WX, WY, WM, WS, WT, WC, RT, RC)
4. Enter address
5. Click **Read Word** to read
6. Enter new value and click **Write Word** to write

### Step 4: Test 32-bit Register Operations
1. Go to **Registers** tab
2. Go to "32-bit Register (DD/DR/DF) Operations" section
3. Select device type
4. Enter address
5. Click **Read 32-bit** to read value
6. Enter new value and click **Write 32-bit**

### Step 5: Test Extended 32-bit Device Operations
1. Go to **Registers** tab
2. Go to "Extended 32-bit Devices" section
3. Select device type (DWX, DWY, DWM, DWS, DWT, DWC, DRT, DRC)
4. Enter address
5. Click **Read 32-bit** to read
6. Enter new value and click **Write 32-bit** to write

### Step 6: Test Float Operations
1. Go to **Registers** tab
2. Go to "Float Operations" section
3. Select device type (32-bit devices)
4. Enter address
5. Click **Read Float** to read value
6. Enter new float value and click **Write Float**

### Step 7: Test Discrete Operations
1. Go to **Discrete** tab
2. Select Y10 and set value ON
3. Click **Write** - PLC output should activate
4. Click **Read Y0-Y7** to see all outputs
5. Enter pattern (e.g., 10101010) and click **Write Pattern**

### Step 8: Test Random Access
1. Go to **Random** tab
2. Click **Load Default Read** to load test items
3. Click **Perform Random Read** - reads multiple items
4. Click **Load Default Write** to load write items
5. Click **Perform Random Write** - writes multiple items

### Step 9: Test PLC Control
1. Go to **Control** tab
2. Click **Get System Status** to view PLC state
3. (Optional) Click **RUN PLC** or **STOP PLC** - **Use with caution**

### Step 10: Diagnostics
1. Go to **Diagnostics** tab
2. Enter test message, click **Run Loopback Test**
3. Verify received message matches sent message

### Step 11: Monitor Log
1. Go to **Log** tab
2. All operations are logged with timestamps
3. Use **Save Log** to export for analysis

## Troubleshooting

### Connection Failed
| Issue | Solution |
|-------|----------|
| Wrong IP address | Verify PLC IP in UperLogic |
| Wrong port | Check PLC communication port |
| Cable disconnected | Check Ethernet connection |
| Firewall blocking | Allow port in Windows Firewall |

### Serial Connection Issues

| Issue | Solution |
|-------|----------|
| COM port not found | Check Device Manager for correct port |
| Connection timeout | Verify baud rate matches PLC |
| Data errors | Check parity, data bits, stop bits |
| Port in use | Close other applications using the COM port |

### USB Connection Issues
| Issue | Solution |
|-------|----------|
| No USB devices found | Check USB cable connection |
| Device not detected | Click Refresh button |
| Driver issues | Install USB-to-Serial drivers |
| COM port not visible | Check Device Manager under Ports |

### Read/Write Timeout
| Issue | Solution |
|-------|----------|
| PLC in STOP mode | Set PLC to RUN |
| Wrong address | Verify address range for PLC model |
| Connection lost | Reconnect and retry |

### Random Access Errors
| Error | Meaning | Solution |
|-------|---------|----------|
| Illegal format (0x04) | Command structure invalid | Check device types |
| Illegal value (0x02) | Value out of range | Verify value for data type |
| Illegal address (0x0A) | Address out of bounds | Check PLC memory map |

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Ctrl+C | Copy from log |
| Ctrl+S | Save log |
| Ctrl+L | Clear log |
| F5 | Refresh connection status |

## Log File Format

Example log entry:
```sh
[14:30:15.234] [INFO] Connecting to 192.168.2.4:501...
[14:30:15.456] [SUCCESS] Connected successfully
[14:30:20.123] [SUCCESS] D100 = 1234
[14:30:25.789] [ERROR] Write failed: Invalid address
```

## Requirements

- Windows 10/11 64-bit
- Qt6 runtime (included in installation)
- M-PLC hardware for actual testing
- Ethernet connection to PLC

## Support

For issues with the Debug Tool:
1. Check the Log tab for error details
2. Save log file for analysis
3. Contact support@fatek.com with log file