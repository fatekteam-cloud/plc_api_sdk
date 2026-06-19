# C# Bindings - MPlcClient

[![Version](https://img.shields.io/badge/version-1.0.3-blue)]()
**File:** `MPlcClient.cs` | **Language:** C# | **Framework:** .NET 8.0+

## Overview

The M-PLC C# bindings provide a complete interface to the M-PLC SDK using P/Invoke. All C functionality is exposed with C# conventions including `IDisposable`, properties, and exception handling.

- **IDisposable Pattern** - Automatic resource cleanup
- **Type Safety** - Strongly typed enums and structs
- **Exception Handling** - Standard C# exceptions
- **P/Invoke** - Direct calls to `client_lib.dll`
- **Helper Utilities** - `AddressHelper` for device type utilities

## 📁 Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `Program.cs` | C# .NET example with all operations |

## Architecture

<pre>
                        ┌─────────────────────────────────────────────────────────────────┐
                        │                    C# Bindings (MPlcClient)                     │
                        ├─────────────────────────────────────────────────────────────────┤
                        │                                                                 │
                        │  ┌─────────────────────────────────────────────────────────┐    │
                        │  │                     PlcClient                           │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Connection Management              │    │    │
                        │  │  │             <a href="#connect">Connect()</a> / <a href="#connectex">ConnectEx()</a>             │    │    │
                        │  │  │          <a href="#disconnect">Disconnect()</a> / <a href="#isconnected">IsConnected()</a>           │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │        Legacy Register Operations (D only)      │    │    │
                        │  │  │          <a href="#readregister">ReadRegister()</a> / <a href="#writeregister">WriteRegister()</a>       │    │    │
                        │  │  │         <a href="#readregisters">ReadRegisters()</a> / <a href="#writeregisters">WriteRegisters()</a>      │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │            Word Device Operations (16-bit)      │    │    │
                        │  │  │         <a href="#readworddevice">ReadWordDevice()</a> / <a href="#writeworddevice">WriteWordDevice()</a>    │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Batch 16-bit Operations            │    │    │
                        │  │  │       <a href="#readregistersex">ReadRegistersEx()</a> / <a href="#writeregistersex">WriteRegistersEx()</a>    │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Batch 32-bit Operations            │    │    │
                        │  │  │        <a href="#readregisters32">ReadRegisters32()</a> / <a href="#writeregisters32">WriteRegisters32()</a>   │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Batch Discrete Operations          │    │    │
                        │  │  │     <a href="#readdiscretebatch">ReadDiscreteBatch()</a> / <a href="#writediscretebatch">WriteDiscreteBatch()</a>  │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │                 Discrete Operations             │    │    │
                        │  │  │                <a href="#readbit">ReadBit()</a> / <a href="#writebit">WriteBit()</a>           │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │       Typed Operations (Device Type + Address)  │    │    │
                        │  │  │           <a href="#readuint16">ReadUInt16()</a> / <a href="#writeuint16">WriteUInt16()</a>          │    │    │
                        │  │  │            <a href="#readint16">ReadInt16()</a> / <a href="#writeint16">WriteInt16()</a>           │    │    │
                        │  │  │           <a href="#readuint32">ReadUInt32()</a> / <a href="#writeuint32">WriteUInt32()</a>          │    │    │
                        │  │  │            <a href="#readint32">ReadInt32()</a> / <a href="#writeint32">WriteInt32()</a>           │    │    │
                        │  │  │            <a href="readfloat">ReadFloat()</a> / <a href="#writefloat">WriteFloat()</a>           │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Typed Operations (Marshal)         │    │    │
                        │  │  │        <a href="#readuint32typed">ReadUInt32Typed()</a> / <a href="#writeuint32typed">WriteUInt32Typed()</a>   │    │    │
                        │  │  │        <a href="#readuint16typed">ReadUInt16Typed()</a> / <a href="#writeuint16typed">WriteUInt16Typed()</a>   │    │    │
                        │  │  │           <a href="#readbittyped">ReadBitTyped()</a> / <a href="#writebittyped">WriteBitTyped()</a>      │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              String Address Operations          │    │    │
                        │  │  │           <a href="#readuint32_str">ReadUInt32()</a> / <a href="#writeuint32_str">WriteUInt32()</a> (string) │    │    │
                        │  │  │           <a href="#readuint16_str">ReadUInt16()</a> / <a href="#writeuint16_str">WriteUInt16()</a> (string) │    │    │
                        │  │  │            <a href="#readfloat_str">ReadFloat()</a> / <a href="#writefloat_str">WriteFloat()</a> (string)  │    │    │
                        │  │  │              <a href="#readbit_str">ReadBit()</a> / <a href="#writebit_str">WriteBit()</a> (string)    │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │                    PLC Control                  │    │    │
                        │  │  │       <a href="#getsystemstatus">GetSystemStatus()</a> / <a href="#setrunstop">SetRunStop()</a>          │    │    │
                        │  │  │       <a href="#controldiscrete">ControlDiscrete()</a> / <a href="#readenablestatus">ReadEnableStatus()</a>    │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │                    Random Access                │    │    │
                        │  │  │            <a href="#randomread">RandomRead()</a> / <a href="#randomwrite">RandomWrite()</a>         │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  │                                                         │    │
                        │  │  ┌─────────────────────────────────────────────────┐    │    │
                        │  │  │              Diagnostics & Configuration        │    │    │
                        │  │  │           <a href="#loopbacktest">LoopbackTest()</a> / <a href="#getlasterror">GetLastError()</a>       │    │    │
                        │  │  │             <a href="#settimeout">SetTimeout()</a> / <a href="#setretrycount">SetRetryCount()</a>      │    │    │
                        │  │  └─────────────────────────────────────────────────┘    │    │
                        │  └─────────────────────────────────────────────────────────┘    │
                        │                                                                 │
                        │  ┌─────────────────────────────────────────────────────────┐    │
                        │  │                        AddressHelper                    │    │
                        │  │                                                         │    │
                        │  │                <a href="#buildaddress">BuildAddress()</a>  <a href="#is32bitdevice">Is32BitDevice()</a>          │    │
                        │  │                 <a href="#isbitdevice">IsBitDevice()</a>  <a href="#isworddevice">IsWordDevice()</a>           │    │
                        │  └─────────────────────────────────────────────────────────┘    │
                        │                                                                 │
                        └─────────────────────────────────────────────────────────────────┘
                                                        │
                                                        ▼
                    ┌───────────────────────────────────────────────────────────────────────┐
                    │                    C Client Library (client_lib.dll)                  │
                    │                                                                       │
                    │               <a href="../client_lib/plc_client.md#plc_client_create">plc_client_create()</a>  <a href="../client_lib/plc_client.md#plc_client_destroy">plc_client_destroy()</a>               │
                    │               <a href="../client_lib/plc_client.md#plc_client_connect">plc_client_connect()</a>  <a href="../client_lib/plc_client.md#plc_client_connect_ex">plc_client_connect_ex()</a>           │
                    │         <a href="../client_lib/plc_client.md#plc_client_read_register">plc_client_read_register()</a>  <a href="../client_lib/plc_client.md#plc_client_write_register">plc_client_write_register()</a>       │
                    │        <a href="../client_lib/plc_client.md#plc_client_read_register_32">plc_client_read_register_32()</a>  <a href="../client_lib/plc_client.md#plc_client_write_register_32">plc_client_write_register_32()</a>  │
                    │           <a href="../client_lib/plc_client.md#plc_client_random_read">plc_client_random_read()</a>  <a href="../client_lib/plc_client.md#plc_client_random_write">plc_client_random_write()</a>         │
                    │       <a href="../client_lib/plc_client.md#plc_client_get_system_status">plc_client_get_system_status()</a>  <a href="../client_lib/plc_client.md#plc_client_set_run_stop">plc_client_set_run_stop()</a>       │
                    │          <a href="../client_lib/plc_client.md#plc_client_loopback_test">plc_client_loopback_test()</a>  <a href="../client_lib/plc_client.md#plc_client_read_typed">plc_client_read_typed()</a>          │
                    └───────────────────────────────────────────────────────────────────────┘
</pre>

## Enumerations

### `DeviceType`

```csharp
public enum DeviceType : byte
{
    X = 0x58,   // Input
    Y = 0x59,   // Output
    M = 0x4D,   // Internal relay
    S = 0x53,   // Step relay
    T = 0x54,   // Timer contact
    C = 0x43    // Counter contact
}
```

### `ExtendedDeviceType`

```csharp
public enum ExtendedDeviceType : uint
{
    // Bit devices
    X = 0x58,
    Y = 0x59,
    M = 0x4D,
    S = 0x53,
    T = 0x54,
    C = 0x43,

    // 16-bit registers
    D = 0x44,
    R = 0x52,
    F = 0x46,
    WX = 0x5758,
    WY = 0x5759,
    WM = 0x574D,
    WS = 0x5753,
    WT = 0x5754,
    WC = 0x5743,
    RT = 0x5254,
    RC = 0x5243,

    // 32-bit registers
    DD = 0x4444,
    DR = 0x4452,
    DF = 0x4446,

    // Extended 32-bit registers
    DWX = 0x445758,
    DWY = 0x445759,
    DWM = 0x44574D,
    DWS = 0x445753,
    DWT = 0x445754,
    DWC = 0x445743,
    DRT = 0x445254,
    DRC = 0x445243
}
```

### `DataType`

```csharp
public enum DataType : int
{
    BIT = 0,
    BYTE = 1,
    WORD = 2,
    INT = 3,
    DWORD = 4,
    DINT = 5,
    FLOAT = 6,
    AUTO = 255
}
```

### `DiscreteAction`

```csharp
public enum DiscreteAction : byte
{
    Disable = 0x01,
    Enable = 0x02,
    Set = 0x03,
    Reset = 0x04
}
```

### `ConnectionType`

```csharp
public enum ConnectionType : int
{
    ETHERNET = 0,
    SERIAL = 1,
    USB = 2
}
```
---
## Data Structures
### `SerialParams`

```csharp
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct SerialParams
{
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 16)]
    public string portName;
    public int baudRate;
    public int dataBits;
    public int stopBits;
    public char parity;
}
```

### `ExtendedConnectionParams`

```csharp
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct ExtendedConnectionParams
{
    public ConnectionType type;
    public int timeoutMs;
    public int retryCount;
    public byte stationId;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)]
    public string ipAddress;
    public int port;
    public SerialParams serial;
}
```

### `ConnectionParams`

```csharp
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct ConnectionParams
{
    public string ipAddress;
    public int port;
    public int timeoutMs;
    public int retryCount;
    public byte stationId;
}
```

### `SystemStatus`

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct SystemStatus
{
    public byte isRunning;
    public byte batteryLow;
    public byte checksumError;
    public byte memoryCardPresent;
    public byte watchdogTimeout;
    public byte idSet;
    public byte emergencyStop;
    public byte reserved;

    public bool IsRunning => isRunning != 0;
    public bool BatteryLow => batteryLow != 0;
    public bool ChecksumError => checksumError != 0;
    public bool MemoryCardPresent => memoryCardPresent != 0;
    public bool WatchdogTimeout => watchdogTimeout != 0;
    public bool IdSet => idSet != 0;
    public bool EmergencyStop => emergencyStop != 0;

    public override string ToString()
    {
        return $"PLC Status:\n" +
               $"  RUN:           {(IsRunning ? "RUNNING" : "STOPPED")}\n" +
               $"  Battery Low:   {(BatteryLow ? "WARNING" : "OK")}\n" +
               $"  Checksum Err:  {(ChecksumError ? "ERROR" : "OK")}\n" +
               $"  SD Card:       {(MemoryCardPresent ? "Present" : "None")}\n" +
               $"  WDT Timeout:   {(WatchdogTimeout ? "TIMEOUT" : "OK")}\n" +
               $"  ID Set:        {(IdSet ? "Set" : "Not Set")}\n" +
               $"  Emergency Stop:{(EmergencyStop ? "ACTIVE" : "Normal")}";
    }
}
```
----
----
## Helper Class: AddressHelper
### `BuildAddress()`

```csharp
public static string BuildAddress(ExtendedDeviceType type, ushort address){
    string prefix = type switch
            {
                ExtendedDeviceType.X => "X",
                ExtendedDeviceType.Y => "Y",
                ExtendedDeviceType.M => "M",
                ExtendedDeviceType.S => "S",
                ExtendedDeviceType.T => "T",
                ExtendedDeviceType.C => "C",
                ExtendedDeviceType.D => "D",
                ExtendedDeviceType.R => "R",
                ExtendedDeviceType.F => "F",
                .....

                // Full code implemention in File : csharp_bindings/MPlcClient.cs
}
```

### Purpose

- Builds a string address from a device type and address.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value
- `string` - Address string (e.g., `"D100"`)

### Example

```csharp
string addr = AddressHelper.BuildAddress(ExtendedDeviceType.D, 100);
Console.WriteLine(addr);  // "D100"
```

---

### `Is32BitDevice()`

```csharp
public static bool Is32BitDevice(ExtendedDeviceType type){
    uint val = (uint)type;
            return val == 0x4444 || val == 0x4452 || val == 0x4446 ||
                   val == 0x445758 || val == 0x445759 || val == 0x44574D ||
                   val == 0x445753 || val == 0x445754 || val == 0x445743 ||
                   val == 0x445254 || val == 0x445243;
}
```

### Purpose
- Checks if a device type is 32-bit.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type to check |

### Return Value
- `bool` - `true` if 32-bit, `false` otherwise

### Example

```csharp
if (AddressHelper.Is32BitDevice(ExtendedDeviceType.DD))
{
    Console.WriteLine("DD is 32-bit");
}
```

---
### `IsBitDevice()`

```csharp
public static bool IsBitDevice(ExtendedDeviceType type){
    uint val = (uint)type;
            return val == 0x58 || val == 0x59 || val == 0x4D || 
                   val == 0x53 || val == 0x54 || val == 0x43;
}
```

### Purpose
- Checks if a device type is a bit device.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type to check |

### Return Value

- `bool` - `true` if bit device, `false` otherwise

### Example
```csharp
if (AddressHelper.IsBitDevice(ExtendedDeviceType.X))
{
    Console.WriteLine("X is a bit device");
}
```

---
### `IsWordDevice()`
```csharp
public static bool IsWordDevice(ExtendedDeviceType type){
    uint val = (uint)type;
            return val == 0x5758 || val == 0x5759 || val == 0x574D ||
                   val == 0x5753 || val == 0x5754 || val == 0x5743 ||
                   val == 0x5254 || val == 0x5243;
}
```

### Purpose
- Checks if a device type is a 16-bit word device.

### Parameters
| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type to check |

### Return Value
- `bool` - `true` if 16-bit word device, `false` otherwise

### Example
```csharp
if (AddressHelper.IsWordDevice(ExtendedDeviceType.WS))
{
    Console.WriteLine("WS is a word device");
}
```

---
---

## Random Access Structures

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct RandomReadItem
{
    public uint deviceType;
    public ushort address;
    public byte isBit;
}

[StructLayout(LayoutKind.Sequential)]
public struct RandomWriteItem
{
    public uint deviceType;
    public ushort address;
    public byte isBit;
    public uint value;
}

[StructLayout(LayoutKind.Sequential)]
public struct RandomReadResult
{
    public byte success;
    public byte errorCode;
    public uint value;
}
```

---
---

## Class: PlcClient
### [`Function Reference`](#architecture)

### [`Connection Management`](#connection-management-1)

| Method | Description |
|---|---|
| [`Connect()`](#connect) | Connect via Ethernet (legacy) |
| [`ConnectEx()`](#connectex) | Connect via Ethernet/Serial/USB |
| [`Disconnect()`](#disconnect) | Disconnect from PLC |
| [`IsConnected()`](#isconnected) | Check connection status |

### [`Legacy Register Operations (D only)`](#legacy-register-operations-d-only-1)

| Method | Description |
|---|---|
| [`ReadRegister()`](#readregister) | Read 16-bit D register |
| [`WriteRegister()`](#writeregister) | Write 16-bit D register |
| [`ReadRegisters()`](#readregisters) | Batch read D registers |
| [`WriteRegisters()`](#writeregisters) | Batch write D registers |

### [`Word Device Operations (16-bit)`](#word-device-operations-16-bit-1)

| Method | Description |
|---|---|
| [`ReadWordDevice()`](#readworddevice) | Read 16-bit word device |
| [`WriteWordDevice()`](#writeworddevice) | Write 16-bit word device |

### [`Batch 16-bit Operations`](#batch-16-bit-operations-1)

| Method | Description |
|---|---|
| [`ReadRegistersEx()`](#readregistersex) | Batch read 16-bit any device |
| [`WriteRegistersEx()`](#writeregistersex) | Batch write 16-bit any device |

### [`Batch 32-bit Operations`](#batch-32-bit-operations-1)

| Method | Description |
|---|---|
| [`ReadRegisters32()`](#readregisters32) | Batch read 32-bit any device |
| [`WriteRegisters32()`](#writeregisters32) | Batch write 32-bit any device |

### [`Batch Discrete Operations`](#batch-discrete-operations-1)

| Method | Description |
|---|---|
| [`ReadDiscreteBatch()`](#readdiscretebatch) | Batch read bits |
| [`WriteDiscreteBatch()`](#writediscretebatch) | Batch write bits |

### [`Discrete Operations`](#discrete-operations-1)

| Method | Description |
|---|---|
| [`ReadBit()`](#readbit) | Read single bit |
| [`WriteBit()`](#writebit) | Write single bit |

### [`Typed Operations (Device Type + Address)`](#typed-operations-device-type--address-1)

| Method | Description |
|---|---|
| [`ReadUInt16()`](#preaduint16) | Read 16-bit unsigned |
| [`WriteUInt16()`](#writeuint16) | Write 16-bit unsigned |
| [`ReadInt16()`](#readint16) | Read 16-bit signed |
| [`WriteInt16()`](#writeint16) | Write 16-bit signed |
| [`ReadUInt32()`](#readuint32) | Read 32-bit unsigned |
| [`WriteUInt32()`](#writeuint32) | Write 32-bit unsigned |
| [`ReadInt32()`](#readint32) | Read 32-bit signed |
| [`WriteInt32()`](#writeint32) | Write 32-bit signed |
| [`ReadFloat()`](#readfloat) | Read IEEE 754 float |
| [`WriteFloat()`](#writefloat) | Write IEEE 754 float |

### [`Typed Operations (Marshal)`](#typed-operations-marshal-1)

| Method | Description |
|---|---|
| [`ReadUInt32Typed()`](#readuint32typed) | Read 32-bit via typed API |
| [`WriteUInt32Typed()`](#writeuint32typed) | Write 32-bit via typed API |
| [`ReadUInt16Typed()`](#readunit16typed) | Read 16-bit via typed API |
| [`WriteUInt16Typed()`](#writeuint16typed) | Write 16-bit via typed API |
| [`ReadBitTyped()`](#readbittyped) | Read bit via typed API |
| [`WriteBitTyped()`](#writebittyped) | Write bit via typed API |

### [`String Address Operations`](#string-address-operations-1)

| Method | Description |
|---|---|
| [`ReadUInt32()`](#readunit32_str) | Read 32-bit via string |
| [`WriteUInt32()](#writeuint32_str)` | Write 32-bit via string |
| [`ReadUInt16()`](#readuint16_str) | Read 16-bit via string |
| [`WriteUInt16()`](#writeuint16_str) | Write 16-bit via string |
| [`ReadFloat()`](#readfloat_str) | Read float via string |
| [`WriteFloat()`](#writefloa_strt) | Write float via string |
| [`ReadBit()`](#readbit_str) | Read bit via string |
| [`WriteBit()`](#writebit_str) | Write bit via string |

### [`PLC Control`](#plc-control-1)

| Method | Description |
|---|---|
| [`GetSystemStatus()`](#getsystemstatus) | Get PLC system status |
| [`SetRunStop()`](#setrunstop) | Control RUN/STOP |
| [`ControlDiscrete()`](#controldiscrete) | Single point control |
| [`ReadEnableStatus()`](#readenablestatus) | Read enable/disable status |

### [`Random Access`](#random-access-1)

| Method | Description |
|---|---|
| [`RandomRead()`](#randomread) | Random mixed read |
| [`RandomWrite()`](#randomwrite) | Random mixed write |

### [`Diagnostics & Configuration`](#diagnostics--configuration-1)

| Method | Description |
|---|---|
| [`LoopbackTest()`](#loopbacktest) | Communication test |
| [`GetLastError()`](#getlasterror) | Get last error |
| [`SetTimeout()`](#settimeout) | Set timeout |
| [`SetRetryCount()`](#setretrycount) | Set retry count |

----
----
# Detailed Function Documentation
### Connection Management
### `Connect()`

```csharp
public void Connect(ConnectionParams parameters){
    int result = plc_client_connect(_handle, ref parameters);
    if (result != 0)
        throw new Exception($"Connection failed: {GetLastError()}");
}
```

### Purpose
- Connects to a PLC via Ethernet (TCP/IP). This is the legacy connection method.

### Parameters
| Parameter | Type | Description |
|---|---|---|
| `parameters` | `ConnectionParams` | Connection parameters |

### Throws
- `Exception` - If connection fails

### Example
```csharp
var params = new ConnectionParams();
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

client.Connect(params);
Console.WriteLine("Connected!");
```

### Related Functions
- [`ConnectEx()`](#connectex) - Extended connection
- [`Disconnect()`](#disconnect) - Disconnect
- [`IsConnected()`](#isconnected) - Check connection

---
### `ConnectEx()`
```csharp
public void ConnectEx(ExtendedConnectionParams parameters){
    int result = plc_client_connect_ex(_handle, ref parameters);
    if (result != 0)
        throw new Exception($"Connection failed: {GetLastError()}");
}
```

### Purpose
- Connects to a PLC via Ethernet, Serial, or USB.

### Parameters
| Parameter | Type | Description |
|---|---|---|
| `parameters` | `ExtendedConnectionParams` | Extended connection parameters |

### Throws
- `Exception` - If connection fails

### **Example: Ethernet**

```csharp
var params = new ExtendedConnectionParams();
params.type = ConnectionType.ETHERNET;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;

client.ConnectEx(params);
```

### **Example: Serial**

```csharp
var params = new ExtendedConnectionParams();
params.type = ConnectionType.SERIAL;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM3";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';

client.ConnectEx(params);
```

### **Example: USB**

```csharp
var params = new ExtendedConnectionParams();
params.type = ConnectionType.USB;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM5";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';

client.ConnectEx(params);
```

### Related Functions
- [`Connect()`](#connect) - Legacy Ethernet connection
- [`Disconnect()`](#disconnect) - Disconnect

----
### `Disconnect()`
```csharp
public void Disconnect(){
    plc_client_disconnect(_handle);
}
```

### Purpose
- Disconnects from the PLC and closes the transport connection.

### Parameters
- None.

### Example
```csharp
client.Disconnect();
Console.WriteLine("Disconnected");
```

### Related Functions
- [`Connect()`](#connect) - Connect
- [`ConnectEx()`](#connectex) - Extended connect

---
### `IsConnected()`
```csharp
public bool IsConnected(){
    return plc_client_is_connected(_handle) != 0;
}
```

### Purpose
- Checks if the client is currently connected to a PLC.

### Parameters

- None.

### Return Value

- `bool` - `true` if connected, `false` otherwise

### Example

```csharp
if (client.IsConnected())
{
    Console.WriteLine("Connected to PLC");
}
else
{
    Console.WriteLine("Not connected");
}
```

### Related Functions
- [`Connect()`](#connect) - Connect
- [`ConnectEx()`](#connectex) - Extended connect

---
---

## Legacy Register Operations (D only)
### `ReadRegister()`

```csharp
public ushort ReadRegister(ushort address){
    ushort value;
    int result = plc_client_read_register(_handle, address, out value);
    if (result != 0)
        throw new Exception($"Read register failed: {GetLastError()}");
    return value;
}
```
### Purpose

- Reads a 16-bit value from a D register (Data Register).

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `address` | `ushort` | Register address (0-4095) |

### Return Value
- `ushort` - Read value

### Throws
- `Exception` - If read fails

### Example

```csharp
ushort value = client.ReadRegister(100);
Console.WriteLine($"D100 = {value}");
```

### Related Functions

- [`WriteRegister()`](#writeregister) - Write D register
- [`ReadRegisters()`](#readregisters) - Batch read

---

### `WriteRegister()`
```csharp
public void WriteRegister(ushort address, ushort value)
{
    int result = plc_client_write_register(_handle, address, value);
    if (result != 0)
        throw new Exception($"Write register failed: {GetLastError()}");
}
```

### Purpose
- Writes a 16-bit value to a D register (Data Register).

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `address` | `ushort` | Register address |
| `value` | `ushort` | Value to write |

### Throws
- `Exception` - If write fails

### Example

```csharp
client.WriteRegister(200, 12345);
Console.WriteLine("D200 = 12345 written");
```

### Related Functions

- [`ReadRegister()`](#readregister) - Read D register
- [`WriteRegisters()`](#writeregisters) - Batch write

---
##### `ReadRegisters()`

```csharp
public ushort[] ReadRegisters(ushort startAddress, ushort count){
    ushort[] values = new ushort[count];
    int result = plc_client_read_registers(_handle, startAddress, count, values);
    if (result != 0)
        throw new Exception($"Read registers failed: {GetLastError()}");
    return values;
}
```

### Purpose

- Batch reads multiple D registers.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of registers (1-64) |

### Return Value
- `ushort[]` - Array of read values

### Throws
- `Exception` - If read fails

### Example

```csharp
ushort[] values = client.ReadRegisters(100, 5);
for (int i = 0; i < 5; i++)
{
    Console.WriteLine($"D{100 + i} = {values[i]}");
}
```

### Related Functions
- [`WriteRegisters()`](#writeregisters) - Batch write

---
### `WriteRegisters()`

```csharp
public void WriteRegisters(ushort startAddress, ushort[] values){
    int result = plc_client_write_registers(_handle, startAddress, (ushort)values.Length, values);
    if (result != 0)
        throw new Exception($"Write registers failed: {GetLastError()}");
}
```

### Purpose
- Batch writes multiple D registers.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `startAddress` | `ushort` | Starting address |
| `values` | `ushort[]` | Values to write (1-64) |

### Throws

- `Exception` - If write fails

### Example

```csharp
ushort[] values = { 100, 200, 300 };
client.WriteRegisters(200, values);
Console.WriteLine("D200-D202 written");
```

### Related Functions
- [`ReadRegisters()`](#readregisters) - Batch read

---
---
## Word Device Operations (16-bit)
### `ReadWordDevice()`

```csharp
public ushort ReadWordDevice(ExtendedDeviceType type, ushort address){
    if (!AddressHelper.IsWordDevice(type))
        throw new ArgumentException($"Device type {type} is not a 16-bit word device");
    return ReadUInt16(type, address);
}
```

### Purpose

- Reads a 16-bit value from any word device type (WS, WT, WC, RT, RC, WX, WY, WM).

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value

- `ushort` - Read value

### Throws

- `Exception` - If read fails
- `ArgumentException` - If device type is not a word device

### Example

```csharp
// Read WS100 (Word Step)
ushort ws100 = client.ReadWordDevice(ExtendedDeviceType.WS, 100);
Console.WriteLine($"WS100 = {ws100}");

// Read RT50 (Retentive Timer)
ushort rt50 = client.ReadWordDevice(ExtendedDeviceType.RT, 50);
Console.WriteLine($"RT50 = {rt50}");
```

### Related Functions
- [`WriteWordDevice()`](#writeworddevice) - Write word device

---
### `WriteWordDevice()`

```csharp
public void WriteWordDevice(ExtendedDeviceType type, ushort address, ushort value){
    if (type != ExtendedDeviceType.WY && type != ExtendedDeviceType.WM && type != ExtendedDeviceType.WS)
        throw new ArgumentException($"Device type {type} is not writable");
    WriteUInt16(type, address, value);    
}
```

### Purpose
- Writes a 16-bit value to any writable word device type `(WS, WT, WC, RT, RC, WY, WM)`.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |
| `value` | `ushort` | Value to write |

### Throws

- `Exception` - If write fails
- `ArgumentException` - If device type is not writable

### Example

```csharp
// Write to WS200
client.WriteWordDevice(ExtendedDeviceType.WS, 200, 5678);
Console.WriteLine("WS200 = 5678 written");

// Write to RT50
client.WriteWordDevice(ExtendedDeviceType.RT, 50, 1234);
Console.WriteLine("RT50 = 1234 written");
```

### Related Functions
- [`ReadWordDevice()`](#readworddevice) - Read word device

---
---
## Batch 16-bit Operations
### `ReadRegistersEx()`

```csharp
public ushort[] ReadRegistersEx(ExtendedDeviceType type, ushort startAddress, ushort count){
    ushort[] values = new ushort[count];
    int result = plc_client_read_registers_ex(_handle, (uint)type, startAddress, count, values);
    if (result != 0)
        throw new Exception($"Batch read from {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
    return values;
}
```

### Purpose
- Batch reads multiple 16-bit values from any device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of values (1-64) |

### Return Value

- `ushort[]` - Array of read values

### Throws

- `Exception` - If read fails

### Example

```csharp
// Batch read WS100-WS104
ushort[] values = client.ReadRegistersEx(ExtendedDeviceType.WS, 100, 5);
for (int i = 0; i < 5; i++)
{
    Console.WriteLine($"WS{100 + i} = {values[i]}");
}
```

### Related Functions

- [`WriteRegistersEx()`](#writeregistersex) - Batch write 16-bit

---
### `WriteRegistersEx()`

```csharp
public void WriteRegistersEx(ExtendedDeviceType type, ushort startAddress, ushort[] values){
    int result = plc_client_write_registers_ex(_handle, (uint)type, startAddress, (ushort)values.Length, values);
    if (result != 0)
        throw new Exception($"Batch write to {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
}
```

### Purpose

- Batch writes multiple 16-bit values to any device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `ushort[]` | Values to write (1-64) |

### Throws

- `Exception` - If write fails

### Example

```csharp
// Batch write to RT50-RT52
ushort[] values = { 111, 222, 333 };
client.WriteRegistersEx(ExtendedDeviceType.RT, 50, values);
Console.WriteLine("RT50-RT52 written");
```

### Related Functions

- [`ReadRegistersEx()`](#readregistersex) - Batch read 16-bit

---
---

## Batch 32-bit Operations
### `ReadRegisters32()`

```csharp
public uint[] ReadRegisters32(ExtendedDeviceType type, ushort startAddress, ushort count){
    uint[] values = new uint[count];
    int result = plc_client_read_registers_32(_handle, (uint)type, startAddress, count, values);
    if (result != 0)
        throw new Exception($"Batch read 32-bit from {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
    return values;
}
```

### Purpose

- Batch reads multiple 32-bit values from any 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of values (1-32) |

### Return Value

- `uint[]` - Array of read values

### Throws

- `Exception` - If read fails

### Example

```csharp
// Batch read DD100-DD103
uint[] values = client.ReadRegisters32(ExtendedDeviceType.DD, 100, 4);
for (int i = 0; i < 4; i++)
{
    Console.WriteLine($"DD{100 + i} = {values[i]} (0x{values[i]:X8})");
}
```

### Related Functions

- [`WriteRegisters32()`](#writeregisters32) - Batch write 32-bit

---

### `WriteRegisters32()`

```csharp
public void WriteRegisters32(ExtendedDeviceType type, ushort startAddress, uint[] values){
    int result = plc_client_write_registers_32(_handle, (uint)type, startAddress, (ushort)values.Length, values);
    if (result != 0)
        throw new Exception($"Batch write 32-bit to {AddressHelper.BuildAddress(type, startAddress)} failed: {GetLastError()}");
}
```

### Purpose

- Batch writes multiple 32-bit values to any 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `uint[]` | Values to write (1-32) |

### Throws

- `Exception` - If write fails

### Example

```csharp
// Batch write to DD200-DD202
uint[] values = { 0x11111111, 0x22222222, 0x33333333 };
client.WriteRegisters32(ExtendedDeviceType.DD, 200, values);
Console.WriteLine("DD200-DD202 written");
```

### Related Functions
- [`ReadRegisters32()`](#readregisters32) - Batch read 32-bit

---
---

## Batch Discrete Operations
### `ReadDiscreteBatch()`

```csharp
public byte[] ReadDiscreteBatch(DeviceType deviceType, ushort startAddress, ushort count){
    byte[] values = new byte[count];
    int result = plc_client_read_discrete_batch(_handle, (byte)deviceType, startAddress, count, values);
    if (result != 0)
         throw new Exception($"Batch read discrete from {deviceType}{startAddress} failed: {GetLastError()}");
    return values;
}
```

### Purpose

- Batch reads multiple discrete (bit) values from any bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `deviceType` | `DeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of bits (1-256) |

### Return Value

- `byte[]` - Array of bit values (0 or 1)

### Throws

- `Exception` - If read fails

### Example

```csharp
byte[] values = client.ReadDiscreteBatch(DeviceType.Y, 0, 8);
Console.Write("Y0-Y7: ");
for (int i = 0; i < 8; i++)
{
    Console.Write(values[i]);
}
Console.WriteLine();
```

### Related Functions

- [`WriteDiscreteBatch()`](#writediscretebatch) - Batch write bits

---
### `WriteDiscreteBatch()`

```csharp
public void WriteDiscreteBatch(DeviceType deviceType, ushort startAddress, byte[] values){
    int result = plc_client_write_discrete_batch(_handle, (byte)deviceType, startAddress, (ushort)values.Length, values);
    if (result != 0)
        throw new Exception($"Batch write discrete to {deviceType}{startAddress} failed: {GetLastError()}");
}
```

### Purpose

- Batch writes multiple discrete (bit) values to any writable bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `deviceType` | `DeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `byte[]` | Array of bit values (0 or 1) |

### Throws

`Exception` - If write fails

### Example

```csharp
byte[] pattern = { 1, 0, 1, 0, 1, 0, 1, 0 };
client.WriteDiscreteBatch(DeviceType.Y, 0, pattern);
Console.WriteLine("Pattern written to Y0-Y7");
```

### Related Functions

- [`ReadDiscreteBatch()`](#readdiscretebatch) - Batch read bits

---
---
### Discrete Operations
### `ReadBit()`

```csharp
public bool ReadBit(ExtendedDeviceType type, ushort address){
    byte value;
    int result = plc_client_read_discrete_single(_handle, (byte)type, address, out value);
    if (result != 0)
         throw new Exception($"Read bit from {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
    return value != 0;
}
```

### Purpose

- Reads a bit value from any bit device type using `ExtendedDeviceType`.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value

- `bool` - `true` if ON, `false` if OFF

### Throws
- `Exception` - If read fails

### Example

```csharp
bool x0 = client.ReadBit(ExtendedDeviceType.X, 0);
bool y10 = client.ReadBit(ExtendedDeviceType.Y, 10);
bool m100 = client.ReadBit(ExtendedDeviceType.M, 100);

Console.WriteLine($"X0 = {(x0 ? "ON" : "OFF")}");
```

### Related Functions

- [`WriteBit()`](#writebit) - Write bit

---
### `WriteBit()`

```csharp
public void WriteBit(ExtendedDeviceType type, ushort address, bool value){
    int result = plc_client_write_discrete_single(_handle, (byte)type, address, (byte)(value ? 1 : 0));
    if (result != 0)
        throw new Exception($"Write bit to {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
}
```

### Purpose

- Writes a bit value to any writable bit device type using `ExtendedDeviceType`.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |
| `value` | `bool` | `true`=ON, `false`=OFF |

### Throws

- `Exception` - If write fails

### Example

```csharp
client.WriteBit(ExtendedDeviceType.Y, 10, true);    // Y10 = ON
client.WriteBit(ExtendedDeviceType.M, 100, false);  // M100 = OFF
```

### Related Functions
- [`ReadBit()`](#readbit) - Read bit

---
---

## Typed Operations (Device Type + Address)
### `ReadUInt16()`

```csharp
public ushort ReadUInt16(ExtendedDeviceType type, ushort address){
    ushort value;
    int result = plc_client_read_register_ex(_handle, (uint)type, address, out value);
    if (result != 0)
        throw new Exception($"Read UInt16 from {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
    return value;
}
```

### Purpose

- Reads a 16-bit unsigned value from any 16-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value

- `ushort` - Read value

### Throws

- `Exception` - If read fails

### Example

```csharp
ushort d100 = client.ReadUInt16(ExtendedDeviceType.D, 100);
ushort ws100 = client.ReadUInt16(ExtendedDeviceType.WS, 100);
ushort rt50 = client.ReadUInt16(ExtendedDeviceType.RT, 50);
```

### Related Functions

- [`WriteUInt16()`](#writeuint16) - Write 16-bit

---
### `WriteUInt16()`

```csharp
public void WriteUInt16(ExtendedDeviceType type, ushort address, ushort value){
    int result = plc_client_write_register_ex(_handle, (uint)type, address, value);
    if (result != 0)
        throw new Exception($"Write UInt16 to {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
}
```

### Purpose

- Writes a 16-bit unsigned value to any writable 16-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |
| `value` | `ushort` | Value to write |

### Throws

- `Exception` - If write fails

### Example

```csharp
client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);
client.WriteUInt16(ExtendedDeviceType.WS, 200, 5678);
```

### Related Functions

- [`ReadUInt16()`](#readuint16) - Read 16-bit

---
### `ReadInt16()`
```csharp
public short ReadInt16(ExtendedDeviceType type, ushort address){
    return (short)ReadUInt16(type, address);
}
```

### Purpose
- Reads a 16-bit signed value from any 16-bit device type.

### Parameters
| Parameter	|   Type	            |   Description|
|-----------|-----------------------|---------|   
| `type`	    |   `ExtendedDeviceType`	|   Device type|   
| `address`	|   `ushort`	            |   Device address|    

### Return Value
- `short` - Read value (-32768 to 32767)

### Throws
- `Exception` - If read fails

### Example
```csharp
short d100 = client.ReadInt16(ExtendedDeviceType.D, 100);
short ws100 = client.ReadInt16(ExtendedDeviceType.WS, 100);

Console.WriteLine($"D100 = {d100}");
Console.WriteLine($"WS100 = {ws100}");
```

### Related Functions
- [`WriteInt16()`] - Write 16-bit signed
- [`ReadUInt16()`] - Read 16-bit unsigned

--- 
###  `WriteInt16()`
```csharp
public void WriteInt16(ExtendedDeviceType type, ushort address, short value){
    WriteUInt16(type, address, (ushort)value);
}
```

### Purpose
- Writes a 16-bit signed value to any writable 16-bit device type.

### Parameters
|   Parameter	|   Type	        |   Description|   
|----------------|----------------|------------|
|   `type`	|   `ExtendedDeviceType`	|   Device type|   
|   `address`	|   `ushort`	            |   Device address|    
|   `value`	|   `short`	            |   Value to write (-32768 to 32767)|  

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteInt16(ExtendedDeviceType.D, 200, -12345);
client.WriteInt16(ExtendedDeviceType.WS, 200, -5678);
```

### Related Functions
- [`ReadInt16()`](#readint16) - Read 16-bit signed
- [`WriteUInt16()`](#writeuint16) - Write 16-bit unsigned

---
### `ReadUInt32()`

```csharp
public uint ReadUInt32(ExtendedDeviceType type, ushort address){
    uint value;
    int result = plc_client_read_register_32(_handle, (uint)type, address, out value);
    if (result != 0)
        throw new Exception($"Read UInt32 from {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
    return value;
}
```

### Purpose

- Reads a 32-bit unsigned value from any 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value

- `uint` - Read value

### Throws

- `Exception` - If read fails

### Example

```csharp
uint dd100 = client.ReadUInt32(ExtendedDeviceType.DD, 100);
uint dr200 = client.ReadUInt32(ExtendedDeviceType.DR, 200);
```

### Related Functions

- [`WriteUInt32()`](#writeuint32) - Write 32-bit

---
### `WriteUInt32()`

```csharp
public void WriteUInt32(ExtendedDeviceType type, ushort address, uint value){
    int result = plc_client_write_register_32(_handle, (uint)type, address, value);
    if (result != 0)
        throw new Exception($"Write UInt32 to {AddressHelper.BuildAddress(type, address)} failed: {GetLastError()}");
}
```

### Purpose

- Writes a 32-bit unsigned value to any writable 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |
| `value` | `uint` | Value to write |

### Throws
- `Exception` - If write fails

### Example

```csharp
client.WriteUInt32(ExtendedDeviceType.DD, 300, 0x12345678);
client.WriteUInt32(ExtendedDeviceType.DR, 400, 0xAABBCCDD);
```

### Related Functions

- [`ReadUInt32()`](#readuint32) - Read 32-bit

---
### `ReadInt32()`
```csharp
public int ReadInt32(ExtendedDeviceType type, ushort address){
    return (int)ReadUInt32(type, address);
}
```

### Purpose
- Reads a 32-bit signed value from any 32-bit device type.

### Parameters
|   Parameter	|   Type	|   Description|   
|---------------|--------------|----------|
|   `type`	|   `ExtendedDeviceType`	|   Device type|   
|   `address`	|   `ushort`	|   Device address|    

### Return Value
- `int` - Read value (-2147483648 to 2147483647)

### Throws
- `Exception` - If read fails

### Example
```csharp
int dd100 = client.ReadInt32(ExtendedDeviceType.DD, 100);
int dr200 = client.ReadInt32(ExtendedDeviceType.DR, 200);

Console.WriteLine($"DD100 = {dd100}");
Console.WriteLine($"DR200 = {dr200}");
```

### Related Functions
- [`WriteInt32()`](#writeint32) - Write 32-bit signed
- [`ReadUInt32()`](#readuint32) - Read 32-bit unsigned

---
### `WriteInt32()`
```csharp
public void WriteInt32(ExtendedDeviceType type, ushort address, int value){
    WriteUInt32(type, address, (uint)value);
}
```

### Purpose
- Writes a 32-bit signed value to any writable 32-bit device type.

### Parameters
|   Parameter	|   Type	|   Description| 
|--------------|-----------|-------------|
|   `type`	|   `ExtendedDeviceType`	|   Device type|   
|   `address`	|   `ushort`	|   Device address|    
|   `value`	|   `int`	|   Value to write|    

### Throws
Exception - If write fails

### Example
csharp
client.WriteInt32(ExtendedDeviceType.DD, 300, -12345678);
client.WriteInt32(ExtendedDeviceType.DR, 400, -98765432);

### Related Functions
ReadInt32() - Read 32-bit signed
WriteUInt32() - Write 32-bit unsigned

---
### `ReadFloat()`

```csharp
public float ReadFloat(ExtendedDeviceType type, ushort address){
    uint intValue = ReadUInt32(type, address);
    return BitConverter.Int32BitsToSingle((int)intValue);
}
```

### Purpose

- Reads an IEEE 754 float value from any 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

### Return Value

- `float` - Read float value

### Throws

- `Exception` - If read fails

### Example

```csharp
// Most common use case - DR as float
float pressure = client.ReadFloat(ExtendedDeviceType.DR, 100);
float temperature = client.ReadFloat(ExtendedDeviceType.DD, 200);

Console.WriteLine($"Pressure = {pressure:F2} kPa");
```

### Related Functions

- [`WriteFloat()`](#writefloat) - Write float

---
### `WriteFloat()`

```csharp
public void WriteFloat(ExtendedDeviceType type, ushort address, float value){
    WriteUInt32(type, address, (uint)BitConverter.SingleToInt32Bits(value));
}
```

### Purpose
- Writes an IEEE 754 float value to any writable 32-bit device type.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |
| `value` | `float` | Float value to write |

### Throws
- `Exception` - If write fails

### Example

```csharp
client.WriteFloat(ExtendedDeviceType.DR, 200, 123.456f);
client.WriteFloat(ExtendedDeviceType.DD, 300, 3.14159f);
```

### Related Functions
- [`ReadFloat()`](#readfloat) - Read float

----
----

## Typed Operations (Marshal)

### `ReadUInt32Typed()`

```csharp
public uint ReadUInt32Typed(string address){
    IntPtr ptr = Marshal.AllocHGlobal(4);
    try
    {
        int result = plc_client_read_typed(_handle, address, (int)DataType.DWORD, ptr);
        if (result != 0)
            throw new Exception($"Read UInt32 from {address} failed: {GetLastError()}");
        return (uint)Marshal.PtrToStructure(ptr, typeof(uint));
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose

- Reads a 32-bit unsigned value using the typed API with Marshal.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `address` | `string` | String address |

### Return Value

- `uint` - Read value

### Throws

- `Exception` - If read fails

### Example

```csharp
uint value = client.ReadUInt32Typed("DD100");
Console.WriteLine($"DD100 = {value}");
```

### Related Functions

- [`WriteUInt32Typed()`](#writeuint32typed) - Write 32-bit via typed API

---
### `WriteUInt32Typed()`

```csharp
public void WriteUInt32Typed(string address, uint value){
    IntPtr ptr = Marshal.AllocHGlobal(4);
    try
    {
        Marshal.StructureToPtr(value, ptr, false);
        int result = plc_client_write_typed(_handle, address, (int)DataType.DWORD, ptr);
        if (result != 0)
            throw new Exception($"Write UInt32 to {address} failed: {GetLastError()}");
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose

- Writes a 32-bit unsigned value using the typed API with Marshal.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `address` | `string` | String address |
| `value` | `uint` | Value to write |

### Throws

-  `Exception` - If write fails

### Example

```csharp
client.WriteUInt32Typed("DD300", 0x12345678);
```

### Related Functions

- [`ReadUInt32Typed()`](#readuint32typed) - Read 32-bit via typed API

---
### `ReadUInt16Typed()`
```csharp
public ushort ReadUInt16Typed(string address){
    IntPtr ptr = Marshal.AllocHGlobal(2);
    try
    {
        int result = plc_client_read_typed(_handle, address, (int)DataType.WORD, ptr);
        if (result != 0)
            throw new Exception($"Read UInt16 from {address} failed: {GetLastError()}");
        return (ushort)Marshal.PtrToStructure(ptr, typeof(ushort));
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Reads a 16-bit unsigned value using the typed API with Marshal.

### Parameters
| Parameter   | Type      | Description      |
|-------------|-----------|------------------|
| `address`   | `string`  | String address   |

### Return Value
- `ushort` - Read value

### Throws
- `Exception` - If read fails

### Example
```csharp
ushort value = client.ReadUInt16Typed("D100");
Console.WriteLine($"D100 = {value}");
```

### Related Functions
- [`WriteUInt16Typed()`](#writeuint16typed) - Write 16-bit via typed API

---
### `WriteUInt16Typed()`
```csharp
public void WriteUInt16Typed(string address, ushort value){
    IntPtr ptr = Marshal.AllocHGlobal(2);
    try
    {
        Marshal.StructureToPtr(value, ptr, false);
        int result = plc_client_write_typed(_handle, address, (int)DataType.WORD, ptr);
        if (result != 0)
            throw new Exception($"Write UInt16 to {address} failed: {GetLastError()}");
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Writes a 16-bit unsigned value using the typed API with Marshal.

### Parameters
| Parameter   | Type      | Description      |
|-------------|-----------|------------------|
| `address`   | `string`  | String address   |
| `value`     | `ushort`  | Value to write   |

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteUInt16Typed("D200", 12345);
```

### Related Functions
- [`ReadUInt16Typed()`](#readuint16typed) - Read 16-bit via typed API

---
### `ReadBitTyped()`
``` csharp
public bool ReadBitTyped(string address){
    IntPtr ptr = Marshal.AllocHGlobal(1);
    try
    {
        int result = plc_client_read_typed(_handle, address, (int)DataType.BIT, ptr);
        if (result != 0)
            throw new Exception($"Read bit from {address} failed: {GetLastError()}");
        byte value = (byte)Marshal.PtrToStructure(ptr, typeof(byte));
        return value != 0;
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Reads a bit value using the typed API with Marshal.

### Parameters
| Parameter   | Type      | Description                          |
|-------------|-----------|--------------------------------------|
| `address`   | `string`  | String address (e.g., "X0", "Y10")   |

### Return Value
- `bool` - true if ON, false if OFF

### Throws
- `Exception` - If read fails

### Example
```csharp
bool x0 = client.ReadBitTyped("X0");
bool y10 = client.ReadBitTyped("Y10");

Console.WriteLine($"X0 = {(x0 ? "ON" : "OFF")}");
```

### Related Functions
- [`WriteBitTyped()`](#writebittyped) - Write bit via typed API

----
### `WriteBitTyped()`
```csharp
public void WriteBitTyped(string address, bool value){
    IntPtr ptr = Marshal.AllocHGlobal(1);
    try
    {
        byte val = (byte)(value ? 1 : 0);
        Marshal.StructureToPtr(val, ptr, false);
        int result = plc_client_write_typed(_handle, address, (int)DataType.BIT, ptr);
        if (result != 0)
            throw new Exception($"Write bit to {address} failed: {GetLastError()}");
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Writes a bit value using the typed API with Marshal.

### Parameters
| Parameter   | Type      | Description             |
|-------------|-----------|-------------------------|
| `address`   | `string`  | String address          |
| `value`     | `bool`    | true=ON, false=OFF      |

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteBitTyped("Y10", true);    // Y10 = ON
client.WriteBitTyped("M100", false);  // M100 = OFF
```

### Related Functions
- [`ReadBitTyped()`](#readbittyped) - Read bit via typed API

---
---
## String Address Operations
### ReadUInt16()_str
```csharp
public ushort ReadUInt16(string address){
    uint value;
    int result = plc_client_read_string(_handle, address, out value);
    if (result != 0)
        throw new Exception($"Read {address} failed: {GetLastError()}");
    return value;
}
```

### Purpose
- Reads a 16-bit unsigned value from any device type using a string address.

### Parameters
| Parameter   | Type      | Description        |
|-------------|-----------|--------------------|
| `address`   | `string`  | String address     |

### Return Value
- `ushort` - Read value

### Throws
- `Exception` - If read fails

### Example
```csharp
ushort d100 = client.ReadUInt16("D100");
ushort ws100 = client.ReadUInt16("WS100");

Console.WriteLine($"D100 = {d100}");
```
### Related Functions
- [`WriteUInt16()_str`](#writeuint16_str) - Write 16-bit via string

---

### `WriteUInt16()_str`
```csharp
public void WriteUInt16(string address, ushort value){
    int result = plc_client_write_string(_handle, address, value);
    if (result != 0)
        throw new Exception($"Write {address} failed: {GetLastError()}");
}
```

### Purpose
- Writes a 16-bit unsigned value to any device type using a string address.

### Parameters
| Parameter   | Type      | Description        |
|-------------|-----------|--------------------|
| `address`   | `string`  | String address     |
| `value`     | `ushort`  | Value to write     |

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteUInt16("D200", 12345);
client.WriteUInt16("WS200", 5678);
```

### Related Functions
- [`ReadUInt16()_str`](#readuint16_str) - Read 16-bit via string

---

### `ReadUInt32()_str`
```csharp
public uint ReadUInt32(string address){
    uint value;
    int result = plc_client_read_string(_handle, address, out value);
    if (result != 0)
        throw new Exception($"Read {address} failed: {GetLastError()}");
    return value;
}
```

### Purpose
- Reads a 32-bit unsigned value from any device type using a string address.

### Parameters
| Parameter   | Type      | Description        |
|-------------|-----------|--------------------|
| `address`   | `string`  | String address     |

### Return Value
- `uint` - Read value

### Throws
- `Exception` - If read fails

### Example
```csharp
uint dd100 = client.ReadUInt32("DD100");
uint dr200 = client.ReadUInt32("DR200");

Console.WriteLine($"DD100 = {dd100} (0x{dd100:X8})");
```

### Related Functions
- [`WriteUInt32()_str`](#writeuint32_str) - Write 32-bit via string

---

### `WriteUInt32()_str`
```csharp
public void WriteUInt32(string address, uint value){
    int result = plc_client_write_string(_handle, address, value);
    if (result != 0)
        throw new Exception($"Write {address} failed: {GetLastError()}");
}
```

### Purpose
- Writes a 32-bit unsigned value to any device type using a string address.

### Parameters
| Parameter   | Type      | Description        |
|-------------|-----------|--------------------|
| `address`   | `string`  | String address     |
| `value`     | `uint`    | Value to write     |

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteUInt32("DD300", 0x12345678);
client.WriteUInt32("DR400", 0xAABBCCDD);
```

### Related Functions
- [`ReadUInt32()_str`](#readuint32_str) - Read 32-bit via string

---
### `ReadFloat()_str`
```csharp
public float ReadFloat(string address){
    IntPtr ptr = Marshal.AllocHGlobal(4);
    try
    {
        int result = plc_client_read_typed(_handle, address, (int)DataType.FLOAT, ptr);
        if (result != 0)
            throw new Exception($"Read float from {address} failed: {GetLastError()}");
                return (float)Marshal.PtrToStructure(ptr, typeof(float));
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Reads an IEEE 754 float value from any 32-bit device type using a string address.

### Parameters
| Parameter   | Type      | Description                          |
|-------------|-----------|--------------------------------------|
| `address`   | `string`  | String address (e.g., "DR100")       |

### Return Value
- `float` - Read float value

### Throws
- `Exception` - If read fails

### Example
```csharp
// Most common use case - DR as float
float pressure = client.ReadFloat("DR100");
float temperature = client.ReadFloat("DD200");

Console.WriteLine($"Pressure = {pressure:F2} kPa");
```

### Related Functions
- [`WriteFloat()_str`](#writefloat_str) - Write float via string

----
### `WriteFloat()_str`
```csharp
public void WriteFloat(string address, float value){
    IntPtr ptr = Marshal.AllocHGlobal(4);
    try
    {
        Marshal.StructureToPtr(value, ptr, false);
        int result = plc_client_write_typed(_handle, address, (int)DataType.FLOAT, ptr);
        if (result != 0)
            throw new Exception($"Write float to {address} failed: {GetLastError()}");
    }
    finally
    {
        Marshal.FreeHGlobal(ptr);
    }
}
```

### Purpose
- Writes an IEEE 754 float value to any writable 32-bit device type using a string address.

### Parameters
| Parameter   | Type      | Description        |
|-------------|-----------|--------------------|
| `address`   | `string`  | String address     |
| `value`     | `float`   | Float value to write |
### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteFloat("DR200", 123.456f);
client.WriteFloat("DD300", 3.14159f);
client.WriteFloat("DF400", -987.654f);
```

### Related Functions
- [`ReadFloat()_str`](#readfloat_str) - Read float via string

---
### `ReadBit()_str`
```csharp
public bool ReadBit(string address)
```

### Purpose
- Reads a bit value from any bit device type using a string address.

### Parameters
| Parameter   | Type      | Description                          |
|-------------|-----------|--------------------------------------|
| `address`   | `string`  | String address (e.g., "X0", "Y10")   |

### Return Value
- `bool` - true if ON, false if OFF

### Throws
- `Exception` - If read fails

### Example
```csharp
bool x0 = client.ReadBit("X0");
bool y10 = client.ReadBit("Y10");
bool m100 = client.ReadBit("M100");

Console.WriteLine($"X0 = {(x0 ? "ON" : "OFF")}");
```

### Related Functions
- [`WriteBit()_str`](#writebit_str) - Write bit via string

---
### `WriteBit()_str` 
```csharp
public void WriteBit(string address, bool value)
```

### Purpose
- Writes a bit value to any writable bit device type using a string address.

### Parameters
| Parameter   | Type      | Description             |
|-------------|-----------|-------------------------|
| `address`   | `string`  | String address          |
| `value`     | `bool`    | true=ON, false=OFF      |

### Throws
- `Exception` - If write fails

### Example
```csharp
client.WriteBit("Y10", true);    // Y10 = ON
client.WriteBit("M100", false);  // M100 = OFF
```

### Related Functions
- [`ReadBit()_str`](#readbit_str) - Read bit via string

---
---
## PLC Control
### `GetSystemStatus()`

```csharp
public SystemStatus GetSystemStatus(){
    SystemStatus status;
    int result = plc_client_get_system_status(_handle, out status);
    if (result != 0)
        throw new Exception($"Get system status failed: {GetLastError()}");
    return status;
}
```

### Purpose

- Reads the PLC system status.

### Parameters

- None.

### Return Value

- `SystemStatus` - Structure containing all status fields

### Throws

- `Exception` - If read fails

### Example

```csharp
SystemStatus status = client.GetSystemStatus();

Console.WriteLine($"RUN: {(status.IsRunning ? "RUNNING" : "STOPPED")}");
Console.WriteLine($"Battery: {(status.BatteryLow ? "LOW" : "OK")}");
Console.WriteLine($"SD Card: {(status.MemoryCardPresent ? "Present" : "None")}");
Console.WriteLine($"WDT: {(status.WatchdogTimeout ? "TIMEOUT" : "OK")}");

// Or use ToString()
Console.WriteLine(status.ToString());
```

### Related Functions

- [`SetRunStop()`](#setrunstop) - Control RUN/STOP

---
### `SetRunStop()`

```csharp
public void SetRunStop(bool run){
    int result = plc_client_set_run_stop(_handle, (byte)(run ? 1 : 0));
    if (result != 0)
        throw new Exception($"Set RUN/STOP failed: {GetLastError()}");
}
```

### Purpose
- Controls PLC execution state (RUN or STOP).

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `run` | `bool` | `true`=RUN, `false`=STOP |

### Throws

- `Exception` - If command fails

##  ⚠️ **Warning**: **Use this function with caution! Stopping a PLC will halt program execution.*

### Example

```csharp
// Stop PLC
client.SetRunStop(false);
Console.WriteLine("PLC STOPPED");

// Run PLC
client.SetRunStop(true);
Console.WriteLine("PLC RUNNING");
```

### Related Functions

- [`GetSystemStatus()`](#getsystemstatus) - Read current state

---
### `ControlDiscrete()`

```csharp
public void ControlDiscrete(DeviceType deviceType, ushort address, DiscreteAction action){
    int result = plc_client_control_discrete(_handle, (byte)deviceType, address, (byte)action);
    if (result != 0)
        throw new Exception($"Control discrete failed: {GetLastError()}");
}
```

### Purpose

- Performs single discrete control operations (ENABLE, DISABLE, SET, RESET).

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `deviceType` | `DeviceType` | Device type |
| `address` | `ushort` | Device address |
| `action` | `DiscreteAction` | Control action |

### Throws

- `Exception` - If command fails

### Example

```csharp
// Enable Y10 (Force ON)
client.ControlDiscrete(DeviceType.Y, 10, DiscreteAction.Enable);

// Disable Y10 (Force OFF)
client.ControlDiscrete(DeviceType.Y, 10, DiscreteAction.Disable);
```

### Related Functions

- [`ReadEnableStatus()`](#readenablestatus) - Read enable status

---
### `ReadEnableStatus()`

```csharp
public bool[] ReadEnableStatus(DeviceType deviceType, ushort startAddress, ushort count){
    byte[] enabled = new byte[count];
    int result = plc_client_read_enable_status(_handle, (byte)deviceType, startAddress, count, enabled);
    if (result != 0)
        throw new Exception($"Read enable status failed: {GetLastError()}");
    
    bool[] results = new bool[count];
    for (int i = 0; i < count; i++)
        results[i] = enabled[i] != 0;
    return results;
}
```

### Purpose

- Reads the ENABLE/DISABLE status of discrete points.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `deviceType` | `DeviceType` | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of points (1-256) |

### Return Value

- `bool[]` - Enable status (`true`=ENABLED, `false`=DISABLED)

### Throws

- `Exception` - If read fails

### Example

```csharp
bool[] enabled = client.ReadEnableStatus(DeviceType.Y, 0, 8);
for (int i = 0; i < 8; i++)
{
    Console.WriteLine($"Y{i}: {(enabled[i] ? "ENABLED" : "DISABLED")}");
}
```

### Related Functions

- [`ControlDiscrete()`](#controldiscrete) - Control enable/disable

---
---
## Random Access
### `RandomRead()`

```csharp
public RandomReadResult[] RandomRead(RandomReadItem[] items){
    var results = new RandomReadResult[items.Length];
    int result = plc_client_random_read(_handle, items, (ushort)items.Length, results);
    if (result != 0)
        throw new Exception($"Random read failed: {GetLastError()}");
    return results;
}
```

### Purpose

- Performs random mixed read - reads multiple non-contiguous items of different types in a single request.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `items` | `RandomReadItem[]` | Array of items to read (1-64) |

### Return Value

- `RandomReadResult[]` - Array of read results

### Throws

- `Exception` - If read fails

### Example

```csharp
var items = new RandomReadItem[]
{
    new RandomReadItem { deviceType = 0x44, address = 100, isBit = 0 },    // D100
    new RandomReadItem { deviceType = 0x4D, address = 50, isBit = 1 },      // M50
    new RandomReadItem { deviceType = 0x4444, address = 200, isBit = 0 }    // DD200
};

var results = client.RandomRead(items);

Console.WriteLine($"D100 = {results[0].value}");
Console.WriteLine($"M50 = {(results[1].value != 0 ? "ON" : "OFF")}");
Console.WriteLine($"DD200 = {results[2].value} (0x{results[2].value:X8})");
```

### Related Functions

- [`RandomWrite()`](#randomwrite) - Random mixed write

---
### `RandomWrite()`

```csharp
public void RandomWrite(RandomWriteItem[] items){
    int result = plc_client_random_write(_handle, items, (ushort)items.Length);
    if (result != 0)
        throw new Exception($"Random write failed: {GetLastError()}");
}
```

### Purpose

- Performs random mixed write - writes multiple non-contiguous items of different types in a single request.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `items` | `RandomWriteItem[]` | Array of items to write (1-32) |

### Throws

- `Exception` - If write fails

### Example

```csharp
var items = new RandomWriteItem[]
{
    new RandomWriteItem { deviceType = 0x44, address = 300, isBit = 0, value = 12345 },
    new RandomWriteItem { deviceType = 0x4D, address = 100, isBit = 1, value = 1 },
    new RandomWriteItem { deviceType = 0x4444, address = 400, isBit = 0, value = 0x12345678 }
};

client.RandomWrite(items);
Console.WriteLine("All items written in ONE request!");
```

### Related Functions

- [`RandomRead()`](#randomread) - Random mixed read

----
----

## Diagnostics & Configuration
### `LoopbackTest()`

```csharp
public byte[] LoopbackTest(byte[] testData){
    byte[] response = new byte[testData.Length];
    UIntPtr responseLen = new UIntPtr((uint)response.Length);
    int result = plc_client_loopback_test(_handle, testData, testData.Length, response, ref responseLen);
    if (result != 0)
        throw new Exception($"Loopback test failed: {GetLastError()}");
    
    int len = (int)responseLen.ToUInt32();
    Array.Resize(ref response, len);
    return response; 
}
```

### Purpose
- Performs a loopback test - PLC echoes back the sent data.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `testData` | `byte[]` | Data to send |

### Return Value

- `byte[]` - Echoed data from PLC

### Throws

- `Exception` - If test fails

### Example

```csharp
byte[] testData = Encoding.ASCII.GetBytes("Hello PLC!");
byte[] response = client.LoopbackTest(testData);

if (testData.SequenceEqual(response))
{
    Console.WriteLine("Loopback PASSED!");
}
else
{
    Console.WriteLine("Loopback FAILED!");
}
```
---

### `GetLastError()`

```csharp
public string GetLastError(){
    IntPtr errorPtr = plc_client_get_last_error_string(_handle);
    return Marshal.PtrToStringAnsi(errorPtr) ?? "Unknown error";
}
```

### Purpose

- Returns the last error message.

### Parameters
- None.

### Return Value

- `string` - Error message

### Example

```csharp
try
{
    client.ReadRegister(100);
}
catch (Exception)
{
    Console.WriteLine($"Error: {client.GetLastError()}");
}
```

---
### `SetTimeout()`

```csharp
public void SetTimeout(int timeoutMs){
    plc_client_set_timeout(_handle, timeoutMs);
}
```

### Purpose

- Sets the timeout for communication operations.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `timeoutMs` | `int` | Timeout in milliseconds |

### Example

```csharp
client.SetTimeout(5000);  // 5 second timeout
```

---
### `SetRetryCount()`

```csharp
public void SetRetryCount(int retryCount){
    plc_client_set_retry_count(_handle, retryCount);
}
```

### Purpose

- Sets the number of retry attempts for failed operations.

### Parameters

| Parameter | Type | Description |
|---|---|---|
| `retryCount` | `int` | Number of retries |

### Example

```csharp
client.SetRetryCount(5);  // 5 retry attempts
```

---
## Complete Usage Example

```csharp
using MPlc;
using System;
using System.Text;

class Program
{
    static void Main()
    {
        using (var client = new PlcClient())
        {
            try
            {
                // Connect via Ethernet
                var params = new ConnectionParams();
                params.ipAddress = "192.168.2.4";
                params.port = 501;
                params.timeoutMs = 3000;
                params.retryCount = 3;
                params.stationId = 1;

                client.Connect(params);
                Console.WriteLine("Connected!");

                // Read D100
                ushort d100 = client.ReadRegister(100);
                Console.WriteLine($"D100 = {d100}");

                // Write to D200
                client.WriteRegister(200, 12345);
                Console.WriteLine("D200 = 12345 written");

                // Read WS100
                ushort ws100 = client.ReadWordDevice(ExtendedDeviceType.WS, 100);
                Console.WriteLine($"WS100 = {ws100}");

                // Read float from DR100
                float pressure = client.ReadFloat(ExtendedDeviceType.DR, 100);
                Console.WriteLine($"Pressure = {pressure:F2} kPa");

                // Read via string address
                uint dd100 = client.ReadUInt32("DD100");
                Console.WriteLine($"DD100 = {dd100} (0x{dd100:X8})");

                // Read float via string address
                float temperature = client.ReadFloat("DR200");
                Console.WriteLine($"Temperature = {temperature:F2} °C");

                // Get system status
                var status = client.GetSystemStatus();
                Console.WriteLine($"PLC Running: {status.IsRunning}");

                // Loopback test
                byte[] testData = Encoding.ASCII.GetBytes("Hello PLC!");
                byte[] response = client.LoopbackTest(testData);
                Console.WriteLine($"Loopback: {(testData.SequenceEqual(response) ? "PASSED" : "FAILED")}");

                client.Disconnect();
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Error: {ex.Message}");
                Console.WriteLine($"Last Error: {client.GetLastError()}");
            }
        }
    }
}
```

## Version History

| Version | Date | Changes |
|---|---|---|
| 1.0.3 | 2026-06-15 | Complete documentation with architecture diagram and cross-linking |
| 1.0.0 | 2024-12-23 | Initial implementation |