# M-PLC Debug Tool - GUI Application

## Overview

The M-PLC Debug Tool is a Qt-based graphical application that provides a user-friendly interface for testing and debugging all SDK functionality with actual PLC hardware.

## Features

### 1. Connection Tab
- **Ethernet Connection**: Configure IP address and port
- **Serial/COM Connection**: Configure COM port, baud rate, data bits, stop bits, parity
- Real-time connection status indicator

### 2. Register Operations Tab

#### 16-bit Register Operations (D)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read Single | Read one 16-bit register | Quick value check |
| Write Single | Write one 16-bit register | Set a single value |
| Batch Read | Read multiple contiguous registers | Data logging |
| Batch Write | Write multiple contiguous registers | Bulk configuration |

#### 32-bit Register Operations (DD)
| Operation | Description | Use Case |
|-----------|-------------|----------|
| Read 32-bit | Read 32-bit unsigned integer | Large value reading |
| Write 32-bit | Write 32-bit unsigned integer | Large value writing |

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
Item 3: D200 (16-bit register)
Item 4: Y10 (bit)
```

#### **Supported Device Types:**

| Type | Code | Size | Description |
|------|------|------|-------------|
| D | 0x44 | 2 bytes | 16-bit Data Register |
| R | 0x52 | 2 bytes | 16-bit Register |
| F | 0x46 | 2 bytes | 16-bit File Register |
| DD | 0x4444 | 4 bytes | 32-bit Double Word |
| DR | 0x4452 | 4 bytes | 32-bit Double Register |
| DF | 0x4446 | 4 bytes | 32-bit Double File |
| X | 0x58 | 1 byte | Input Bit |
| Y | 0x59 | 1 byte | Output Bit |
| M | 0x4D | 1 byte | Internal Relay Bit |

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

#### Serial Connection:
1. Select **Serial/COM** radio button
2. Select COM port (e.g., COM3)
3. Select Baud Rate (e.g., 9600)
4. Configure Data Bits, Stop Bits, Parity
5. Click **Connect**

### Step 2: Test 16-bit Register Operations
1. Go to **Registers** tab
2. Select address D100
3. Click **Read** to read value
4. Enter new value and click **Write** to write
5. Use **Batch Read** to read multiple registers

### Step 3: Test 32-bit Register Operations
1. Go to **Registers** tab
2. Go to "32-bit Register (DD) Operations" section
3. Select address DD100
4. Click **Read 32-bit** to read value
5. Enter new value and click **Write 32-bit**

### Step 4: Test Float Operations
1. Go to **Registers** tab
2. Go to "Float Operations" section
3. Select address DD100
4. Click **Read Float** to read value
5. Enter new float value and click **Write Float**

### Step 5: Test Discrete Operations
1. Go to **Discrete** tab
2. Select Y10 and set value ON
3. Click **Write** - PLC output should activate
4. Click **Read Y0-Y7** to see all outputs
5. Enter pattern (e.g., 10101010) and click **Write Pattern**

### Step 6: Test Random Access
1. Go to **Random** tab
2. Click **Load Default Read** to load test items
3. Click **Perform Random Read** - reads multiple items
4. Click **Load Default Write** to load write items
5. Click **Perform Random Write** - writes multiple items

### Step 7: Test PLC Control
1. Go to **Control** tab
2. Click **Get System Status** to view PLC state
3. (Optional) Click **RUN PLC** or **STOP PLC** - **Use with caution**

### Step 8: Diagnostics
1. Go to **Diagnostics** tab
2. Enter test message, click **Run Loopback Test**
3. Verify received message matches sent message

### Step 9: Monitor Log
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