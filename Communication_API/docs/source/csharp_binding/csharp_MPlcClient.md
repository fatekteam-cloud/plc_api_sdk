# **C# Bindings Overview**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `MPlcClient.cs` | **Language:** C# | **Framework:** .NET 8.0+

## Overview

The M-PLC C# bindings provide a complete interface to the M-PLC SDK using P/Invoke. All C functionality is exposed with C# conventions including `IDisposable`, properties, and exception handling.

The bindings are **protocol-aware**: every method works identically for the **Binary protocol (M-Series)** and the **ASCII protocol (FBs-Series)**. The protocol is fixed at compile time (`FATEK_BUILD_BINARY` / `FATEK_BUILD_ASCII` / `FATEK_BUILD_COMBINED` build constants) or selected at runtime (`FATEK_HAS_BOTH_PROTOCOLS` builds).

- **IDisposable Pattern** — Automatic resource cleanup via [`Dispose()`](#dispose) and a finalizer
- **Type Safety** — Strongly typed enums ([`DeviceType`](#devicetype), [`ExtendedDeviceType`](#extendeddevicetype), [`DataType`](#datatype), [`DiscreteAction`](#discreteaction), [`ProtocolType`](#protocoltype-combined-only)) and structs
- **Exception Handling** — `MPlc.PlcException` for all PLC errors
- **P/Invoke** — Direct calls to `client_lib.dll` with `CallingConvention.Cdecl`
- **Helper Utilities** — [`AddressHelper`](#helper-class-addresshelper) for device-type address building and classification
- **Build Info Constant** — [`MPlcBuildInfo.ProtocolName`](#build-info-constants) and `MPlcBuildInfo.BuildId`
- **Runtime Protocol Selection (COMBINED assemblies only)** — [`SetProtocol()`](#setprotocol) / [`GetProtocol()`](#getprotocol) / [`ProtocolName()`](#protocolname)

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
> `C:/Program Files/MPlcSDK_Binary_V1.2.0/library_bindings/csharp/` (binary C# examples)
> `C:/Program Files/MPlcSDK_ASCII_V1.2.0/library_bindings/csharp/` (ASCII C# examples)

| Example | Description |
|---------|-------------|
| `Program.cs` | C# .NET example with all operations|

## Architecture

<pre>
    ┌─────────────────────────────────────────────────────────────────┐
    │                    C# Bindings (MPlcClient)                     │
    ├─────────────────────────────────────────────────────────────────┤
    │                                                                 │
    │   ┌─────────────────────────────────────────────────────────┐   │
    │   │                        PlcClient                        │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │              Connection Management              │   │   │
    │   │   │                                                 │   │   │
    │   │   │       <a href="#connectethernet">ConnectEthernet()</a> / <a href="#connectserial">ConnectSerial()</a>       │   │   │
    │   │   │          <a href="#disconnect">Disconnect()</a> / <a href="#isconnected">IsConnected()</a>           │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │       Protocol Selection                        │   │   │
    │   │   │                                                 │   │   │
    │   │   │          <a href="#setprotocol">SetProtocol()</a> / <a href="#getprotocol">GetProtocol()</a>          │   │   │
    │   │   │                 <a href="#protocolname">ProtocolName()</a>                  │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │           16-bit Register Operations            │   │   │
    │   │   │                                                 │   │   │
    │   │   │          <a href="#readuint16">ReadUInt16()</a> / <a href="#writeuint16">WriteUInt16()</a>           │   │   │
    │   │   │           <a href="#readint16">ReadInt16()</a> / <a href="#writeint16">WriteInt16()</a>            │   │   │
    │   │   │     <a href="#readregistersex">ReadRegistersEx()</a> / <a href="#writeregistersex">WriteRegistersEx()</a>      │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │           32-bit Register Operations            │   │   │
    │   │   │                                                 │   │   │
    │   │   │          <a href="#readuint32">ReadUInt32()</a> / <a href="#writeuint32">WriteUInt32()</a>           │   │   │
    │   │   │           <a href="#readint32">ReadInt32()</a> / <a href="#writeint32">WriteInt32()</a>            │   │   │
    │   │   │     <a href="#readregisters32">ReadRegisters32()</a> / <a href="#writeregisters32">WriteRegisters32()</a>      │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │          Float (IEEE 754) Convenience           │   │   │
    │   │   │                                                 │   │   │
    │   │   │           <a href="#readfloat">ReadFloat()</a> / <a href="#writefloat">WriteFloat()</a>            │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │               Discrete Operations               │   │   │
    │   │   │                                                 │   │   │
    │   │   │             <a href="#readbit">ReadBit()</a> / <a href="#writebit">WriteBit()</a>              │   │   │
    │   │   │        <a href="#readdiscrete">ReadDiscrete()</a> / <a href="#writediscrete">WriteDiscrete()</a>         │   │   │
    │   │   │   <a href="#readdiscretebatch">ReadDiscreteBatch()</a> / <a href="#writediscretebatch">WriteDiscreteBatch()</a>    │   │   │
    │   │   │               <a href="#readenablestatus">ReadEnableStatus()</a>                │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │           String-Address Convenience            │   │   │
    │   │   │                                                 │   │   │
    │   │   │                <a href="#read_str">Read()</a> / <a href="#write_str">Write()</a>                 │   │   │
    │   │   │          <a href="#readuint16_str">ReadUInt16()</a> / <a href="#writeuint16_str">WriteUInt16()</a>           │   │   │
    │   │   │          <a href="#readuint32_str">ReadUInt32()</a> / <a href="#writeuint32_str">WriteUInt32()</a>           │   │   │
    │   │   │           <a href="#readfloat_str">ReadFloat()</a> / <a href="#writefloat_str">WriteFloat()</a>            │   │   │
    │   │   │             <a href="#readbit_str">ReadBit()</a> / <a href="#writebit_str">WriteBit()</a>              │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │                   PLC Control                   │   │   │
    │   │   │                                                 │   │   │
    │   │   │        <a href="#getsystemstatus">GetSystemStatus()</a> / <a href="#setrunstop">SetRunStop()</a>         │   │   │
    │   │   │                <a href="#controldiscrete">ControlDiscrete()</a>                │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │                  Random Access                  │   │   │
    │   │   │                                                 │   │   │
    │   │   │          <a href="#randomread">RandomRead()</a> / <a href="#randomwrite">RandomWrite()</a>           │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   │   ┌─────────────────────────────────────────────────┐   │   │
    │   │   │              Diagnostics & Config               │   │   │
    │   │   │                                                 │   │   │
    │   │   │         <a href="#loopbacktest">LoopbackTest()</a> / <a href="#getlasterror">GetLastError()</a>         │   │   │
    │   │   │         <a href="#settimeout">SetTimeout()</a> / <a href="#setretrycount">SetRetryCount()</a>          │   │   │
    │   │   └─────────────────────────────────────────────────┘   │   │
    │   │                                                         │   │
    │   └─────────────────────────────────────────────────────────┘   │
    │                                                                 │
    │   ┌─────────────────────────────────────────────────────────┐   │
    │   │                      <a href="#helper-class-addresshelper">AddressHelper</a>                      │   │
    │   ├─────────────────────────────────────────────────────────┤   │
    │   │                                                         │   │
    │   │             <a href="#buildaddress">BuildAddress()</a>  <a href="#is32bitdevice">Is32BitDevice()</a>             │   │
    │   │              <a href="#isbitdevice">IsBitDevice()</a>  <a href="#isworddevice">IsWordDevice()</a>              │   │
    │   │                                                         │   │
    │   └─────────────────────────────────────────────────────────┘   │
    │                                                                 │
    │   ┌─────────────────────────────────────────────────────────┐   │
    │   │                      <a href="#build-info-constants">MPlcBuildInfo</a>                      │   │
    │   ├─────────────────────────────────────────────────────────┤   │
    │   │                                                         │   │
    │   │         ProtocolName / BuildId  (compile-time)          │   │
    │   │                                                         │   │
    │   └─────────────────────────────────────────────────────────┘   │
    │                                                                 │
    └─────────────────────────────────────────────────────────────────┘
                                     │
                                     ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │                C Client Library (client_lib.dll)                │
    ├─────────────────────────────────────────────────────────────────┤
    │                                                                 │
    │            <a href="../client_lib/plc_client.html#plc-client-create">plc_client_create()</a>  <a href="../client_lib/plc_client.html#plc-client-destroy">plc_client_destroy()</a>            │
    │       <a href="../client_lib/plc_client.html#plc-client-connect-ex">plc_client_connect_ex()</a>  <a href="../client_lib/plc_client.html#plc-client-set-protocol">plc_client_set_protocol()</a>        │
    │  <a href="../client_lib/plc_client.html#plc-client-read-register-ex">plc_client_read_register_ex()</a>  <a href="../client_lib/plc_client.html#plc-client-write-register-ex">plc_client_write_register_ex()</a>  │
    │  <a href="../client_lib/plc_client.html#plc-client-read-register-32">plc_client_read_register_32()</a>  <a href="../client_lib/plc_client.html#plc-client-write-register-32">plc_client_write_register_32()</a>  │
    │   <a href="../client_lib/plc_client.html#plc-client-get-system-status">plc_client_get_system_status()</a>  <a href="../client_lib/plc_client.html#plc-client-loopback-test">plc_client_loopback_test()</a>    │
    │                                                                 │
    └─────────────────────────────────────────────────────────────────┘
                                     │
                                     ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │                Protocol Library (per build mode)                │
    ├─────────────────────────────────────────────────────────────────┤
    │                                                                 │
    │                Binary (M-Series):   <a href="../packet_maker/packet_maker.html">packet_maker</a>                │
    │               ASCII  (FBs-Series): <a href="../ascii_protocol/ascii_protocol.html">ascii_protocol</a>               │
    │                                                                 │
    └─────────────────────────────────────────────────────────────────┘
</pre>

## Build Info Constants

```csharp
// Compile-time protocol name string for the current build
public static class MPlcBuildInfo
{
#if FATEK_BUILD_COMBINED
    public const string ProtocolName = "Binary + ASCII (Combined)";
    public const int    BuildId      = 3;
#elif FATEK_BUILD_ASCII
    public const string ProtocolName = "ASCII (FBs Series)";
    public const int    BuildId      = 1;
#else
    public const string ProtocolName = "Binary (M Series)";
    public const int    BuildId      = 0;
#endif
}
```

| Build ID | Build mode | `ProtocolName` |
|----------|------------|----------------|
| `0` | `FATEK_BUILD_BINARY` | `"Binary (M Series)"` |
| `1` | `FATEK_BUILD_ASCII` | `"ASCII (FBs Series)"` |
| `3` | `FATEK_BUILD_COMBINED` | `"Binary + ASCII (Combined)"` |

## Enumerations

### `ProtocolType` (COMBINED only)

```csharp
#if FATEK_HAS_BOTH_PROTOCOLS
public enum ProtocolType : int
{
    BINARY = 0,   // M-Series (packet_maker)
    ASCII  = 1    // FBs-Series (ascii_protocol)
}
#endif
```

Only present when the assembly is built with `-p:FATEK_PROTOCOL=COMBINED`. See [`SetProtocol()`](#setprotocol).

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
    X  = 0x58,  Y  = 0x59,  M  = 0x4D,
    S  = 0x53,  T  = 0x54,  C  = 0x43,

    // 16-bit registers
    D  = 0x44,  R  = 0x52,  F  = 0x46,
    WX = 0x5758, WY = 0x5759, WM = 0x574D,
    WS = 0x5753, WT = 0x5754, WC = 0x5743,
    RT = 0x5254, RC = 0x5243,

    // 32-bit registers
    DD  = 0x4444,   DR  = 0x4452,   DF  = 0x4446,
    DWX = 0x445758, DWY = 0x445759, DWM = 0x44574D,
    DWS = 0x445753, DWT = 0x445754, DWC = 0x445743,
    DRT = 0x445254, DRC = 0x445243
}
```

### `DataType`

```csharp
public enum DataType : int
{
    BIT   = 0,
    BYTE  = 1,
    WORD  = 2,
    INT   = 3,
    DWORD = 4,
    DINT  = 5,
    FLOAT = 6,
    AUTO  = 255
}
```

### `DiscreteAction`

```csharp
public enum DiscreteAction : byte
{
    Disable = 0x01,
    Enable  = 0x02,
    Set     = 0x03,
    Reset   = 0x04
}
```

Used by [`ControlDiscrete()`](#controldiscrete).

## Data Structures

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

    public bool IsRunning         => isRunning         != 0;
    public bool BatteryLow        => batteryLow        != 0;
    public bool ChecksumError     => checksumError     != 0;
    public bool MemoryCardPresent => memoryCardPresent != 0;
    public bool WatchdogTimeout   => watchdogTimeout   != 0;
    public bool IdSet             => idSet             != 0;
    public bool EmergencyStop     => emergencyStop     != 0;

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

Returned by [`GetSystemStatus()`](#getsystemstatus).

### Random Access Structures

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct RandomReadItem
{
    public uint   deviceType;
    public ushort address;
    public byte   isBit;
}

[StructLayout(LayoutKind.Sequential)]
public struct RandomWriteItem
{
    public uint   deviceType;
    public ushort address;
    public byte   isBit;
    public uint   value;
}

[StructLayout(LayoutKind.Sequential)]
public struct RandomReadResult
{
    public byte success;
    public byte errorCode;
    public uint value;
}
```

Used by [`RandomRead()`](#randomread) and [`RandomWrite()`](#randomwrite).

---

## Helper Class: AddressHelper

| Method | Description | Link |
|--------|-------------|------|
| `BuildAddress()` | Build a string address from device type + address | [Details](#buildaddress) |
| `Is32BitDevice()` | Check whether a device type is 32-bit | [Details](#is32bitdevice) |
| `IsBitDevice()` | Check whether a device type is a bit device | [Details](#isbitdevice) |
| `IsWordDevice()` | Check whether a device type is a 16-bit word device | [Details](#isworddevice) |

### `BuildAddress()`

```csharp
public static string BuildAddress(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Builds a string address from a device type and address (e.g., `ExtendedDeviceType.D` + `100` → `"D100"`).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | `ExtendedDeviceType` | Device type |
| `address` | `ushort` | Device address |

#### Return Value

- `string` — Address string (e.g., `"D100"`, `"DWX0000"`).

#### Example

```csharp
string addr = AddressHelper.BuildAddress(ExtendedDeviceType.D, 100);
Console.WriteLine(addr);  // "D100"
```

#### Related Functions

- [`Is32BitDevice()`](#is32bitdevice) — Classify a device type as 32-bit
- [`ReadUInt16()`](#readuint16) — Typed read that uses the same device types

---

### `Is32BitDevice()`

```csharp
public static bool Is32BitDevice(ExtendedDeviceType type);
```

#### Purpose

- Checks if a device type is 32-bit.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | `ExtendedDeviceType` | Device type to check |

#### Return Value

- `bool` — `true` if 32-bit, `false` otherwise.

#### Example

```csharp
if (AddressHelper.Is32BitDevice(ExtendedDeviceType.DD))
    Console.WriteLine("DD is 32-bit");
```

#### Related Functions

- [`IsBitDevice()`](#isbitdevice) — Bit device check
- [`IsWordDevice()`](#isworddevice) — 16-bit word device check

---

### `IsBitDevice()`

```csharp
public static bool IsBitDevice(ExtendedDeviceType type);
```

#### Purpose

- Checks if a device type is a bit device.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | `ExtendedDeviceType` | Device type to check |

#### Return Value

- `bool` — `true` if bit device.

#### Example

```csharp
if (AddressHelper.IsBitDevice(ExtendedDeviceType.X))
    Console.WriteLine("X is a bit device");
```

#### Related Functions

- [`Is32BitDevice()`](#is32bitdevice) — 32-bit device check
- [`IsWordDevice()`](#isworddevice) — 16-bit word device check

---

### `IsWordDevice()`

```csharp
public static bool IsWordDevice(ExtendedDeviceType type);
```

#### Purpose

- Checks if a device type is a 16-bit word device.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | `ExtendedDeviceType` | Device type to check |

#### Return Value

- `bool` — `true` if 16-bit word device.

#### Example

```csharp
if (AddressHelper.IsWordDevice(ExtendedDeviceType.WS))
    Console.WriteLine("WS is a word device");
```

#### Related Functions

- [`IsBitDevice()`](#isbitdevice) — Bit device check
- [`Is32BitDevice()`](#is32bitdevice) — 32-bit device check

---

## Alignment Rule

Two device families require aligned addresses:

| Overlay device | Binary stride (M-Series) | ASCII stride (FBs-Series) |
|----------------|--------------------------|---------------------------|
| `WX`, `WY`, `WM` | multiple of 16 | multiple of 8 |
| `DWX`, `DWY`, `DWM` | multiple of 32 | multiple of 16 |

A misaligned call throws `MPlc.PlcException` with the message:

```text
"<operation> failed: Address not aligned for device 0x.. at address ..
 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"
```

There is no alignment requirement for any other device type.

Functions that are affected link back to this section: [`ReadUInt16()`](#readuint16), [`WriteUInt16()`](#writeuint16), [`ReadRegistersEx()`](#readregistersex), [`WriteRegistersEx()`](#writeregistersex), [`ReadUInt32()`](#readuint32), [`WriteUInt32()`](#writeuint32), [`ReadRegisters32()`](#readregisters32), [`WriteRegisters32()`](#writeregisters32), [`ReadFloat()`](#readfloat), [`WriteFloat()`](#writefloat) and the [string-address functions](#string-address-convenience).

---

## Function Reference

Class: `PlcClient`. Click a group name to jump to its detailed documentation, or a method name's **Details** link to jump straight to the function.

**[Lifecycle & Connection Management](#lifecycle)**

| Method | Description | Link |
|--------|-------------|------|
| `PlcClient()` | Constructor — creates native client | [Details](#plcclient) |
| `Dispose()` | Releases native resources | [Details](#dispose) |
| `ConnectEthernet()` | Connect via Ethernet | [Details](#connectethernet) |
| `ConnectSerial()` | Connect via Serial/COM | [Details](#connectserial) |
| `Disconnect()` | Disconnect from PLC | [Details](#disconnect) |
| `IsConnected()` | Check connection status | [Details](#isconnected) |

**[Protocol Selection (COMBINED only)](#protocol-selection)**

| Method | Description | Link |
|--------|-------------|------|
| `SetProtocol()` | Select active protocol at runtime | [Details](#setprotocol) |
| `GetProtocol()` | Query current protocol | [Details](#getprotocol) |
| `ProtocolName()` | Protocol name — instance | [Details](#protocolname) |
| `ProtocolName(ProtocolType)` | Protocol name — static | [Details](#protocolname) |

**[16-bit Register Operations](#16-bit-register-operations)**

| Method | Description | Link |
|--------|-------------|------|
| `ReadUInt16()` | Read 16-bit unsigned | [Details](#readuint16) |
| `WriteUInt16()` | Write 16-bit unsigned | [Details](#writeuint16) |
| `ReadInt16()` | Read 16-bit signed | [Details](#readint16) |
| `WriteInt16()` | Write 16-bit signed | [Details](#writeint16) |
| `ReadRegistersEx()` | Batch read 16-bit any device | [Details](#readregistersex) |
| `WriteRegistersEx()` | Batch write 16-bit any device | [Details](#writeregistersex) |

**[32-bit Register Operations](#32-bit-register-operations)**

| Method | Description | Link |
|--------|-------------|------|
| `ReadUInt32()` | Read 32-bit unsigned | [Details](#readuint32) |
| `WriteUInt32()` | Write 32-bit unsigned | [Details](#writeuint32) |
| `ReadInt32()` | Read 32-bit signed | [Details](#readint32) |
| `WriteInt32()` | Write 32-bit signed | [Details](#writeint32) |
| `ReadRegisters32()` | Batch read 32-bit any device | [Details](#readregisters32) |
| `WriteRegisters32()` | Batch write 32-bit any device | [Details](#writeregisters32) |

**[Float Operations (IEEE 754)](#float-operations-ieee-754)**

| Method | Description | Link |
|--------|-------------|------|
| `ReadFloat()` | Read IEEE 754 float | [Details](#readfloat) |
| `WriteFloat()` | Write IEEE 754 float | [Details](#writefloat) |

**[Discrete Operations](#discrete-operations)**

| Method | Description | Link |
|--------|-------------|------|
| `ReadBit()` | Read bit (typed, `ExtendedDeviceType`) | [Details](#readbit) |
| `WriteBit()` | Write bit (typed, `ExtendedDeviceType`) | [Details](#writebit) |
| `ReadDiscrete()` | Read bit (`DeviceType`) | [Details](#readdiscrete) |
| `WriteDiscrete()` | Write bit (`DeviceType`) | [Details](#writediscrete) |
| `ReadDiscreteBatch()` | Batch read bits | [Details](#readdiscretebatch) |
| `WriteDiscreteBatch()` | Batch write bits | [Details](#writediscretebatch) |
| `ReadEnableStatus()` | Read enable/disable status | [Details](#readenablestatus) |

**[String-Address Convenience](#string-address-convenience)**

| Method | Description | Link |
|--------|-------------|------|
| `Read()` | Read via string address | [Details](#read_str) |
| `Write()` | Write via string address | [Details](#write_str) |
| `ReadUInt16()` | 16-bit read via string | [Details](#readuint16_str) |
| `WriteUInt16()` | 16-bit write via string | [Details](#writeuint16_str) |
| `ReadUInt32()` | 32-bit read via string | [Details](#readuint32_str) |
| `WriteUInt32()` | 32-bit write via string | [Details](#writeuint32_str) |
| `ReadFloat()` | Float read via string | [Details](#readfloat_str) |
| `WriteFloat()` | Float write via string | [Details](#writefloat_str) |
| `ReadBit()` | Bit read via string | [Details](#readbit_str) |
| `WriteBit()` | Bit write via string | [Details](#writebit_str) |

**[PLC Control](#plc-control)**

| Method | Description | Link |
|--------|-------------|------|
| `GetSystemStatus()` | Get PLC system status | [Details](#getsystemstatus) |
| `SetRunStop()` | Control RUN/STOP | [Details](#setrunstop) |
| `ControlDiscrete()` | Single point control | [Details](#controldiscrete) |

**[Random Access](#random-access)**

| Method | Description | Link |
|--------|-------------|------|
| `RandomRead()` | Random mixed read | [Details](#randomread) |
| `RandomWrite()` | Random mixed write | [Details](#randomwrite) |

**[Diagnostics and Configuration](#diagnostics-and-configuration)**

| Method | Description | Link |
|--------|-------------|------|
| `LoopbackTest()` | Communication test | [Details](#loopbacktest) |
| `GetLastErrorCode()` | Get last error code | [Details](#getlasterrorcode) |
| `GetLastError()` | Get last error message | [Details](#getlasterror) |
| `SetTimeout()` | Set timeout | [Details](#settimeout) |
| `SetRetryCount()` | Set retry count | [Details](#setretrycount) |

---

## Detailed Function Documentation - ALL

### Lifecycle

### `PlcClient()`

```csharp
public PlcClient();
```

#### Purpose

- Constructor. Allocates a native client via `plc_client_create()`.

#### Throws

- `PlcException` — If `plc_client_create()` returns `IntPtr.Zero`.

#### Example

```csharp
using (var client = new PlcClient())
{
    // ...
}
```

#### Related Functions

- [`Dispose()`](#dispose) — Release the native client
- [`ConnectEthernet()`](#connectethernet) / [`ConnectSerial()`](#connectserial) — Connect after construction

---

### `Dispose()`

```csharp
public void Dispose();
protected virtual void Dispose(bool disposing);
~PlcClient();
```

#### Purpose

- `IDisposable` pattern. `Dispose()` releases the native client via `plc_client_destroy()`.
- A finalizer ensures cleanup if `Dispose()` is not called.
- Subsequent method calls throw `ObjectDisposedException`.

#### Example

```csharp
var client = new PlcClient();
try
{
    // ...
}
finally
{
    client.Dispose();
}

// Or with using:
using (var client = new PlcClient()) { /* ... */ }
```

#### Related Functions

- [`PlcClient()`](#plcclient) — Constructor
- [`Disconnect()`](#disconnect) — Close the transport without destroying the client

---

### Connection

### `ConnectEthernet()`

```csharp
// COMBINED assemblies
public void ConnectEthernet(string ipAddress,
                            int port = 500,
                            byte stationId = 1,
                            int timeoutMs = 3000,
                            ProtocolType protocol = ProtocolType.BINARY);

// Single-protocol assemblies
public void ConnectEthernet(string ipAddress,
                            int port = 500,
                            byte stationId = 1,
                            int timeoutMs = 3000);
```

#### Purpose

- Connects to the PLC via Ethernet.
- In COMBINED assemblies, `protocol` selects the wire protocol; in single-protocol assemblies the protocol is compile-time fixed (see [`MPlcBuildInfo.ProtocolName`](#build-info-constants)).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `ipAddress` | `string` | PLC IP address |
| `port` | `int` | Default `500` |
| `stationId` | `byte` | Default `1` |
| `timeoutMs` | `int` | Default `3000` |
| `protocol` | [`ProtocolType`](#protocoltype-combined-only) | COMBINED only, default `BINARY` |

#### Throws

- `PlcException` — If connection fails.

#### Example

```csharp
// Single-protocol assembly
client.ConnectEthernet("192.168.2.4", port: 501);

// COMBINED assembly — select ASCII explicitly
client.ConnectEthernet("192.168.2.4", 500, 1, 3000,
                        ProtocolType.ASCII);
```

#### Related Functions

- [`ConnectSerial()`](#connectserial) — Serial connect
- [`SetProtocol()`](#setprotocol) — Change protocol without reconnecting
- [`Disconnect()`](#disconnect) — Close the connection

---

### `ConnectSerial()`

```csharp
// COMBINED assemblies
public void ConnectSerial(string portName,
                          int baudRate = 9600,
                          int dataBits = 7,
                          int stopBits = 1,
                          char parity  = 'E',
                          byte stationId = 1,
                          int timeoutMs = 3000,
                          ProtocolType protocol = ProtocolType.ASCII);

// Single-protocol assemblies
public void ConnectSerial(string portName,
                          int baudRate = 9600,
                          int dataBits = 7,
                          int stopBits = 1,
                          char parity  = 'E',
                          byte stationId = 1,
                          int timeoutMs = 3000);
```

#### Purpose

- Connects to the PLC via a serial COM port.
- Handles both physical RS-232 ports and USB-to-RS232 adapters — the OS decides which.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `portName` | `string` | COM port name (e.g. `"COM3"`) |
| `baudRate` | `int` | Default `9600` |
| `dataBits` | `int` | Default `7` — FBs-Series convention |
| `stopBits` | `int` | Default `1` |
| `parity` | `char` | Default `'E'` (Even) — FBs-Series convention |
| `stationId` | `byte` | Default `1` |
| `timeoutMs` | `int` | Default `3000` |
| `protocol` | [`ProtocolType`](#protocoltype-combined-only) | COMBINED only, default `ASCII` |

#### Throws

- `PlcException` — If connection fails.

#### Notes

- Defaults are tuned for FBs-Series PLCs (`9600 7E1`, station 1, ASCII protocol in COMBINED assemblies). For M-Series over serial, pass `dataBits=8`, `parity='N'`, `protocol=ProtocolType.BINARY` explicitly in COMBINED assemblies.
- The `protocol` parameter does not exist in single-protocol assemblies.
- The trailing `protocol` default is `ASCII` for serial (unlike Ethernet, where it defaults to `BINARY`) — because serial connection to FBs-Series is by far the most common case.

#### Example

```csharp
// FBs-Series defaults (single-protocol ASCII assembly)
client.ConnectSerial("COM7");

// M-Series over serial (COMBINED assembly)
client.ConnectSerial("COM3", 9600, 8, 1, 'N', 1, 3000,
                      ProtocolType.BINARY);
```

#### Related Functions

- [`ConnectEthernet()`](#connectethernet) — Ethernet connect
- [`SetProtocol()`](#setprotocol) — Change protocol without reconnecting
- [`Disconnect()`](#disconnect) — Close the connection

---

### `Disconnect()`

```csharp
public void Disconnect();
```

#### Purpose

- Disconnects from the PLC and closes the transport connection.

#### Example

```csharp
client.Disconnect();
Console.WriteLine("Disconnected");
```

#### Related Functions

- [`IsConnected()`](#isconnected) — Check the connection state
- [`ConnectEthernet()`](#connectethernet) / [`ConnectSerial()`](#connectserial) — Reconnect

---

### `IsConnected()`

```csharp
public bool IsConnected();
```

#### Purpose

- Checks if the client is currently connected.

#### Return Value

- `bool` — `true` if connected.

#### Example

```csharp
if (client.IsConnected())
    Console.WriteLine("Connected to PLC");
```

#### Related Functions

- [`Disconnect()`](#disconnect) — Close the connection

---

### Protocol Selection

### `SetProtocol()`

```csharp
#if FATEK_HAS_BOTH_PROTOCOLS
public void SetProtocol(ProtocolType protocol);
#endif
```

#### Purpose

- Selects the active protocol for subsequent operations. **COMBINED assemblies only.**

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `protocol` | [`ProtocolType`](#protocoltype-combined-only) | `BINARY` or `ASCII` |

#### Throws

- `PlcException` — If the native call returns an error.

#### Notes

- Recommended: call **before** [`ConnectEthernet()`](#connectethernet) / [`ConnectSerial()`](#connectserial) so the first frame uses the correct protocol.
- Thread-safe.
- Not available in single-protocol assemblies — calling it will fail to compile.

#### Example

```csharp
#if FATEK_HAS_BOTH_PROTOCOLS
client.SetProtocol(ProtocolType.ASCII);
#endif
```

#### Related Functions

- [`GetProtocol()`](#getprotocol) — Query the active protocol
- [`ProtocolName()`](#protocolname) — Human-readable protocol name
- [`ConnectEthernet()`](#connectethernet) / [`ConnectSerial()`](#connectserial) — Set protocol at connect time

---

### `GetProtocol()`

```csharp
#if FATEK_HAS_BOTH_PROTOCOLS
public ProtocolType GetProtocol();
#endif
```

#### Purpose

- Returns the currently selected protocol. **COMBINED assemblies only.**

#### Return Value

- Active [`ProtocolType`](#protocoltype-combined-only).

#### Example

```csharp
#if FATEK_HAS_BOTH_PROTOCOLS
var p = client.GetProtocol();
Console.WriteLine($"Active: {PlcClient.ProtocolName(p)}");
#endif
```

#### Related Functions

- [`SetProtocol()`](#setprotocol) — Change the active protocol
- [`ProtocolName()`](#protocolname) — Human-readable protocol name

---

### `ProtocolName()`

```csharp
// Instance method — always available
public string ProtocolName();

#if FATEK_HAS_BOTH_PROTOCOLS
// Static method — COMBINED assemblies only
public static string ProtocolName(ProtocolType protocol);
#endif
```

#### Purpose

- The instance `ProtocolName()` returns the currently-active protocol name. In COMBINED assemblies it delegates to the static overload with the result of [`GetProtocol()`](#getprotocol). In single-protocol assemblies it returns `MPlcBuildInfo.ProtocolName`.
- The static `ProtocolName(protocol)` maps a `ProtocolType` to a human-readable string. COMBINED assemblies only.

#### Return Value

| Mode | Returned string |
|------|-----------------|
| `FATEK_BUILD_BINARY` | `"Binary (M Series)"` |
| `FATEK_BUILD_ASCII` | `"ASCII (FBs Series)"` |
| `FATEK_BUILD_COMBINED` + `BINARY` | `"Binary (M Series)"` |
| `FATEK_BUILD_COMBINED` + `ASCII` | `"ASCII (FBs Series)"` |

#### Example

```csharp
Console.WriteLine($"Protocol: {client.ProtocolName()}");
```

#### Related Functions

- [`GetProtocol()`](#getprotocol) — Query the active protocol
- [`SetProtocol()`](#setprotocol) — Change the active protocol

---

### 16-bit Register Operations

### `ReadUInt16()`

```csharp
public ushort ReadUInt16(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads a 16-bit unsigned value from any 16-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |

#### Return Value

- `ushort` — Read value.

#### Throws

- `PlcException` — If read fails.

#### Notes

- **Alignment:** `WX`, `WY`, `WM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
ushort d100  = client.ReadUInt16(ExtendedDeviceType.D, 100);
ushort ws96  = client.ReadUInt16(ExtendedDeviceType.WS, 96);
ushort rt50  = client.ReadUInt16(ExtendedDeviceType.RT, 50);
```

#### Related Functions

- [`WriteUInt16()`](#writeuint16) — Write 16-bit unsigned
- [`ReadInt16()`](#readint16) — Signed variant
- [`ReadUInt16()` (string address)](#readuint16_str) — String-address overload

---

### `WriteUInt16()`

```csharp
public void WriteUInt16(ExtendedDeviceType type, ushort address, ushort value);
```

#### Purpose

- Writes a 16-bit unsigned value to any writable 16-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |
| `value` | `ushort` | Value to write |

#### Throws

- `PlcException` — If write fails.

#### Notes

- **Alignment:** `WY`, `WM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);
client.WriteUInt16(ExtendedDeviceType.WS, 200, 5678);
```

#### Related Functions

- [`ReadUInt16()`](#readuint16) — Read 16-bit unsigned
- [`WriteInt16()`](#writeint16) — Signed variant
- [`WriteUInt16()` (string address)](#writeuint16_str) — String-address overload

---

### `ReadInt16()`

```csharp
public short ReadInt16(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads a 16-bit signed value (via `(short)` cast of [`ReadUInt16()`](#readuint16)).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |

#### Return Value

- `short` — Read value (signed).

#### Throws

- `PlcException` — If read fails.

#### Example

```csharp
short d100 = client.ReadInt16(ExtendedDeviceType.D, 100);
```

#### Related Functions

- [`WriteInt16()`](#writeint16) — Write 16-bit signed
- [`ReadUInt16()`](#readuint16) — Read 16-bit unsigned

---

### `WriteInt16()`

```csharp
public void WriteInt16(ExtendedDeviceType type, ushort address, short value);
```

#### Purpose

- Writes a 16-bit signed value (via `(ushort)` cast to [`WriteUInt16()`](#writeuint16)).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |
| `value` | `short` | Value to write (signed) |

#### Throws

- `PlcException` — If write fails.

#### Example

```csharp
client.WriteInt16(ExtendedDeviceType.D, 200, -12345);
```

#### Related Functions

- [`ReadInt16()`](#readint16) — Read 16-bit signed
- [`WriteUInt16()`](#writeuint16) — Write 16-bit unsigned

---

### `ReadRegistersEx()`

```csharp
public ushort[] ReadRegistersEx(ExtendedDeviceType type,
                                ushort startAddress, ushort count);
```

#### Purpose

- Batch reads multiple 16-bit values from any device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of values (1–64) |

#### Return Value

- `ushort[]` — Array of read values.

#### Throws

- `PlcException` — If read fails.

#### Notes

- **Alignment:** for `WX`, `WY`, `WM`, `startAddress` must be aligned — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
ushort[] values = client.ReadRegistersEx(ExtendedDeviceType.WS, 96, 5);
for (int i = 0; i < 5; i++)
    Console.WriteLine($"WS{96 + i} = {values[i]}");
```

#### Related Functions

- [`WriteRegistersEx()`](#writeregistersex) — Batch write 16-bit
- [`ReadRegisters32()`](#readregisters32) — Batch read 32-bit

---

### `WriteRegistersEx()`

```csharp
public void WriteRegistersEx(ExtendedDeviceType type,
                             ushort startAddress, ushort[] values);
```

#### Purpose

- Batch writes multiple 16-bit values to any device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `ushort[]` | Values to write |

#### Throws

- `PlcException` — If write fails.

#### Notes

- **Alignment:** for `WY`, `WM`, `startAddress` must be aligned — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
ushort[] values = { 111, 222, 333 };
client.WriteRegistersEx(ExtendedDeviceType.RT, 48, values);
```

#### Related Functions

- [`ReadRegistersEx()`](#readregistersex) — Batch read 16-bit
- [`WriteRegisters32()`](#writeregisters32) — Batch write 32-bit

---

### 32-bit Register Operations

### `ReadUInt32()`

```csharp
public uint ReadUInt32(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads a 32-bit unsigned value from any 32-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |

#### Return Value

- `uint` — Read value.

#### Throws

- `PlcException` — If read fails.

#### Notes

- **ASCII wire semantics:** in the ASCII assembly, `ReadUInt32()` reaches `plc_client_read_register_32()`, which sends CMD 46H with `NUM=01` on the literal `DDn`/`DRn`/`DFn` address. The binary assembly uses `NUM=02` on the same address. Both produce identical results — handled transparently by the C library (see [`plc_client`](../client_lib/plc_client.md)).
- **Alignment:** `DWX`, `DWY`, `DWM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
uint dd100 = client.ReadUInt32(ExtendedDeviceType.DD, 100);
uint dr200 = client.ReadUInt32(ExtendedDeviceType.DR, 200);
```

#### Related Functions

- [`WriteUInt32()`](#writeuint32) — Write 32-bit unsigned
- [`ReadInt32()`](#readint32) — Signed variant
- [`ReadUInt32()` (string address)](#readuint32_str) — String-address overload

---

### `WriteUInt32()`

```csharp
public void WriteUInt32(ExtendedDeviceType type, ushort address, uint value);
```

#### Purpose

- Writes a 32-bit unsigned value.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |
| `value` | `uint` | Value to write |

#### Throws

- `PlcException` — If write fails.

#### Notes

- **ASCII wire semantics:** same as [`ReadUInt32()`](#readuint32) — internally ASCII `NUM=01` + 8 hex chars; binary `NUM=02` + 4 bytes.
- **Alignment:** `DWY`, `DWM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
client.WriteUInt32(ExtendedDeviceType.DD, 300, 0x12345678);
client.WriteUInt32(ExtendedDeviceType.DR, 400, 0xAABBCCDD);
```

#### Related Functions

- [`ReadUInt32()`](#readuint32) — Read 32-bit unsigned
- [`WriteInt32()`](#writeint32) — Signed variant
- [`WriteUInt32()` (string address)](#writeuint32_str) — String-address overload

---

### `ReadInt32()`

```csharp
public int ReadInt32(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads a 32-bit signed value (via `(int)` cast of [`ReadUInt32()`](#readuint32)).

#### Return Value

- `int` — Read value (signed).

#### Example

```csharp
int dd100 = client.ReadInt32(ExtendedDeviceType.DD, 100);
```

#### Related Functions

- [`WriteInt32()`](#writeint32) — Write 32-bit signed
- [`ReadUInt32()`](#readuint32) — Read 32-bit unsigned

---

### `WriteInt32()`

```csharp
public void WriteInt32(ExtendedDeviceType type, ushort address, int value);
```

#### Purpose

- Writes a 32-bit signed value (via `(uint)` cast to [`WriteUInt32()`](#writeuint32)).

#### Example

```csharp
client.WriteInt32(ExtendedDeviceType.DD, 300, -12345678);
```

#### Related Functions

- [`ReadInt32()`](#readint32) — Read 32-bit signed
- [`WriteUInt32()`](#writeuint32) — Write 32-bit unsigned

---

### `ReadRegisters32()`

```csharp
public uint[] ReadRegisters32(ExtendedDeviceType type,
                              ushort startAddress, ushort count);
```

#### Purpose

- Batch reads multiple 32-bit values from any 32-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of values (1–32) |

#### Return Value

- `uint[]` — Array of read values.

#### Throws

- `PlcException` — If read fails.

#### Notes

- **ASCII build:** the C library loops one frame per element (`NUM=01` on each `DDn`). The binary assembly uses a single frame with `NUM = count * 2`. Results are identical.
- **Alignment:** for `DWX`, `DWY`, `DWM`, `startAddress` must be aligned — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
uint[] values = client.ReadRegisters32(ExtendedDeviceType.DD, 100, 4);
for (int i = 0; i < 4; i++)
    Console.WriteLine($"DD{100 + i} = {values[i]} (0x{values[i]:X8})");
```

#### Related Functions

- [`WriteRegisters32()`](#writeregisters32) — Batch write 32-bit
- [`ReadRegistersEx()`](#readregistersex) — Batch read 16-bit

---

### `WriteRegisters32()`

```csharp
public void WriteRegisters32(ExtendedDeviceType type,
                             ushort startAddress, uint[] values);
```

#### Purpose

- Batch writes multiple 32-bit values to any 32-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `uint[]` | Values to write |

#### Throws

- `PlcException` — If write fails.

#### Notes

- **ASCII build:** same as [`ReadRegisters32()`](#readregisters32).
- **Alignment:** for `DWY`, `DWM`, `startAddress` must be aligned — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
uint[] values = { 0x11111111, 0x22222222, 0x33333333 };
client.WriteRegisters32(ExtendedDeviceType.DD, 200, values);
```

#### Related Functions

- [`ReadRegisters32()`](#readregisters32) — Batch read 32-bit
- [`WriteRegistersEx()`](#writeregistersex) — Batch write 16-bit

---

### Float Operations (IEEE 754)

### `ReadFloat()`

```csharp
public float ReadFloat(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads an IEEE 754 float value from any 32-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |

#### Return Value

- `float` — Read float value.

#### Throws

- `PlcException` — If read fails.

#### Notes

- **ASCII wire semantics:** inherits the wire behaviour of [`ReadUInt32()`](#readuint32) — internally ASCII `NUM=01`; binary `NUM=02`.
- **Alignment:** `DWX`, `DWY`, `DWM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
float pressure    = client.ReadFloat(ExtendedDeviceType.DR, 100);
float temperature = client.ReadFloat(ExtendedDeviceType.DD, 200);
Console.WriteLine($"Pressure = {pressure:F2} kPa");
```

#### Related Functions

- [`WriteFloat()`](#writefloat) — Write float
- [`ReadFloat()` (string address)](#readfloat_str) — String-address overload

---

### `WriteFloat()`

```csharp
public void WriteFloat(ExtendedDeviceType type, ushort address, float value);
```

#### Purpose

- Writes an IEEE 754 float value to any writable 32-bit device type.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Device type |
| `address` | `ushort` | Device address |
| `value` | `float` | Float value to write |

#### Throws

- `PlcException` — If write fails.

#### Notes

- **ASCII wire semantics:** inherits the wire behaviour of [`WriteUInt32()`](#writeuint32).
- **Alignment:** `DWY`, `DWM` require aligned addresses — see [Alignment Rule](#alignment-rule).

#### Example

```csharp
client.WriteFloat(ExtendedDeviceType.DR, 200, 123.456f);
client.WriteFloat(ExtendedDeviceType.DD, 300, 3.14159f);
```

#### Related Functions

- [`ReadFloat()`](#readfloat) — Read float
- [`WriteFloat()` (string address)](#writefloat_str) — String-address overload

---

### Discrete Operations

### `ReadBit()`

```csharp
public bool ReadBit(ExtendedDeviceType type, ushort address);
```

#### Purpose

- Reads a single bit using `ExtendedDeviceType` — a thin wrapper over [`ReadDiscrete()`](#readdiscrete).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Bit device type |
| `address` | `ushort` | Device address |

#### Return Value

- `bool` — `true` if ON, `false` if OFF.

#### Example

```csharp
bool x0 = client.ReadBit(ExtendedDeviceType.X, 0);
```

#### Related Functions

- [`WriteBit()`](#writebit) — Write bit
- [`ReadBit()` (string address)](#readbit_str) — String-address overload

---

### `WriteBit()`

```csharp
public void WriteBit(ExtendedDeviceType type, ushort address, bool value);
```

#### Purpose

- Writes a single bit using `ExtendedDeviceType` — a thin wrapper over [`WriteDiscrete()`](#writediscrete).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`ExtendedDeviceType`](#extendeddevicetype) | Bit device type |
| `address` | `ushort` | Device address |
| `value` | `bool` | `true` = ON, `false` = OFF |

#### Example

```csharp
client.WriteBit(ExtendedDeviceType.Y, 10, true);
```

#### Related Functions

- [`ReadBit()`](#readbit) — Read bit
- [`WriteBit()` (string address)](#writebit_str) — String-address overload

---

### `ReadDiscrete()`

```csharp
public bool ReadDiscrete(DeviceType type, ushort address);
```

#### Purpose

- Reads a single bit using the byte-sized [`DeviceType`](#devicetype) enum.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Bit device type |
| `address` | `ushort` | Device address |

#### Return Value

- `bool` — `true` if ON, `false` if OFF.

#### Throws

- `PlcException` — If operation fails.

#### Example

```csharp
bool y10 = client.ReadDiscrete(DeviceType.Y, 10);
```

#### Related Functions

- [`WriteDiscrete()`](#writediscrete) — Write bit
- [`ReadDiscreteBatch()`](#readdiscretebatch) — Batch read bits

---

### `WriteDiscrete()`

```csharp
public void WriteDiscrete(DeviceType type, ushort address, bool value);
```

#### Purpose

- Writes a single bit using the byte-sized [`DeviceType`](#devicetype) enum.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Bit device type |
| `address` | `ushort` | Device address |
| `value` | `bool` | `true` = ON, `false` = OFF |

#### Throws

- `PlcException` — If operation fails.

#### Example

```csharp
client.WriteDiscrete(DeviceType.M, 100, false);
```

#### Related Functions

- [`ReadDiscrete()`](#readdiscrete) — Read bit
- [`WriteDiscreteBatch()`](#writediscretebatch) — Batch write bits

---

### `ReadDiscreteBatch()`

```csharp
public byte[] ReadDiscreteBatch(DeviceType type,
                                ushort startAddress, ushort count);
```

#### Purpose

- Batch reads multiple bits.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of bits (1–256) |

#### Return Value

- `byte[]` — Array of `0` / `1`.

#### Example

```csharp
byte[] values = client.ReadDiscreteBatch(DeviceType.Y, 0, 8);
Console.Write("Y0-Y7: ");
foreach (var v in values) Console.Write(v);
Console.WriteLine();
```

#### Related Functions

- [`WriteDiscreteBatch()`](#writediscretebatch) — Batch write bits
- [`ReadDiscrete()`](#readdiscrete) — Single bit read

---

### `WriteDiscreteBatch()`

```csharp
public void WriteDiscreteBatch(DeviceType type,
                               ushort startAddress, byte[] values);
```

#### Purpose

- Batch writes multiple bits.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `values` | `byte[]` | Values (`0` / `1`) |

#### Example

```csharp
byte[] pattern = { 1, 0, 1, 0, 1, 0, 1, 0 };
client.WriteDiscreteBatch(DeviceType.Y, 0, pattern);
```

#### Related Functions

- [`ReadDiscreteBatch()`](#readdiscretebatch) — Batch read bits
- [`WriteDiscrete()`](#writediscrete) — Single bit write

---

### `ReadEnableStatus()`

```csharp
public bool[] ReadEnableStatus(DeviceType type,
                               ushort startAddress, ushort count);
```

#### Purpose

- Reads the ENABLE/DISABLE status of discrete points.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Device type |
| `startAddress` | `ushort` | Starting address |
| `count` | `ushort` | Number of points (1–256) |

#### Return Value

- `bool[]` — Enable status (`true` = ENABLED, `false` = DISABLED).

#### Example

```csharp
bool[] enabled = client.ReadEnableStatus(DeviceType.Y, 0, 8);
for (int i = 0; i < 8; i++)
    Console.WriteLine($"Y{i}: {(enabled[i] ? "ENABLED" : "DISABLED")}");
```

#### Related Functions

- [`ControlDiscrete()`](#controldiscrete) — Enable / disable / set / reset a point

---

### String-Address Convenience

These overloads take a string address such as `"D100"`, `"DD200"` or `"WS96"` instead of a device type + numeric address. Alignment rules still apply — see [Alignment Rule](#alignment-rule).

<a id="read_str"></a>

### `Read()` — string address

```csharp
public uint Read(string address);
```

#### Purpose

- Reads any device type using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address (e.g. `"D100"`, `"DD200"`, `"WS96"`) |

#### Return Value

- `uint` — Read value.

#### Throws

- `PlcException` — If the operation fails or the address string cannot be parsed.

#### Example

```csharp
uint d100 = client.Read("D100");
```

#### Related Functions

- [`Write()` (string address)](#write_str) — Write via string address
- [`BuildAddress()`](#buildaddress) — Build an address string from a device type

---

<a id="write_str"></a>

### `Write()` — string address

```csharp
public void Write(string address, uint value);
```

#### Purpose

- Writes any device type using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address (e.g. `"D200"`) |
| `value` | `uint` | Value to write |

#### Throws

- `PlcException` — If the operation fails or the address string cannot be parsed.

#### Example

```csharp
client.Write("D200", 12345);
```

#### Related Functions

- [`Read()` (string address)](#read_str) — Read via string address

---

<a id="readuint16_str"></a>

### `ReadUInt16()` — string address

```csharp
public ushort ReadUInt16(string address);
```

#### Purpose

- Reads a 16-bit unsigned value using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |

#### Return Value

- `ushort` — Read value.

#### Example

```csharp
ushort d100 = client.ReadUInt16("D100");
```

#### Related Functions

- [`WriteUInt16()` (string address)](#writeuint16_str) — Write 16-bit via string
- [`ReadUInt16()`](#readuint16) — Typed overload

---

<a id="writeuint16_str"></a>

### `WriteUInt16()` — string address

```csharp
public void WriteUInt16(string address, ushort value);
```

#### Purpose

- Writes a 16-bit unsigned value using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |
| `value` | `ushort` | Value to write |

#### Example

```csharp
client.WriteUInt16("D200", 12345);
```

#### Related Functions

- [`ReadUInt16()` (string address)](#readuint16_str) — Read 16-bit via string
- [`WriteUInt16()`](#writeuint16) — Typed overload

---

<a id="readuint32_str"></a>

### `ReadUInt32()` — string address

```csharp
public uint ReadUInt32(string address);
```

#### Purpose

- Reads a 32-bit unsigned value using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |

#### Return Value

- `uint` — Read value.

#### Notes

- **ASCII wire semantics:** same internal path as the typed [`ReadUInt32()`](#readuint32) — inherits the ASCII `NUM=01` behaviour.

#### Example

```csharp
uint dd100 = client.ReadUInt32("DD100");
```

#### Related Functions

- [`WriteUInt32()` (string address)](#writeuint32_str) — Write 32-bit via string
- [`ReadUInt32()`](#readuint32) — Typed overload

---

<a id="writeuint32_str"></a>

### `WriteUInt32()` — string address

```csharp
public void WriteUInt32(string address, uint value);
```

#### Purpose

- Writes a 32-bit unsigned value using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |
| `value` | `uint` | Value to write |

#### Notes

- **ASCII wire semantics:** same internal path as the typed [`WriteUInt32()`](#writeuint32) — inherits the ASCII `NUM=01` behaviour.

#### Example

```csharp
client.WriteUInt32("DD300", 0x12345678);
```

#### Related Functions

- [`ReadUInt32()` (string address)](#readuint32_str) — Read 32-bit via string
- [`WriteUInt32()`](#writeuint32) — Typed overload

---

<a id="readfloat_str"></a>

### `ReadFloat()` — string address

```csharp
public float ReadFloat(string address);
```

#### Purpose

- Reads an IEEE 754 float using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address (e.g. `"DR100"`) |

#### Return Value

- `float` — Read float value.

#### Notes

- **ASCII wire semantics:** inherits the same internal path as the typed [`ReadFloat()`](#readfloat).

#### Example

```csharp
float pressure = client.ReadFloat("DR100");
```

#### Related Functions

- [`WriteFloat()` (string address)](#writefloat_str) — Write float via string
- [`ReadFloat()`](#readfloat) — Typed overload

---

<a id="writefloat_str"></a>

### `WriteFloat()` — string address

```csharp
public void WriteFloat(string address, float value);
```

#### Purpose

- Writes an IEEE 754 float using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |
| `value` | `float` | Float value to write |

#### Notes

- **ASCII wire semantics:** inherits the same internal path as the typed [`WriteFloat()`](#writefloat).

#### Example

```csharp
client.WriteFloat("DR200", 123.456f);
```

#### Related Functions

- [`ReadFloat()` (string address)](#readfloat_str) — Read float via string
- [`WriteFloat()`](#writefloat) — Typed overload

---

<a id="readbit_str"></a>

### `ReadBit()` — string address

```csharp
public bool ReadBit(string address);
```

#### Purpose

- Reads a bit using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address (e.g. `"X0"`, `"Y10"`) |

#### Return Value

- `bool` — `true` if ON, `false` if OFF.

#### Example

```csharp
bool x0 = client.ReadBit("X0");
```

#### Related Functions

- [`WriteBit()` (string address)](#writebit_str) — Write bit via string
- [`ReadBit()`](#readbit) — Typed overload

---

<a id="writebit_str"></a>

### `WriteBit()` — string address

```csharp
public void WriteBit(string address, bool value);
```

#### Purpose

- Writes a bit using a string address.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `address` | `string` | String address |
| `value` | `bool` | `true` = ON, `false` = OFF |

#### Example

```csharp
client.WriteBit("Y10", true);
```

#### Related Functions

- [`ReadBit()` (string address)](#readbit_str) — Read bit via string
- [`WriteBit()`](#writebit) — Typed overload

---

### PLC Control

### `GetSystemStatus()`

```csharp
public SystemStatus GetSystemStatus();
```

#### Purpose

- Reads the PLC system status.

#### Return Value

- [`SystemStatus`](#systemstatus) — Structure with status flags.

#### Throws

- `PlcException` — If read fails.

#### Example

```csharp
SystemStatus status = client.GetSystemStatus();
Console.WriteLine($"RUN: {(status.IsRunning ? "RUNNING" : "STOPPED")}");
Console.WriteLine($"Battery: {(status.BatteryLow ? "LOW" : "OK")}");
Console.WriteLine(status.ToString());
```

#### Related Functions

- [`SetRunStop()`](#setrunstop) — Control RUN/STOP

---

### `SetRunStop()`

```csharp
public void SetRunStop(bool run);
```

#### Purpose

- Controls PLC execution state (RUN or STOP).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `run` | `bool` | `true` = RUN, `false` = STOP |

#### Throws

- `PlcException` — If the command fails.

> ⚠️ **Warning**: Use this function with caution. Stopping a PLC halts program execution.

#### Example

```csharp
client.SetRunStop(false);  // STOP
client.SetRunStop(true);   // RUN
```

#### Related Functions

- [`GetSystemStatus()`](#getsystemstatus) — Read current state

---

### `ControlDiscrete()`

```csharp
public void ControlDiscrete(DeviceType type, ushort address, DiscreteAction action);
```

#### Purpose

- Performs single discrete control operations (ENABLE / DISABLE / SET / RESET).

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `type` | [`DeviceType`](#devicetype) | Device type |
| `address` | `ushort` | Device address |
| `action` | [`DiscreteAction`](#discreteaction) | Control action |

#### Throws

- `PlcException` — If the command fails.

#### Example

```csharp
client.ControlDiscrete(DeviceType.Y, 10, DiscreteAction.Enable);
client.ControlDiscrete(DeviceType.Y, 10, DiscreteAction.Disable);
```

#### Related Functions

- [`ReadEnableStatus()`](#readenablestatus) — Read enable status

---

### Random Access

### `RandomRead()`

```csharp
public RandomReadResult[] RandomRead(RandomReadItem[] items);
```

#### Purpose

- Performs a random mixed read — multiple non-contiguous items of different types.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `items` | `RandomReadItem[]` | Items to read (see [Random Access Structures](#random-access-structures)) |

#### Return Value

- `RandomReadResult[]` — One result per item.

#### Notes

- **ASCII build:** the ASCII assembly emits one CMD 44H (per bit) or CMD 46H (per register) per item. The binary assembly uses a single CMD 48H. The result layout in `RandomReadResult[]` is identical.

#### Example

```csharp
var items = new RandomReadItem[]
{
    new RandomReadItem { deviceType = 0x44,   address = 100, isBit = 0 },  // D100
    new RandomReadItem { deviceType = 0x4D,   address = 50,  isBit = 1 },  // M50
    new RandomReadItem { deviceType = 0x4444, address = 200, isBit = 0 }   // DD200
};
var results = client.RandomRead(items);
Console.WriteLine($"D100 = {results[0].value}");
```

#### Related Functions

- [`RandomWrite()`](#randomwrite) — Random mixed write

---

### `RandomWrite()`

```csharp
public void RandomWrite(RandomWriteItem[] items);
```

#### Purpose

- Performs a random mixed write — multiple non-contiguous items of different types.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `items` | `RandomWriteItem[]` | Items to write (see [Random Access Structures](#random-access-structures)) |

#### Notes

- **ASCII build:** same as [`RandomRead()`](#randomread) — per-item frames in ASCII; single frame in binary.

#### Example

```csharp
var items = new RandomWriteItem[]
{
    new RandomWriteItem { deviceType = 0x44,   address = 300, isBit = 0, value = 12345 },
    new RandomWriteItem { deviceType = 0x4D,   address = 100, isBit = 1, value = 1 },
    new RandomWriteItem { deviceType = 0x4444, address = 400, isBit = 0, value = 0x12345678 }
};
client.RandomWrite(items);
```

#### Related Functions

- [`RandomRead()`](#randomread) — Random mixed read

---

### Diagnostics and Configuration

### `LoopbackTest()`

```csharp
public byte[] LoopbackTest(byte[] testData);
```

#### Purpose

- Performs a loopback test — the PLC echoes the sent data.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `testData` | `byte[]` | Data to send (must be non-empty) |

#### Return Value

- `byte[]` — Echoed data from the PLC.

#### Throws

- `PlcException` — If the test fails.
- `ArgumentException` — If `testData` is `null` or empty.

#### Notes

- In the ASCII assembly the echoed bytes are the payload between `frame[5]` and `frame[N-3]` (no ERR byte in loopback responses). In the binary assembly it is the payload after the standard frame header.

#### Example

```csharp
byte[] sendData = Encoding.ASCII.GetBytes("Hello PLC!");
byte[] response = client.LoopbackTest(sendData);
if (sendData.SequenceEqual(response))
    Console.WriteLine("Loopback PASSED!");
```

#### Related Functions

- [`GetLastError()`](#getlasterror) — Read the error message after a failure

---

### `GetLastErrorCode()`

```csharp
public int GetLastErrorCode();
```

#### Purpose

- Returns the numeric code of the last error. The range is the same as the binary protocol — ASCII character codes are translated internally.

#### Return Value

- `int` — Last error code.

#### Example

```csharp
try
{
    client.ReadUInt16(ExtendedDeviceType.D, 100);
}
catch (PlcException)
{
    Console.WriteLine($"Code: {client.GetLastErrorCode()}");
}
```

#### Related Functions

- [`GetLastError()`](#getlasterror) — Human-readable message

---

### `GetLastError()`

```csharp
public string GetLastError();
```

#### Purpose

- Returns the human-readable message of the last error via `Marshal.PtrToStringAnsi`.

#### Return Value

- `string` — Error message.

#### Example

```csharp
try
{
    client.ReadUInt16(ExtendedDeviceType.D, 100);
}
catch (PlcException)
{
    Console.WriteLine($"Message: {client.GetLastError()}");
}
```

#### Related Functions

- [`GetLastErrorCode()`](#getlasterrorcode) — Numeric error code

---

### `SetTimeout()`

```csharp
public void SetTimeout(int timeoutMs);
```

#### Purpose

- Sets the timeout for communication operations.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `timeoutMs` | `int` | Timeout in milliseconds |

#### Example

```csharp
client.SetTimeout(5000);  // 5 second timeout
```

#### Related Functions

- [`SetRetryCount()`](#setretrycount) — Set retry attempts

---

### `SetRetryCount()`

```csharp
public void SetRetryCount(int retryCount);
```

#### Purpose

- Sets the number of retry attempts for failed operations.

#### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `retryCount` | `int` | Number of retries |

#### Example

```csharp
client.SetRetryCount(5);  // 5 retry attempts
```

#### Related Functions

- [`SetTimeout()`](#settimeout) — Set the timeout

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
        Console.WriteLine($"SDK build: {MPlcBuildInfo.ProtocolName}");

        using (var client = new PlcClient())
        {
            try
            {
                // Connect via Ethernet (single-protocol assembly — no protocol arg)
                client.ConnectEthernet("192.168.2.4", 501);
                Console.WriteLine($"Connected — active protocol: {client.ProtocolName()}");

                // Read D100
                ushort d100 = client.ReadUInt16(ExtendedDeviceType.D, 100);
                Console.WriteLine($"D100 = {d100}");

                // Write D200
                client.WriteUInt16(ExtendedDeviceType.D, 200, 12345);

                // Read float from DR100
                float pressure = client.ReadFloat(ExtendedDeviceType.DR, 100);
                Console.WriteLine($"Pressure = {pressure:F2} kPa");

                // Read via string address
                uint dd100 = client.ReadUInt32("DD100");
                Console.WriteLine($"DD100 = {dd100} (0x{dd100:X8})");

                // System status
                SystemStatus status = client.GetSystemStatus();
                Console.WriteLine($"PLC Running: {status.IsRunning}");

                // Loopback
                byte[] testData = Encoding.ASCII.GetBytes("Hello PLC!");
                byte[] response = client.LoopbackTest(testData);
                Console.WriteLine($"Loopback: {(testData.SequenceEqual(response) ? "PASSED" : "FAILED")}");

                client.Disconnect();
            }
            catch (PlcException ex)
            {
                Console.WriteLine($"Error: {ex.Message}");
            }
        }
    }
}
```

## Complete Usage Example — ASCII (COMBINED assembly only)

```csharp
using MPlc;
using System;

class Program
{
    static void Main()
    {
        using (var client = new PlcClient())
        {
            try
            {
                // Select ASCII for FBs-Series
                client.SetProtocol(ProtocolType.ASCII);

                // FBs defaults: 9600 7E1
                client.ConnectSerial("COM7", 9600, 7, 1, 'E', 1, 3000);
                Console.WriteLine($"Connected — {client.ProtocolName()}");

                // Read aligned word overlay start (ASCII stride 8)
                ushort[] ws = client.ReadRegistersEx(ExtendedDeviceType.WS, 96, 5);
                for (int i = 0; i < 5; i++)
                    Console.WriteLine($"WS{96 + i} = {ws[i]}");

                // 32-bit round-trip
                client.WriteUInt32(ExtendedDeviceType.DD, 100, 0x12345678);
                uint back = client.ReadUInt32(ExtendedDeviceType.DD, 100);
                Console.WriteLine($"DD100 round-trip: 0x{back:X8}");

                client.Disconnect();
            }
            catch (PlcException ex)
            {
                Console.WriteLine($"Error: {ex.Message}");
            }
        }
    }
}
```

## Build Modes and Command Line

The C# assembly is built with `dotnet build` and inherits its build mode from the native DLLs staged in `csharp_bindings/lib/`.

### Prerequisites (staged native DLLs)

```powershell
# Stage all native DLLs the assembly will P/Invoke into
New-Item -ItemType Directory csharp_bindings\lib -Force
Copy-Item build-binary\bin\client_lib.dll      tools\MPlcDebugTool\bin\ -Force
Copy-Item build-binary\bin\client_lib.dll      csharp_bindings\lib\
Copy-Item build-binary\bin\packet_maker.dll    csharp_bindings\lib\
Copy-Item build-ascii\bin\ascii_protocol.dll   csharp_bindings\lib\
```

### Build the two assemblies

```powershell
cd csharp_bindings

# Binary assembly
dotnet build -c Release -p:FATEK_PROTOCOL=BINARY

# ASCII assembly
dotnet build -c Release -p:FATEK_PROTOCOL=ASCII

# Run
dotnet run --no-build -c Release
```

### Detecting the build mode from C#

```csharp
Console.WriteLine(MPlcBuildInfo.ProtocolName);
Console.WriteLine($"Build ID: {MPlcBuildInfo.BuildId}");   // 0, 1, or 3

// Runtime protocol selection only exists in COMBINED assemblies
#if FATEK_HAS_BOTH_PROTOCOLS
    client.SetProtocol(ProtocolType.ASCII);
#endif
```

> **Note**: The C# assembly does not have a separate "COMBINED" build target — the `FATEK_HAS_BOTH_PROTOCOLS` symbol is only defined when the native `client_lib.dll` was built in combined mode and the C# project defines the matching symbol. Consult the installer's `csharp-binary\` and `csharp-ascii\` prebuilt assemblies for what ships in each installer.

## Version

**Version:** 1.2.0 | **Last Updated:** 2026-11-04