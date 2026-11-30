# **Modern C++ Wrapper**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**File:** `MPlcClient.hpp` / `MPlcClient.cpp` | **Module:** cpp_wrapper

## Overview

The M-PLC C++ Wrapper provides a **modern, type-safe, RAII-based interface** for the C client library. It is **protocol-aware**: every method works identically for the **Binary protocol (M-Series)** and the **ASCII protocol (FBs-Series)**, with the protocol fixed at compile time (`FATEK_BUILD_BINARY` / `FATEK_BUILD_ASCII`) or selected at runtime (`FATEK_BUILD_COMBINED`).
It features:

- **RAII Pattern** — Automatic resource cleanup
- **Exception Handling** — `PlcException` for error reporting (carries both message and numeric error code)
- **Type Safety** — Strongly typed enums (`ExtendedDeviceType`, `DataType`, `ConnectionType`, `ProtocolType`) and `std::vector` batches instead of raw pointers
- **Lambda Callbacks** — `std::function` callbacks for subscriptions, connection events, and errors
- **Thread-Safe Subscriptions** — Background polling threads with change callbacks
- **Runtime Protocol Selection (COMBINED builds)** — `setProtocol()` / `getProtocol()` / `protocolName()`
- **Zero External Dependencies** — Uses only C++17 standard library

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
C:/Program Files/MPlcSDK_Binary_V1.2.0/MPLC_examples/cpp/ (binary C++ examples)
C:/Program Files/MPlcSDK_ASCII_V1.2.0/ASCII_examples/cpp/ (ASCII C++ examples)
```

| Example | Description |
|---------|-------------|
| `cpp_example.cpp`| Modern C++ with RAII, templates, and all operations |
| `cpp_callbacks_example.cpp`| Lambda callbacks and subshtmliptions with polling threads |
| `ascii_cpp_example.cpp` | Modern C++ using ASCII protocol (FBs-Series) |

## Architecture

<pre>
    ┌─────────────────────────────────────────────────────────────────┐
    │                    C++ Wrapper (MPlcClient)                     │
    ├─────────────────────────────────────────────────────────────────┤
    │                                                                 │
    │  ┌─────────────────────────────────────────────────────────┐    │
    │  │                     MPlc::Client                        │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │              Connection Management              │    │    │
    │  │  │            <a href="#connect">connect()</a> / <a href="#connectex">connectEx()</a>              │    │    │
    │  │  │          <a href="#disconnect">disconnect()</a> / <a href="#isconnected">isConnected()</a>           │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │      Protocol Selection (COMBINED only)         │    │    │
    │  │  │       <a href="#setprotocol">setProtocol()</a> / <a href="#getprotocol">getProtocol()</a>             │    │    │
    │  │  │              <a href="#protocolname">protocolName()</a>                     │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │       Legacy Register Operations (D only)       │    │    │
    │  │  │         <a href="#readregister">readRegister()</a> / <a href="#writeregister">writeRegister()</a>        │    │    │
    │  │  │        <a href="#readregisters">readRegisters()</a> / <a href="#writeregisters">writeRegisters()</a>       │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │         Word Device Operations (16-bit)         │    │    │
    │  │  │        <a href="#readworddevice">readWordDevice()</a> / <a href="#writeworddevice">writeWordDevice()</a>     │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │              Batch Operations (16-bit)          │    │    │
    │  │  │        <a href="#readregistersex">readRegistersEx()</a> / <a href="#writeregistersex">writeRegistersEx()</a>   │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │               Batch 32-bit Operations           │    │    │
    │  │  │         <a href="#readregisters32">readRegisters32()</a> / <a href="#writeregisters32">writeRegisters32()</a>  │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                 Discrete Operations             │    │    │
    │  │  │           <a href="#readdiscrete">readDiscrete()</a> / <a href="#writediscrete">writeDiscrete()</a>      │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                   PLC Control                   │    │    │
    │  │  │          <a href="#getsystemstatus">getSystemStatus()</a> / <a href="#setrunstop">setRunStop()</a>       │    │    │
    │  │  │        <a href="#controldiscrete">controlDiscrete()</a> / <a href="#readenablestatus">readEnableStatus()</a>   │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │       Typed Operations (Device Type + Address)  │    │    │
    │  │  │               <a href="#readbit">readBit()</a> / <a href="#writebit">writeBit()</a>            │    │    │
    │  │  │            <a href="#readuint16">readUInt16()</a> / <a href="#writeuint16">writeUInt16()</a>         │    │    │
    │  │  │            <a href="#readuint32">readUInt32()</a> / <a href="#writeuint32">writeUInt32()</a>         │    │    │
    │  │  │             <a href="#readfloat">readFloat()</a> / <a href="#writefloat">writeFloat()</a>          │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │         Type-Safe Operations (PlcValue)         │    │    │
    │  │  │           <a href="#readtyped">readTyped()</a> / <a href="#writetyped">writeTyped()</a>            │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │             String Address Operations           │    │    │
    │  │  │                <a href="#read">read()</a> / <a href="#write">write()</a>                 │    │    │
    │  │  │        <a href="#readmultiple">readMultiple()</a> / <a href="#writemultiple">writeMultiple()</a>         │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │           Convenience String Methods            │    │    │
    │  │  │        <a href="#readuint16_str">readUInt16()</a> / <a href="#writeuint16_str">writeUInt16()</a> (string)    │    │    │
    │  │  │        <a href="#readuint32_str">readUInt32()</a> / <a href="#writeuint32_str">writeUInt32()</a> (string)    │    │    │
    │  │  │         <a href="#readfloat_str">readFloat()</a> / <a href="#writefloat_str">writeFloat()</a> (string)     │    │    │
    │  │  │           <a href="#readbit_str">readBit()</a> / <a href="#writebit_str">writeBit()</a> (string)       │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │            Subscriptions (Threaded)             │    │    │
    │  │  │    <a href="#subscriberegister">subscribeRegister()</a> / <a href="#subscriberegisterex">subscribeRegisterEx()</a>  │    │    │
    │  │  │    <a href="#subscribediscrete">subscribeDiscrete()</a> / <a href="#unsubscribe">unsubscribe()</a>          │    │    │
    │  │  │               <a href="#unsubscribeall">unsubscribeAll()</a>                  │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                    Callbacks                    │    │    │
    │  │  │    <a href="#setconnectioncallback">setConnectionCallback()</a> / <a href="#seterrorcallback">setErrorCallback()</a> │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │            Diagnostics & Configuration          │    │    │
    │  │  │         <a href="#loopbacktest">loopbackTest()</a> / <a href="#getlasterror">getLastError()</a>         │    │    │
    │  │  │        <a href="#settimeout">setTimeout()</a> / <a href="#setretrycount">setRetryCount()</a>           │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  └─────────────────────────────────────────────────────────┘    │
    │                                                                 │
    └─────────────────────────────────────────────────────────────────┘
                                        │
                                        ▼
┌──────────────────────────────────────────────────────────────────────────┐
│                    C Client Library (plc_client)                         │
│                                                                          │
│               <a href="../client_lib/plc_client.html#plc-client-create">plc_client_create()</a>   <a href="../client_lib/plc_client.html#plc-client-destroy">plc_client_destroy()</a>                 │
│               <a href="../client_lib/plc_client.html#plc-client-connect">plc_client_connect()</a>  <a href="../client_lib/plc_client.html#plc-client-connect-ex">plc_client_connect_ex()</a>              │
│         <a href="../client_lib/plc_client.html#plc_client-read-register">plc_client_read_register()</a>  <a href="../client_lib/plc_client.html#plc-client-write-register">plc_client_write_register()</a>          │                            |                        <a href="../client_lib/plc_client.html#plc-client-set-protocol">plc_client_set_protocol()</a>  (COMBINED)             |
│         <a href="../client_lib/plc_client.html#plc-client-read-register-32">plc_client_read_register_32()</a>  <a href="../client_lib/plc_client.html#plc-client-write-register-32">plc_client_write_register_32()</a>    │
│         <a href="../client_lib/plc_client.html#plc-client-random-read">plc_client_random_read()</a>  <a href="../client_lib/plc_client.html#plc-client-random-write">plc_client_random_write()</a>              │
│         <a href="../client_lib/plc_client.html#plc-client-get-system-status">plc_client_get_system_status()</a>  <a href="../client_lib/plc_client.html#plc-client-set-run-stop">plc_client_set_run_stop()</a>        │
│         <a href="../client_lib/plc_client.html#plc-client-loopback-test">plc_client_loopback_test()</a>  <a href="../client_lib/plc_client.html#plc-client-read-typed">plc_client_read_typed()</a>              │
└──────────────────────────────────────────────────────────────────────────┘
</pre>

## Protocol Name Constant

```cpp
// Defined in MPlcClient.hpp
#if defined(FATEK_BUILD_COMBINED)
    #define MPLC_PROTOCOL_NAME "Binary + ASCII (Combined)"
#elif defined(FATEK_BUILD_ASCII)
    #define MPLC_PROTOCOL_NAME "ASCII (FBs Series)"
#else
    #define MPLC_PROTOCOL_NAME "Binary (M Series)"
#endif
```
- `MPLC_PROTOCOL_NAME` is a compile-time string describing the current build. It is always defined; `Client::protocolName()` returns it in single-protocol builds (where `setProtocol / getProtocol` do not exist). In COMBINED builds, `protocolName()` returns the currently selected protocol's name.

## Protocol Type (COMBINED only)
```cpp
#if defined(FATEK_BUILD_COMBINED)
enum class ProtocolType {
    BINARY = 0,   // M-Series (packet_maker)
    ASCII  = 1    // FBs-Series (ascii_protocol)
};
#endif
```

- Only defined when the SDK is built with `-DFATEK_PROTOCOL=COMBINED`. See `setProtocol()` for runtime protocol selection.

## Extended Connection Parameters
```cpp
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

#if defined(FATEK_BUILD_COMBINED)
    ProtocolType protocol = ProtocolType::BINARY;
#endif
};
```

- The `protocol` field is only present in COMBINED builds. In single-protocol builds the protocol is compile-time fixed.

- The legacy `MPlc::ConnectionParams` struct (used by `connect()`) also carries an optional `protocol` field in COMBINED builds:

```cpp
struct ConnectionParams {
    std::string ipAddress = "192.168.1.100";
    int port = 500;
    int timeoutMs = 3000;
    int retryCount = 3;
    uint8_t stationId = 1;
#if defined(FATEK_BUILD_COMBINED)
    ProtocolType protocol = ProtocolType::BINARY;
#endif
};
```

## Function Reference

| Category | Methods | Link |
|----------|---------|------|
| **Connection Management** | `connect()`, `connectEx()`, `disconnect()`, `isConnected()` | [Details](#connection-management) |
| **Protocol Selection** | `setProtocol()`, `getProtocol()`, `protocolName()` | [Details](#protocol-selection) |
| **Legacy Register Ops** | `readRegister()`, `writeRegister()`, `readRegisters()`, `writeRegisters()` | [Details](#legacy-register-operations) |
| **Word Device Ops** | `readWordDevice()`, `writeWordDevice()` | [Details](#word-device-operations) |
| **Batch 16-bit Ops** | `readRegistersEx()`, `writeRegistersEx()` | [Details](#batch-16-bit-operations) |
| **Batch 32-bit Ops** | `readRegisters32()`, `writeRegisters32()` | [Details](#batch-32-bit-operations) |
| **Discrete Ops** | `readDiscrete()`, `writeDiscrete()` | [Details](#discrete-operations) |
| **PLC Control** | `getSystemStatus()`, `setRunStop()`, `controlDiscrete()`, `readEnableStatus()` | [Details](#plc-control) |
| **Typed Operations** | `readBit()`, `writeBit()`, `readUInt16()`, `writeUInt16()`, `readUInt32()`, `writeUInt32()`, `readFloat()`, `writeFloat()` | [Details](#typed-operations) |
| **Type-Safe Ops** | `readTyped()`, `writeTyped()` | [Details](#type-safe-operations) |
| **String Address Ops** | `read()`, `write()`, `readMultiple()`, `writeMultiple()` | [Details](#string-address-operations) |
| **Convenience String** | `readUInt16()`, `writeUInt16()`, `readUInt32()`, `writeUInt32()`, `readFloat()`, `writeFloat()`, `readBit()`, `writeBit()` | [Details](#convenience-string-methods) |
| **Subscriptions** | `subscribeRegister()`, `subscribeRegisterEx()`, `subscribeDiscrete()`, `unsubscribe()`, `unsubscribeAll()` | [Details](#subscriptions) |
| **Callbacks** | `setConnectionCallback()`, `setErrorCallback()` | [Details](#callbacks) |
| **Diagnostics & Config** | `loopbackTest()`, `getLastError()`, `setTimeout()`, `setRetryCount()` | [Details](#diagnostics--configuration) |

---
## Alignment Rule
Two device families — the word overlays (`WX, WY, WM`) and the double-word overlays (`DWX, DWY, DWM`) — require their addresses to be multiples of a per-protocol stride:

| **Overlay device**	| **Binary stride (M-Series)**	| **ASCII stride (FBs-Series)**| 
|-------------------|-------------------------|------------------|
| `WX`, `WY`, `WM`	| multiple of 16	| multiple of 8| 
| `DWX`, `DWY`, `DWM`	| multiple of 32	| multiple of 16| 

- The C++ wrapper propagates the alignment check from `plc_client.c::validate_alignment()` — a misaligned call throws `MPlc::PlcException` with the message:

```text
"<operation> failed: Address not aligned for device 0x.. at address ..
 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"
```
- No alignment requirement for: `X, Y, M, S, T, C, D, R, F, WS, WT, WC, RT, RC, DD, DR, DF, DWS, DWT, DWC, DRT, DRC`.
- In COMBINED builds the stride is chosen per call from `client->protocol`.

---

## Connection Management
### `connect()`

```cpp
void MPlc::Client::connect(const ConnectionParams& params){
    ExtendedConnectionParams extParams;
    extParams.type = ConnectionType::ETHERNET;
    extParams.ipAddress = params.ipAddress;
    extParams.port = params.port;
    extParams.timeoutMs = params.timeoutMs;
    extParams.retryCount = params.retryCount;
    extParams.stationId = params.stationId;
    
    connectEx(extParams);
}
```
### Purpose
- Connects to a PLC via Ethernet (TCP/IP). This is the legacy connection method wraps `connectEx()` internally.

### Parameters
| Parameter | Type                     | Description               |
|-----------|--------------------------|---------------------------|
| params    | `const ConnectionParams&`  | Connection parameters     |


### Throws
- `PlcException` - If connection fails

### Example
```cpp
MPlc::ConnectionParams params;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
#if defined(FATEK_BUILD_COMBINED)
    params.protocol = MPlc::ProtocolType::BINARY;
#endif

client.connect(params);
std::cout << "Connected!" << std::endl;
```

### Related Functions
- [`connectEx()`](#connectex) - Extended connection
- [`disconnect()`](#disconnect) - Disconnect
- [`isConnected()`](#isconnected) - Check connection


----
### `connectEx()`
```cpp
void MPlc::Client::connectEx(const ExtendedConnectionParams& params){
    ::ExtendedConnectionParams cParams;
    cParams.type = static_cast<::ConnectionType>(params.type);
    cParams.timeoutMs = params.timeoutMs;
    cParams.retryCount = params.retryCount;
    cParams.stationId = params.stationId;

}
```

### Purpose
- Connects to a PLC via Ethernet, Serial, or USB. In COMBINED builds, `params.protocol` selects the protocol; in single-protocol builds the protocol is compile-time fixed.

### Parameters
| Parameter | Type                           | Description                   |
|-----------|--------------------------------|-------------------------------|
| params    | `const ExtendedConnectionParams&`| Extended connection parameters|


### Throws
- `PlcException` - If connection fails

### Example: Ethernet
```cpp
MPlc::ExtendedConnectionParams params;
params.type = MPlc::ConnectionType::ETHERNET;
params.ipAddress = "192.168.2.4";
params.port = 501;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
#if defined(FATEK_BUILD_COMBINED)
    params.protocol = MPlc::ProtocolType::BINARY;
#endif

client.connectEx(params);
```
---
### Example: Serial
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
#if defined(FATEK_BUILD_COMBINED)
    params.protocol = MPlc::ProtocolType::BINARY;
#endif

client.connectEx(params);
```
---

### Example: USB
```cpp
MPlc::ExtendedConnectionParams params;
params.type = MPlc::ConnectionType::USB;
params.timeoutMs = 3000;
params.retryCount = 3;
params.stationId = 1;
params.serial.portName = "COM5";
params.serial.baudRate = 9600;
params.serial.dataBits = 8;
params.serial.stopBits = 1;
params.serial.parity = 'N';
#if defined(FATEK_BUILD_COMBINED)
    params.protocol = MPlc::ProtocolType::BINARY;
#endif

client.connectEx(params);
```
---
### Example: ASCII over Serial (COMBINED build)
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
#if defined(FATEK_BUILD_COMBINED)
    params.protocol = MPlc::ProtocolType::ASCII;
#endif

client.connectEx(params);
```

### Related Functions
- [`connect()`](#connect) - Legacy Ethernet connection
- [`disconnect()`](#disconnect) - Disconnect
- [`isConnected()`](#isconnected) - Check connection
- [`setProtocol()`](#setprotocol) — Change protocol without reconnecting (COMBINED only)
---

### `connectSerial()`
```cpp
// COMBINED build
void MPlc::Client::connectSerial(const std::string& portName,
                                 int baudRate = 9600,
                                 int dataBits = 7,
                                 int stopBits = 1,
                                 char parity  = 'E',
                                 uint8_t stationId = 1,
                                 int timeoutMs = 3000,
                                 ProtocolType protocol = ProtocolType::ASCII);

// Single-protocol build
void MPlc::Client::connectSerial(const std::string& portName,
                                 int baudRate = 9600,
                                 int dataBits = 7,
                                 int stopBits = 1,
                                 char parity  = 'E',
                                 uint8_t stationId = 1,
                                 int timeoutMs = 3000);
```
### Purpose
- Primitive-argument serial connect. Builds an `ExtendedConnectionParams` internally and calls `connectEx()`.

### Parameters
| Parameter	        |Type	           |Description|
|------------------|-------------------|------------|
| `portName`	        |const std::string&	    |COM port name|
| `baudRate`	        |int	                    |Default 9600|
| `dataBits`	        |int	                    |Default 7 (FBs convention)|
| `stopBits`	        |int	                    |Default 1|
| `parity`	        |char	               | Default 'E' (FBs convention)|
| `stationId`	        |uint8_t	                |Default 1|
| `timeoutMs`	        |int	                    |Default 3000|
| `protocol`	        |ProtocolType	       | COMBINED only, default ASCII|

### Throws
- `PlcException` — If connection fails

> **Notes**
- The default arguments are tuned for FBs-Series PLCs (7E1, station 1, ASCII protocol in COMBINED builds). For M-Series binary, pass `dataBits=8, parity='N', protocol=ProtocolType::BINARY`explicitly (in COMBINED builds).

- The trailing `protocol` parameter does not exist in single-protocol builds.

### Example
```cpp
// FBs-Series defaults (ASCII)
client.connectSerial("COM7");

// M-Series over serial (COMBINED build)
#if defined(FATEK_BUILD_COMBINED)
    client.connectSerial("COM3", 9600, 8, 1, 'N', 1, 3000,
                         MPlc::ProtocolType::BINARY);
#endif
```

### Related Functions
- [`connectEthernet()`](#connectethernet) — Primitive Ethernet connect
- [`connectEx()`](#connectex) — Generic connect

---

### `connectEthernet()`

```cpp
// COMBINED build
void MPlc::Client::connectEthernet(const std::string& ipAddress,
                                   int port = 500,
                                   uint8_t stationId = 1,
                                   int timeoutMs = 3000,
                                   ProtocolType protocol = ProtocolType::BINARY);

// Single-protocol build
void MPlc::Client::connectEthernet(const std::string& ipAddress,
                                   int port = 500,
                                   uint8_t stationId = 1,
                                   int timeoutMs = 3000);
```

### Purpose
- Primitive-argument Ethernet connect. Builds an `ExtendedConnectionParams` internally and calls `connectEx()`.

### Parameters
| Parameter	    |Type	                |Description|
|---------------|-----------------------|-----------|
| `ipAddress`	    |`const std::string&`	|PLC IP address|
| `port`	        |`int`	                |    Default 500|
| `stationId`	    |`uint8_t`	            |    Default 1|
| `timeoutMs`	    |`int`	                |    Default 3000|
| `protocol`	    |`ProtocolType`	        |COMBINED only, default BINARY|

### Throws
- `PlcException` — If connection fails

> **Notes**
- The default `protocol` in COMBINED builds is `BINARY` — different from `connectSerial()`(which defaults to `ASCII`). This reflects the fact that Ethernet is most commonly used with M-Series PLCs.

- Port `500` is the SDK default; some M-Series models use 501. Pass port = 501 for those.

### Example
```cpp
client.connectEthernet("192.168.2.4");
```

### Related Functions
- [`connectSerial()`](#connectserial) — Primitive serial connect
- [`connectEx()`](#connectex) — Generic connect
---

### `disconnect()`

```cpp
void MPlc::Client::disconnect(){
    plc_client_disconnect(m_impl->client);
}
```

### Purpose
- Disconnects from the PLC and closes the transport connection.

### Parameters
- None.

### Example
```cpp
client.disconnect();
std::cout << "Disconnected" << std::endl;
```

### Related Functions
- [`connect()`](#connect) - Connect
- [`connectEx()`](#connectex) - Extended connect
- [`isConnected()`](#isconnected) - Check connection


---
###  `isConnected()`
```cpp
bool MPlc::Client::isConnected() const noexcept{
    return plc_client_is_connected(m_impl->client) != 0;
}
```

### Purpose
- Checks if the client is currently connected to a PLC.

### Parameters
- None.

### Return Value
- `true` - Connected
- `false` - Not connected

### Example
```cpp
if (client.isConnected()) {
    std::cout << "Connected to PLC" << std::endl;
} else {
    std::cout << "Not connected" << std::endl;
}
```

### Related Functions
- [`connect()`](#connect) - Connect
- [`connectEx()`](#connectex) - Extended connect
- [`disconnect()`](#disconnect) - Disconnect

---

## Protocol Selection

### `setProtocol()`
```cpp
#if defined(FATEK_BUILD_COMBINED)
void MPlc::Client::setProtocol(ProtocolType protocol);
#endif
```
### Purpose
- Selects the active protocol for subsequent operations. COMBINED builds only.

### Parameters
|Parameter	|Type	|Description|
|-----------|-------|------------|
|`protocol`	|`ProtocolType`	|`BINARY or ASCII`|

### Throws
- None (`setProtocol` on the C side returns 0/-1; the C++ wrapper currently ignores the return value but the call cannot fail for a valid enum).

> Notes
- Recommended: call before `connect() / connectEx()` so the first frame is emitted with the correct protocol.

- Can also be called while connected to switch protocols between operation groups.

### Example
```cpp
#if defined(FATEK_BUILD_COMBINED)
    client.setProtocol(MPlc::ProtocolType::ASCII);
#endif
```

### Related Functions
- [`getProtocol()`](#getprotocol) — Query current protocol
- [`protocolName()`](#protocolname) — Enum → string
- [`connectEx()`](#connectex) — Set protocol during connect
---

### `getProtocol()`
```cpp
#if defined(FATEK_BUILD_COMBINED)
ProtocolType MPlc::Client::getProtocol() const noexcept;
#endif
```

### Purpose
-Returns the currently selected protocol. **COMBINED builds only.**

### Return Value
- Active `ProtocolType`.

### Example
```cpp
#if defined(FATEK_BUILD_COMBINED)
    auto p = client.getProtocol();
    std::cout << "Active: " << (p == MPlc::ProtocolType::ASCII
                                ? "ASCII" : "Binary") << "\n";
#endif
```

### Related Functions
- [`setProtocol()`](#setprotocol) — Set protocol
- [`protocolName()`](#protocolname) — Enum → string

----

### `protocolName()`
```cpp
// COMBINED build
std::string MPlc::Client::protocolName() const;

// Single-protocol build
std::string MPlc::Client::protocolName() const;   // returns MPLC_PROTOCOL_NAME
```

### Purpose
- Returns a human-readable string for the active protocol. Present in every build mode — in single-protocol builds it returns the compile-time constant `MPLC_PROTOCOL_NAME`.

### Return Value
Build mode	Returned string
FATEK_BUILD_BINARY	"Binary (M Series)"
FATEK_BUILD_ASCII	"ASCII (FBs Series)"
FATEK_BUILD_COMBINED + BINARY	"Binary (M Series)"
FATEK_BUILD_COMBINED + ASCII	"ASCII (FBs Series)"

### Example
```cpp
std::cout << "Protocol: " << client.protocolName() << "\n";
```

### Related Functions
- [`setProtocol()`](#setprotocol) — Set protocol
- [`getProtocol()`](#getprotocol) — Query current protocol

---

## Legacy Register Operations

### `readRegister()`
```cpp
uint16_t MPlc::Client::readRegister(uint16_t address){
    m_impl->checkConnected();
    uint16_t value;
    int result = plc_client_read_register(m_impl->client, address, &value);
    m_impl->checkResult(result, "Read register");
    return value;
}
```

### Purpose
- Reads a 16-bit value from a D register (Data Register).

### Parameters
| Parameter | Type      | Description                     |
|-----------|-----------|---------------------------------|
|` address`   | `uint16_t`  | Register address (0-4095)       |


### Return Value
- `uint16_t` - The read value

### Throws
- `PlcException` - If read fails

### Example
```cpp
uint16_t value = client.readRegister(100);
std::cout << "D100 = " << value << std::endl;
```

### Related Functions
- [`writeRegister()`](#writeregister) - Write D register
- [`readRegisters()`](#readregisters) - Batch read

---

### `writeRegister()`
```cpp
void MPlc::Client::writeRegister(uint16_t address, uint16_t value){
    m_impl->checkConnected();
    int result = plc_client_write_register(m_impl->client, address, value);
    m_impl->checkResult(result, "Write register");
}
```

### Purpose
- Writes a 16-bit value to a D register (Data Register).

### Parameters
| Parameter | Type      | Description                     |
|-----------|-----------|---------------------------------|
| `address`   | `uint16_t`  | Register address (0-4095)       |
| `value`     | `uint16_t`  | Value to write                  |


### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeRegister(200, 12345);
std::cout << "D200 = 12345 written" << std::endl;
```

### Related Functions
- [`readRegister()`](#readregister) - Read D register
- [`writeRegisters()`](#writeregisters) - Batch write

---
### `readRegisters()`
```cpp
std::vector<uint16_t> MPlc::Client::readRegisters(uint16_t startAddress, uint16_t count){
    m_impl->checkConnected();
    std::vector<uint16_t> values(count);
    int result = plc_client_read_registers(m_impl->client, startAddress, count, values.data());
    m_impl->checkResult(result, "Read registers");
    return values;
}
```

### Purpose
- Batch reads multiple D registers.

### Parameters
| Parameter    | Type      | Description                     |
|--------------|-----------|---------------------------------|
| `startAddress` | `uint16_t`  | Starting address                |
| `count`        | `uint16_t`  | Number of registers (1-64)      |


### Return Value
- `std::vector<uint16_t>` - Vector of read values

### Throws
- `PlcException` - If read fails

### Example
```cpp
auto values = client.readRegisters(100, 5);
for (int i = 0; i < 5; i++) {
    std::cout << "D" << (100 + i) << " = " << values[i] << std::endl;
}
```

### Related Functions
- [`writeRegisters()`](#writeregisters) - Batch write
- [`readRegister()`](#readregister) - Single read

---

### `writeRegisters()`
```cpp
void MPlc::Client::writeRegisters(uint16_t startAddress, const std::vector<uint16_t>& values){
    m_impl->checkConnected();
    int result = plc_client_write_registers(m_impl->client, startAddress, 
                                             static_cast<uint16_t>(values.size()), 
                                             values.data());
    m_impl->checkResult(result, "Write registers");
}
```

### Purpose
- Batch writes multiple D registers.

### Parameters
| Parameter    | Type                          | Description                     |
|--------------|-------------------------------|---------------------------------|
| `startAddress` | `uint16_t`                      | Starting address                |
| `values`       | `const std::vector<uint16_t>&`  | Values to write (1-64)          |


### Throws
- `PlcException` - If write fails

### Example
```cpp
std::vector<uint16_t> values = {100, 200, 300};
client.writeRegisters(200, values);
std::cout << "D200-D202 written" << std::endl;
```

### Related Functions
- [`readRegisters()`](#readregisters) - Batch read
- [`writeRegister()`](#writeregister) - Single write

---


## Word Device Operations
### `readWordDevice()`
```cpp
uint16_t MPlc::Client::readWordDevice(ExtendedDeviceType type, uint16_t address){
    m_impl->checkConnected();
    uint16_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_ex(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read word device");
    return value;
}
```

### Purpose
- Reads a 16-bit value from any word device type `(WS, WT, WC, RT, RC, WX, WY, WM)`.

### Parameters
| Parameter | Type               | Description        |
|-----------|--------------------|--------------------|
| `type`      | `ExtendedDeviceType` | Device type        |
| `address`   | `uint16_t`           | Device address     |


### Return Value
- `uint16_t` - The read value

### Throws
- `PlcException` - If read fails

### Example
```cpp
// Read WS100 (Word Step)
uint16_t wsValue = client.readWordDevice(MPlc::ExtendedDeviceType::WS, 100);
std::cout << "WS100 = " << wsValue << std::endl;

// Read RT50 (Retentive Timer)
uint16_t rtValue = client.readWordDevice(MPlc::ExtendedDeviceType::RT, 50);
std::cout << "RT50 = " << rtValue << std::endl;
```

### Related Functions
- [`writeWordDevice()`](#writeworddevice) - Write word device
- [`readUInt16()`](#readuint16) - Typed read

---

### `writeWordDevice()`
```cpp
void MPlc::Client::writeWordDevice(ExtendedDeviceType type, uint16_t address, uint16_t value){
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_ex(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write word device");
}
```

### Purpose
- Writes a 16-bit value to any writable word device type `(WS, WT, WC, RT, RC, WY, WM)`.

### Parameters
| Parameter | Type               | Description        |
|-----------|--------------------|--------------------|
| `type`      | `ExtendedDeviceType` | Device type        |
| `address`   | `uint16_t`           | Device address     |
| `value`     | `uint16_t`           | Value to write     |


### Throws
- `PlcException` - If write fails

### Example
```cpp
// Write to WS200
client.writeWordDevice(MPlc::ExtendedDeviceType::WS, 200, 5678);
std::cout << "WS200 = 5678 written" << std::endl;

// Write to RT50
client.writeWordDevice(MPlc::ExtendedDeviceType::RT, 50, 1234);
std::cout << "RT50 = 1234 written" << std::endl;
```

### Related Functions
- [`readWordDevice()`](#readworddevice) - Read word device
- [`writeUInt16()`](#writeuint16) - Typed write

---

## Batch 16-bit Operations
### readRegistersEx()
```cpp
void MPlc::Client::readRegistersEx(uint32_t deviceType, 
                                    uint16_t startAddress, 
                                    uint16_t count, 
                                    std::vector<uint16_t>& values)
```


### Purpose
- Batch reads multiple 16-bit values from any device type (by device type code).

### Parameters
| Parameter    | Type                     | Description                     |
|--------------|--------------------------|---------------------------------|
| `deviceType`   | `uint32_t`                 | Device type code                |
| `startAddress` | `uint16_t`                 | Starting address                |
| `count`        | `uint16_t`                 | Number of values (1-64)         |
| `values`       | `std::vector<uint16_t>&`   | Output: Read values             |


### Throws
- `PlcException` - If read fails

### Example
```cpp
std::vector<uint16_t> values(5);
client.readRegistersEx(0x5753, 100, 5, values);  // WS100-WS104
for (int i = 0; i < 5; i++) {
    std::cout << "WS" << (100 + i) << " = " << values[i] << std::endl;
}
```

### Related Functions
- [`writeRegistersEx()`](#writeregistersex) - Batch write 16-bit
- [`readRegisters()`](#readregisters) - Batch read D only

---

### `writeRegistersEx()`
```cpp
void MPlc::Client::writeRegistersEx(uint32_t deviceType, 
                                     uint16_t startAddress, 
                                     uint16_t count, 
                                     const uint16_t* values)
```

### Purpose
- Batch writes multiple 16-bit values to any device type (by device type code).

### Parameters
| Parameter    | Type             | Description                     |
|--------------|------------------|---------------------------------|
| `deviceType`   | `uint32_t`         | Device type code                |
| `startAddress` | `uint16_t`         | Starting address                |
| `count`        | `uint16_t`         | Number of values (1-64)         |
| `values`       | `const uint16_t*`  | Values to write                 |

### Throws
- `PlcException` - If write fails

### Example
```cpp
uint16_t values[3] = {111, 222, 333};
client.writeRegistersEx(0x5254, 50, 3, values);  // RT50-RT52
std::cout << "RT50-RT52 written" << std::endl;
```

### Related Functions
- [`readRegistersEx()`](#readregistersex) - Batch read 16-bit
- [`writeRegisters()`](#writeregisters) - Batch write D only

---

## Batch 32-bit Operations
###  `readRegisters32()`
```cpp
std::vector<uint32_t> MPlc::Client::readRegisters32(ExtendedDeviceType type,
                                                     uint16_t startAddress,
                                                     uint16_t count);
void MPlc::Client::readRegisters32(uint32_t deviceType,
                                    uint16_t startAddress,
                                    uint16_t count,
                                    std::vector<uint32_t>& values);
```

### Purpose
- Batch reads multiple 32-bit values from any 32-bit device type.

### Parameters (overload 1 — typed)
| Parameter    | Type               | Description             |
|--------------|--------------------|-------------------------|
| type         | ExtendedDeviceType | Device type             |
| startAddress | uint16_t           | Starting address        |
| count        | uint16_t           | Number of values (1-32) |

### Return Value
- `std::vector<uint32_t>` - Vector of read values

### Parameters (overload 2 — raw)
|   Parameter	     |   Type	              |  Description|
|--------------------|------------------------|-------------------|
|   deviceType	      | `uint32_t`	           | Device type code|
|   startAddress	  | `uint16_t`	           | Starting address|
|   count	          | `uint16_t`	           | Number of values (1-32)|
|   values	          | `std::vector<uint32_t>&`|	Output vector|

### Throws
- `PlcException` - If read fails

> Notes — **ASCII build**
On the ASCII build, `readRegisters32()` is implemented as a loop of `readUInt32()` calls (one frame per element) because the FATEK ASCII element counter (`NUM`) is per-type. On the **binary build**, a single frame with `NUM = count * 2` is used. Results are identical.

#### Alignment
- `DWX`, `DWY`, `DWM` require aligned addresses. See Alignment Rule.

### Example
```cpp
auto values = client.readRegisters32(MPlc::ExtendedDeviceType::DD, 100, 4);
for (int i = 0; i < 4; i++) {
    std::cout << "DD" << (100 + i) << " = " << values[i] 
              << " (0x" << std::hex << values[i] << std::dec << ")" << std::endl;
}
```

### Related Functions
- [`writeRegisters32()`](#writeregisters32) - Batch write 32-bit
- [`readRegistersEx()`](#readregistersex) - Batch read 16-bit
- [`readUInt32()`](#readuint32) — Single 32-bit read

---

### `writeRegisters32()`
```cpp
void MPlc::Client::writeRegisters32(ExtendedDeviceType type,
                                     uint16_t startAddress,
                                     const std::vector<uint32_t>& values);
void MPlc::Client::writeRegisters32(uint32_t deviceType,
                                     uint16_t startAddress,
                                     uint16_t count,
                                     const uint32_t* values);
```

### Purpose
- Batch writes multiple 32-bit values to any 32-bit device type.

### Parameters (overload 1 — typed, vector)
| Parameter    | Type                          | Description             |
|--------------|-------------------------------|-------------------------|
| type         | ExtendedDeviceType            | Device type             |
| startAddress | uint16_t                      | Starting address        |
| values       | const std::vector<uint32_t>&  | Values to write (1-32)  |

### Parameters (overload 2 — raw)
|Parameter	       | Type	        |Description|
|-----------------|----------------|-----------------------|
|`deviceType`	      |  `uint32_t`	    |Device type code|
|`startAddress`	    |`uint16_t`	    |Starting address|
|`count`	           | `uint16_t`	    |Number of values (1-32)|
|`values`	          |  `const uint32_t*`	|Values to write|

### Throws
- `PlcException` - If write fails

> **Notes — ASCII build**
Same as `readRegisters32()` — the ASCII build loops one frame per element. Binary build uses a single frame with `NUM = count * 2`.

### Example
```cpp
std::vector<uint32_t> values = {0x11111111, 0x22222222, 0x33333333};
client.writeRegisters32(MPlc::ExtendedDeviceType::DD, 200, values);
std::cout << "DD200-DD202 written" << std::endl;
```

### Related Functions
- [`readRegisters32()`](#readregisters32) - Batch read 32-bit
- [`writeRegistersEx()`](#writeregistersex) - Batch write 16-bit
- [writeUInt32()`](#writeuint32) — Single 32-bit write

---

## Discrete Operations
### `readDiscrete()`
```cpp
bool MPlc::Client::readDiscrete(uint8_t deviceType, uint16_t address){
    m_impl->checkConnected();
    uint8_t value;
    int result = plc_client_read_discrete_single(m_impl->client, deviceType, address, &value);
    m_impl->checkResult(result, "Read discrete");
    return value != 0;
}
```

### Purpose
- Reads a single discrete (bit) value from any bit device type.

### Parameters
| Parameter   | Type       | Description        |
|-------------|------------|--------------------|
| deviceType  | uint8_t    | Device type code   |
| address     | uint16_t   | Device address     |

### Return Value
- `true` - ON
- `false` - OFF

### Throws
- `PlcException` - If read fails

### Example
```cpp
bool x0 = client.readDiscrete(0x58, 0);   // Read X0
bool y10 = client.readDiscrete(0x59, 10); // Read Y10
bool m100 = client.readDiscrete(0x4D, 100); // Read M100

std::cout << "X0 = " << (x0 ? "ON" : "OFF") << std::endl;
```

### Related Functions
- [`writeDiscrete()`](#writediscrete) - Write bit
- [`readBit()`](#readbit) - Typed read bit

---

### `writeDiscrete()`
```cpp
void MPlc::Client::writeDiscrete(uint8_t deviceType, uint16_t address, bool value){
    m_impl->checkConnected();
    uint8_t val = value ? 1 : 0;
    int result = plc_client_write_discrete_single(m_impl->client, deviceType, address, val);
    m_impl->checkResult(result, "Write discrete");
}
```

### Purpose
- Writes a single discrete (bit) value to any writable bit device type.

### Parameters
| Parameter   | Type       | Description                  |
|-------------|------------|------------------------------|
| deviceType  | uint8_t    | Device type code             |
| address     | uint16_t   | Device address               |
| value       | bool       | true=ON, false=OFF           |

### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeDiscrete(0x59, 10, true);   // Y10 = ON
client.writeDiscrete(0x4D, 100, false); // M100 = OFF
```

### Related Functions
- [`readDiscrete()`](#readdiscrete) - Read bit
- [`writeBit()`](#writebit) - Typed write bit

---

## PLC Control
### `getSystemStatus()`
```cpp
SystemStatus MPlc::Client::getSystemStatus(){
    m_impl->checkConnected();
    
    PlcSystemStatus cStatus;
    int result = plc_client_get_system_status(m_impl->client, &cStatus);
    m_impl->checkResult(result, "Get system status");

}
```

### Purpose
Reads the PLC system status.

### Parameters
None.

### Return Value
- `SystemStatus` - Structure containing all status fields

### Throws
- `PlcException` - If read fails

### Example
```cpp
auto status = client.getSystemStatus();

std::cout << "PLC Status:" << std::endl;
std::cout << "  RUN: " << (status.isRunning ? "RUNNING" : "STOPPED") << std::endl;
std::cout << "  Battery: " << (status.batteryLow ? "LOW" : "OK") << std::endl;
std::cout << "  SD Card: " << (status.memoryCardPresent ? "Present" : "None") << std::endl;
std::cout << "  WDT: " << (status.watchdogTimeout ? "TIMEOUT" : "OK") << std::endl;

// Or use toString()
std::cout << status.toString() << std::endl;
```

### Related Functions
- [`setRunStop()`](#setrunstop) - Control RUN/STOP

---

### `setRunStop()`
```cpp
void MPlc::Client::setRunStop(bool run){
    m_impl->checkConnected();
    int result = plc_client_set_run_stop(m_impl->client, run ? 1 : 0);
    m_impl->checkResult(result, "Set RUN/STOP");
}
```

### Purpose
- Controls PLC execution state (RUN or STOP).

### Parameters
| Parameter | Type | Description            |
|-----------|------|------------------------|
| run       | bool | true=RUN, false=STOP   |

### Throws
- `PlcException` - If command fails

### ⚠️ Warning
- Use this function with caution! Stopping a PLC will halt program execution.

### Example
```cpp
// Stop PLC
client.setRunStop(false);
std::cout << "PLC STOPPED" << std::endl;

// Run PLC
client.setRunStop(true);
std::cout << "PLC RUNNING" << std::endl;
```

### Related Functions
- [`getSystemStatus()`](#getsystemstatus) - Read current state

----

### `controlDiscrete()`
```cpp
void MPlc::Client::controlDiscrete(uint8_t deviceType, uint16_t address, uint8_t action){
    m_impl->checkConnected();
    int result = plc_client_control_discrete(m_impl->client, deviceType, address, action);
    m_impl->checkResult(result, "Control discrete");
}
```

### Purpose
- Performs single discrete control operations (ENABLE, DISABLE, SET, RESET).

### Parameters
| Parameter   | Type     | Description                          |
|-------------|----------|--------------------------------------|
| deviceType  | uint8_t  | Device type code                     |
| address     | uint16_t | Device address                       |
| action      | uint8_t  | Control action (1-4)                 |

### Throws
- `PlcException` - If command fails

### Example
```cpp
// Enable Y10 (Force ON)
client.controlDiscrete(0x59, 10, static_cast<uint8_t>(MPlc::DiscreteAction::Enable));

// Disable Y10 (Force OFF)
client.controlDiscrete(0x59, 10, static_cast<uint8_t>(MPlc::DiscreteAction::Disable));
```

### Related Functions
- [`readEnableStatus()`](#readenablestatus) - Read enable status
- [`writeDiscrete()`](#writediscrete) - Write bit

----

### `readEnableStatus()`
```cpp
std::vector<bool> MPlc::Client::readEnableStatus(uint8_t deviceType, 
                                                   uint16_t startAddress, 
                                                   uint16_t count){
    
    m_impl->checkConnected();
    std::vector<uint8_t> enabled(count);
    int result = plc_client_read_enable_status(m_impl->client, deviceType, startAddress, count, enabled.data());
    m_impl->checkResult(result, "Read enable status");
    
    std::vector<bool> results(count);
    for (size_t i = 0; i < count; i++) {
        results[i] = enabled[i] != 0;
    }
    return results;
}
```

### Purpose
- Reads the `ENABLE/DISABLE` status of discrete points.

### Parameters
| Parameter    | Type     | Description                          |
|--------------|----------|--------------------------------------|
| deviceType   | uint8_t  | Device type code                     |
| startAddress | uint16_t | Starting address                     |
| count        | uint16_t | Number of points (1-256)             |

### Return Value
- `std::vector<bool>` - Enable status (true=ENABLED, false=DISABLED)

### Throws
- `PlcException` - If read fails

### Example
```cpp
auto enabled = client.readEnableStatus(0x59, 0, 8);  // Y0-Y7
for (int i = 0; i < 8; i++) {
    std::cout << "Y" << i << ": " 
              << (enabled[i] ? "ENABLED" : "DISABLED") << std::endl;
}
```

### Related Functions
- [`controlDiscrete()`](#controldiscrete) - Control enable/disable

---

## Typed Operations
### `readBit()`
```cpp
bool MPlc::Client::readBit(ExtendedDeviceType type, uint16_t address){
    return readDiscrete(static_cast<uint8_t>(type), address);
}
```

### Purpose
- Reads a bit value from any bit device type using ExtendedDeviceType.

### Parameters
| Parameter   | Type               | Description    |
|-------------|--------------------|----------------|
| `type`      | `ExtendedDeviceType` | Device type   |
| `address`   | `uint16_t`         | Device address |

### Return Value
- `true` - ON
- `false` - OFF

### Throws
- `PlcException` - If read fails

### Example
```cpp
bool x0 = client.readBit(MPlc::ExtendedDeviceType::X, 0);
bool y10 = client.readBit(MPlc::ExtendedDeviceType::Y, 10);
bool m100 = client.readBit(MPlc::ExtendedDeviceType::M, 100);
```

### Related Functions
- [`writeBit()`](#writebit) - Write bit

---

### `writeBit()`
```cpp
void MPlc::Client::writeBit(ExtendedDeviceType type, uint16_t address, bool value){
    writeDiscrete(static_cast<uint8_t>(type), address, value);
}
```

### Purpose
- Writes a bit value to any writable bit device type using ExtendedDeviceType.

### Parameters
| Parameter   | Type               | Description             |
|-------------|--------------------|-------------------------|
| `type`      | `ExtendedDeviceType` | Device type           |
| `address`   | `uint16_t`         | Device address          |
| `value`     | `bool`             | true=ON, false=OFF      |


### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeBit(MPlc::ExtendedDeviceType::Y, 10, true);   // Y10 = ON
client.writeBit(MPlc::ExtendedDeviceType::M, 100, false); // M100 = OFF
```

### Related Functions
- [`readBit()`](#readbit) - Read bit

---
### `readUInt16()`
```cpp
uint16_t MPlc::Client::readUInt16(ExtendedDeviceType type, uint16_t address){
    m_impl->checkConnected();
    uint16_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_ex(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read UInt16");
    return value;
}
```

### Purpose
- Reads a 16-bit unsigned value from any 16-bit device type.

### Parameters
| Parameter   | Type               | Description    |
|-------------|--------------------|----------------|
| `type`      | `ExtendedDeviceType` | Device type   |
| `address`   | `uint16_t`         | Device address |

### Return Value
- `uint16_t` - Read value

### Throws
- `PlcException` - If read fails

### Example
```cpp
uint16_t d100 = client.readUInt16(MPlc::ExtendedDeviceType::D, 100);
uint16_t ws100 = client.readUInt16(MPlc::ExtendedDeviceType::WS, 100);
uint16_t rt50 = client.readUInt16(MPlc::ExtendedDeviceType::RT, 50);
```

### Related Functions
- [`writeUInt16()`](#writeuint16) - Write 16-bit
- [`readWordDevice()`](#readworddevice) - Word device read

---

### `writeUInt16()`
```cpp
void MPlc::Client::writeUInt16(ExtendedDeviceType type, uint16_t address, uint16_t value){
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_ex(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write UInt16");
}
```

### Purpose
- Writes a 16-bit unsigned value to any writable 16-bit device type.

### Parameters
| Parameter   | Type               | Description        |
|-------------|--------------------|--------------------|
| `type`      | `ExtendedDeviceType` | Device type      |
| `address`   | `uint16_t`         | Device address     |
| `value`     | `uint16_t`         | Value to write     |

### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeUInt16(MPlc::ExtendedDeviceType::D, 200, 12345);
client.writeUInt16(MPlc::ExtendedDeviceType::WS, 200, 5678);
client.writeUInt16(MPlc::ExtendedDeviceType::RT, 50, 1234);
```

### Related Functions
- [`readUInt16()`](#readuint16) - Read 16-bit

---

### `readUInt32()`
```cpp
uint32_t MPlc::Client::readUInt32(ExtendedDeviceType type, uint16_t address){
    m_impl->checkConnected();
    uint32_t value;
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_read_register_32(m_impl->client, deviceTypeVal, address, &value);
    m_impl->checkResult(result, "Read UInt32");
    return value;
}
```

### Purpose
- Reads a 32-bit unsigned value from any 32-bit device type.

### Parameters
| Parameter   | Type               | Description    |
|-------------|--------------------|----------------|
| `type`      | `ExtendedDeviceType` | Device type   |
| `address`   | `uint16_t`         | Device address |

### Return Value
- `uint32_t` - Read value

### Throws
- `PlcException` - If read fails

### Behaviour note — ASCII wire semantics
- On the **ASCII build**, `readUInt32()` → `plc_client_read_register_32()` uses `CMD 46H` with `NUM=01` on the literal `DDn/DRn/DFn` address (one 32-bit element = 8 hex chars). The binary build uses NUM=02 on the same address (two 16-bit word reads, combined high-word-first). Both produce identical results — the difference is transparent to the caller.


### Example
```cpp
uint32_t dd100 = client.readUInt32(MPlc::ExtendedDeviceType::DD, 100);
uint32_t dr200 = client.readUInt32(MPlc::ExtendedDeviceType::DR, 200);
```

### Related Functions
- [`writeUInt32()`](#writeuint32) - Write 32-bit
- [`readFloat()`](#readfloat) - Read as float

---

### `writeUInt32()`
```cpp
void MPlc::Client::writeUInt32(ExtendedDeviceType type, uint16_t address, uint32_t value){
    m_impl->checkConnected();
    uint32_t deviceTypeVal = static_cast<uint32_t>(type);
    int result = plc_client_write_register_32(m_impl->client, deviceTypeVal, address, value);
    m_impl->checkResult(result, "Write UInt32");
}
```

### Purpose
- Writes a 32-bit unsigned value to any writable 32-bit device type.

### Parameters
| Parameter   | Type               | Description        |
|-------------|--------------------|--------------------|
| `type`      | `ExtendedDeviceType` | Device type      |
| `address`   | `uint16_t`         | Device address     |
| `value`     | `uint32_t`         | Value to write     |

### Throws
- `PlcException` - If write fails

### Behaviour note — ASCII wire semantics
- On the ASCII build, writes use `CMD 47H` with `NUM=01` + literal address + 8 hex chars. On the binary build, NUM=02 + address + 4 bytes. Both are handled internally — callers pass (`type, address, uint32_t`) identically.

### Example
```cpp
client.writeUInt32(MPlc::ExtendedDeviceType::DD, 300, 0x12345678);
client.writeUInt32(MPlc::ExtendedDeviceType::DR, 400, 0xAABBCCDD);
```

### Related Functions
- [`readUInt32()`](#readuint32) - Read 32-bit
- [`writeFloat()`](#writefloat) - Write as float

---

### `readFloat()`
```cpp
float MPlc::Client::readFloat(ExtendedDeviceType type, uint16_t address){
    uint32_t intValue = readUInt32(type, address);
    float result;
    memcpy(&result, &intValue, sizeof(float));
    return result;
}
```

### Purpose
- Reads an IEEE 754 float value from any 32-bit device type.

### Parameters
| Parameter   | Type               | Description    |
|-------------|--------------------|----------------|
| `type`      | `ExtendedDeviceType` | Device type   |
| `address`   | `uint16_t`         | Device address |

### Return Value
- `float` - Read float value

### Throws
- `PlcException` - If read fails

### Behaviour note — ASCII wire semantics
- Inherits the same wire behaviour as `readUInt32()` — internal ASCII `NUM=01` on the literal `DDn/DRn` address; binary `NUM=02`. Transparent to the caller.

### Example
```cpp
// Most common use case: Read DR as float
float pressure = client.readFloat(MPlc::ExtendedDeviceType::DR, 100);
float temperature = client.readFloat(MPlc::ExtendedDeviceType::DD, 200);
```

### Related Functions
- [`writeFloat()`](#writefloat) - Write float
- [`readUInt32()`](#readuint32) - Read raw 32-bit

---

### `writeFloat()`
```cpp
void MPlc::Client::writeFloat(ExtendedDeviceType type, uint16_t address, float value){
    uint32_t intValue;
    memcpy(&intValue, &value, sizeof(float));
    writeUInt32(type, address, intValue);
}
```

### Purpose
- Writes an IEEE 754 float value to any writable 32-bit device type.

### Parameters
| Parameter   | Type               | Description        |
|-------------|--------------------|--------------------|
| `type`      | `ExtendedDeviceType` | Device type      |
| `address`   | `uint16_t`         | Device address     |
| `value`     | `float`            | Float value to write |

### Throws
- `PlcException` - If write fails

### Behaviour note — ASCII wire semantics
- Inherits the same wire behaviour as `writeUInt32()` — internal ASCII `NUM=01` + 8 hex chars on the literal address; binary `NUM=02` + 4 bytes. Transparent to the caller.

### Example
```cpp
// Write float to DR
client.writeFloat(MPlc::ExtendedDeviceType::DR, 200, 123.456f);
client.writeFloat(MPlc::ExtendedDeviceType::DD, 300, 3.14159f);
```

### Related Functions
- [`readFloat()`](#readfloat) - Read float
- [`writeUInt32()`](#writeuint32) - Write raw 32-bit

---

## Type-Safe Operations
### `readTyped()`
```cpp
PlcValue MPlc::Client::readTyped(const std::string& address){
    auto parsed = parseAddress(address);
    
    if (isBitDevice(parsed.type)) {
        return PlcValue(readBit(parsed.type, parsed.address));
    }
    
    if (parsed.is32Bit || is32BitDevice(parsed.type)) {
        return PlcValue(readFloat(parsed.type, parsed.address));
    }
    
    return PlcValue(readUInt16(parsed.type, parsed.address));
}
```

### Purpose
- Reads a value from any device type and returns it as a type-safe PlcValue union.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |


### Return Value
- `PlcValue` - Type-safe value union

### Throws
- `PlcException` - If read fails

> Notes
- The wrapper's `parseAddress()` supports all 28 device types, including the previously-missing `RT` and `RC`.

- Address parsing uses longest-prefix-first — `"DWX0000"` is correctly parsed as `DWX (not as D + WX0000)`.

### Example
```cpp
auto value = client.readTyped("D100");
if (value.isWord()) {
    std::cout << "D100 = " << value.asWord() << std::endl;
}

auto floatValue = client.readTyped("DR100");
if (floatValue.isFloat()) {
    std::cout << "DR100 = " << floatValue.asFloat() << std::endl;
}
```

### Related Functions
- [`writeTyped()`](#writetyped) - Write PlcValue

---

### `writeTyped()`
```cpp
void MPlc::Client::writeTyped(const std::string& address, const PlcValue& value){
    auto parsed = parseAddress(address);
    
    if (value.isBit()) {
        writeBit(parsed.type, parsed.address, value.asBit());
    } else if (value.isWord()) {
        writeUInt16(parsed.type, parsed.address, value.asWord());
    } else if (value.isInt()) {
        writeInt16(parsed.type, parsed.address, value.asInt());
    } else if (value.isDWord()) {
        writeUInt32(parsed.type, parsed.address, value.asDWord());
    } else if (value.isDInt()) {
        writeInt32(parsed.type, parsed.address, value.asDInt());
    } else if (value.isFloat()) {
        writeFloat(parsed.type, parsed.address, value.asFloat());
    }
}

```

### Purpose
- Writes a type-safe PlcValue to any device type.

### Parameters
| Parameter   | Type                  | Description                |
|-------------|-----------------------|----------------------------|
| `address`   | `const std::string&`  | String address             |
| `value`     | `const PlcValue&`     | Type-safe value to write   |


### Throws
- `PlcException` - If write fails

### Example
```cpp
// Write WORD to D100
PlcValue wordVal(12345);
client.writeTyped("D100", wordVal);

// Write FLOAT to DR200
PlcValue floatVal(123.456f);
client.writeTyped("DR200", floatVal);

// Write BIT to Y10
PlcValue bitVal(true);
client.writeTyped("Y10", bitVal);
```

### Related Functions
- [`readTyped()`](#readtyped) - Read PlcValue

---

## String Address Operations
### `read()`
```cpp
uint32_t MPlc::Client::read(const std::string& address){
    m_impl->checkConnected();
    uint32_t value;
    int result = plc_client_read_string(m_impl->client, address.c_str(), &value);
    m_impl->checkResult(result, "Read " + address);
    return value;
}
```

### Purpose
- Reads a value from any device type using a string address.

| Parameter   | Type                  | Description                  |
|-------------|-----------------------|------------------------------|
| `address`   | `const std::string&`  | String address (e.g., "D100")|

### Return Value
- `uint32_t` - Read value

### Throws
- `PlcException` - If read fails

> Notes
- The string address accepts all 28 device types — `"D100"`, `"DD200"`, `"DWX0000"`, `"WS96"`, `"RT50"`, etc.
- `read()` dispatches to the correct underlying 16-bit or 32-bit primitive based on the parsed device type — you do not need to know which one to call.

### Alignment
- `WX`, `WY`, `WM`, `DWX`, `DWY`, `DWM` require aligned addresses. See [Alignment Rule](#alignment-rule).

### Example
```cpp
uint32_t d100 = client.read("D100");
uint32_t ws100 = client.read("WS100");
uint32_t dd100 = client.read("DD100");
uint32_t rt50 = client.read("RT50");
```

### Related Functions
- [`write()`](#write) - Write via string address
- [`readMultiple()`](#readmultiple) - Batch read

---

### `write()`
```cpp
void MPlc::Client::write(const std::string& address, uint32_t value){
    m_impl->checkConnected();
    int result = plc_client_write_string(m_impl->client, address.c_str(), value);
    m_impl->checkResult(result, "Write " + address);
}
```

### Purpose
- Writes a value to any device type using a string address.

### Parameters
| Parameter   | Type                  | Description                  |
|-------------|-----------------------|------------------------------|
| `address`   | `const std::string&`  | String address (e.g., "D100")|
| `value`     | `uint32_t`            | Value to write               |

### Throws
- `PlcException` - If write fails, if the address string cannot be parsed, or if a bit device receives a value > 1

> Notes
- For bit devices (`X`, `Y`, `M`, `S`, `T`, `C`), the value must be `0` or `1` — any other value throws.

- For 16-bit devices, values `0..0xFFFF` are accepted; larger values throw.

- For 32-bit devices, the full `uint32_t` range is accepted.

#### Alignment
`WY`, `WM`, `DWY`, `DWM` require aligned addresses. See Alignment Rule.

### Example
```cpp
client.write("D100", 12345);
client.write("WS100", 5678);
client.write("DD100", 0x12345678);
```

### Related Functions
- [`read()`](#read) - Read via string address
- [`writeMultiple()`](#writemultiple) - Batch write

---

### `readMultiple()`
```cpp
std::vector<uint32_t> MPlc::Client::readMultiple(const std::vector<std::string>& addresses){
    m_impl->checkConnected();
    
    std::vector<const char*> addrPtrs;
    for (const auto& addr : addresses) {
        addrPtrs.push_back(addr.c_str());
    }
}
```

### Purpose
- Batch reads multiple values from different device types using string addresses.

### Parameters
| Parameter   | Type                                | Description                  |
|-------------|-------------------------------------|------------------------------|
| `addresses` | `const std::vector<std::string>&`   | Array of string addresses    |

### Return Value
std::vector<uint32_t> - Array of read values

### Throws
- `PlcException` - If read fails

### Example
```cpp
std::vector<std::string> addresses = {"D100", "D200", "WS100", "DD100"};
auto values = client.readMultiple(addresses);

for (size_t i = 0; i < addresses.size(); i++) {
    std::cout << addresses[i] << " = " << values[i] << std::endl;
}
```

## Related Functions
- [`writeMultiple()`](#writemultiple) - Batch write
- [`read()`](#read) - Single read

---
### `writeMultiple()`
```cpp
void MPlc::Client::writeMultiple(const std::vector<std::string>& addresses, 
                                  const std::vector<uint32_t>& values)
{
    if (addresses.size() != values.size()) {
        throw PlcException("Address and value count mismatch");
    }
    
    m_impl->checkConnected();

}
```

### Purpose
- Batch writes multiple values to different device types using string addresses.

### Parameters
| Parameter   | Type                                | Description                  |
|-------------|-------------------------------------|------------------------------|
| `addresses` | `const std::vector<std::string>&`   | Array of string addresses    |
| `values`    | `const std::vector<uint32_t>&`      | Array of values to write     |

### Throws
- `PlcException` - If write fails or address/value count mismatch

### Example
```cpp
std::vector<std::string> addresses = {"D300", "D301", "D302"};
std::vector<uint32_t> values = {111, 222, 333};

client.writeMultiple(addresses, values);
std::cout << "All values written!" << std::endl;

```

### Related Functions
- [`readMultiple()`](#readmultiple) - Batch read
- [`write()`](#write) - Single write

---


## Convenience String Methods
### `readUInt16()_str`
```cpp
uint16_t MPlc::Client::readUInt16(const std::string& address){
    return static_cast<uint16_t>(read(address));
}
```

### Purpose
- Reads a 16-bit unsigned value from any device type using a string address.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |

### Return Value
- `uint16_t` - Read value

### Throws
- `PlcException` - If read fails

### Example
```cpp
uint16_t d100 = client.readUInt16("D100");
uint16_t ws100 = client.readUInt16("WS100");
```

### Related Functions
- [`writeUInt16()_str`](#writeuint16_str) - Write 16-bit via string

---
### `writeUInt16()_str`
```cpp
void MPlc::Client::writeUInt16(const std::string& address, uint16_t value){
    write(address, value);
}
```

### Purpose
- Writes a 16-bit unsigned value to any device type using a string address.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |
| `value`     | `uint16_t`            | Value to write     |

### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeUInt16("D200", 12345);
client.writeUInt16("WS200", 5678);
```

### Related Functions
- [`readUInt16()_str`](#readuint16_str) - Read 16-bit via string

---

### `readUInt32()_str`
```cpp
uint32_t MPlc::Client::readUInt32(const std::string& address){
    return read(address);
}
```

### Purpose
- Reads a 32-bit unsigned value from any device type using a string address.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |

### Return Value
- `uint32_t` - Read value

### Throws
- `PlcException` - If read fails

### Behaviour note — ASCII wire semantics
- Under the hood this calls `plc_client_read_string()`, which for 32-bit devices uses the ASCII `NUM=01` protocol path described in readUInt32().

### Example
```cpp
uint32_t dd100 = client.readUInt32("DD100");
uint32_t dr200 = client.readUInt32("DR200");
```

### Related Functions
- [`writeUInt32()_str`](#writeuint32_str) - Write 32-bit via string

---

### `writeUInt32()_str`
```cpp
void MPlc::Client::writeUInt32(const std::string& address, uint32_t value){
    write(address, value);
}
```

### Purpose
- Writes a 32-bit unsigned value to any device type using a string address.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |
| `value`     | `uint32_t`            | Value to write     |

### Throws
- `PlcException` - If write fails

### Behaviour note — ASCII wire semantics
- Same as `readUInt32()_str` — inherits the ASCII `NUM=01` behaviour.

### Example
```cpp
client.writeUInt32("DD300", 0x12345678);
client.writeUInt32("DR400", 0xAABBCCDD);
```

### Related Functions
- [`readUInt32()_str`](#readuint32_str) - Read 32-bit via string

---

### `readFloat()_str`
```cpp
float MPlc::Client::readFloat(const std::string& address){
    m_impl->checkConnected();
    float value;
    int result = plc_client_read_typed(m_impl->client, address.c_str(), DATA_TYPE_FLOAT, &value);
    m_impl->checkResult(result, "Read float from " + address);
    return value;
}
```

### Purpose
- Reads an IEEE 754 float value from any 32-bit device type using a string address.

### Parameters
| Parameter   | Type                  | Description                  |
|-------------|-----------------------|------------------------------|
| `address`   | `const std::string&`  | String address (e.g., "DR100")|

### Return Value
- `float` - Read float value

### Throws
- `PlcException` - If read fails

### Example
```cpp
// Most common use case - DR as float
float pressure = client.readFloat("DR100");
float temperature = client.readFloat("DD200");

std::cout << "Pressure = " << pressure << " kPa" << std::endl;
```

### Related Functions
- [`writeFloat()_str`](#writefloat_str) - Write float via string
- [`readUInt32()`](#readuint32) - Read raw 32-bit

---

### `writeFloat()_str`
```cpp
void MPlc::Client::writeFloat(const std::string& address, float value){
    m_impl->checkConnected();
    int result = plc_client_write_typed(m_impl->client, address.c_str(), DATA_TYPE_FLOAT, &value);
    m_impl->checkResult(result, "Write float to " + address);
}
```

### Purpose
- Writes an IEEE 754 float value to any writable 32-bit device type using a string address.

### Parameters
| Parameter   | Type                  | Description        |
|-------------|-----------------------|--------------------|
| `address`   | `const std::string&`  | String address     |
| `value`     | `float`               | Float value to write |

### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeFloat("DR200", 123.456f);
client.writeFloat("DD300", 3.14159f);
client.writeFloat("DF400", -987.654f);
```

### Related Functions
- [`readFloat()_str`](#readfloat_str) - Read float via string
- [`writeUInt32()`](#writeuint32) - Write raw 32-bit

---

### `readBit()_str`
```cpp
bool MPlc::Client::readBit(const std::string& address){
    m_impl->checkConnected();
    uint8_t value;
    int result = plc_client_read_typed(m_impl->client, address.c_str(), DATA_TYPE_BIT, &value);
    m_impl->checkResult(result, "Read bit from " + address);
    return value != 0;
}
```

### Purpose
- Reads a bit value from any bit device type using a string address.

### Parameters
| Parameter   | Type                  | Description                        |
|-------------|-----------------------|------------------------------------|
| `address`   | `const std::string&`  | String address (e.g., "X0", "Y10") |

### Return Value
- `true` - ON
- `false` - OFF

### Throws
- `PlcException` - If read fails

### Example
```cpp
bool x0 = client.readBit("X0");
bool y10 = client.readBit("Y10");
bool m100 = client.readBit("M100");

std::cout << "X0 = " << (x0 ? "ON" : "OFF") << std::endl;
```

### Related Functions
- [`writeBit()_str`](#writebit_str) - Write bit via string

---
### `writeBit()_str`
```cpp
void MPlc::Client::writeBit(const std::string& address, bool value){
    m_impl->checkConnected();
    uint8_t val = value ? 1 : 0;
    int result = plc_client_write_typed(m_impl->client, address.c_str(), DATA_TYPE_BIT, &val);
    m_impl->checkResult(result, "Write bit to " + address);
}
```

### Purpose
- Writes a bit value to any writable bit device type using a string address.

### Parameters
| Parameter   | Type                  | Description             |
|-------------|-----------------------|-------------------------|
| `address`   | `const std::string&`  | String address          |
| `value`     | `bool`                | true=ON, false=OFF      |

### Throws
- `PlcException` - If write fails

### Example
```cpp
client.writeBit("Y10", true);   // Y10 = ON
client.writeBit("M100", false); // M100 = OFF
```

### Related Functions
- [`readBit()_str`](#readbit_str) - Read bit via string

---

## Subscriptions
### `subscribeRegister()`
```cpp
SubscriptionHandle MPlc::Client::subscribeRegister(uint16_t address, 
                                                    DataChangeCallback callback, 
                                                    int intervalMs = 1000)
{
    return subscribeRegisterEx(0x44, address, callback, intervalMs);
}
```

### Purpose
- Subscribes to a `D` register for change notifications. A background thread polls the register at the specified interval.

### Parameters
| Parameter   | Type                  | Description                          |
|-------------|-----------------------|--------------------------------------|
| `address`   | `uint16_t`            | D register address                   |
| `callback`  | `DataChangeCallback`  | Callback function                    |
| `intervalMs`| `int`                 | Polling interval in milliseconds     |

### Return Value
- `SubscriptionHandle` - Handle for unsubscribe

### Throws
- `PlcException` - If subscription fails

### Example
```cpp
auto handle = client.subscribeRegister(100, 
    [](const std::string& addr, uint32_t value) {
        std::cout << addr << " changed to: " << value << std::endl;
    }, 500);
```

### Related Functions
- [`subscribeRegisterEx()`](#subscriberegisterex) - Subscribe to any device
- [`subscribeDiscrete()`](#subscribediscrete) - Subscribe to bit
- [`unsubscribe()`](#unsubscribe) - Unsubscribe

---
### `subscribeRegisterEx()`
```cpp
SubscriptionHandle MPlc::Client::subscribeRegisterEx(uint32_t deviceType, 
                                                      uint16_t address, 
                                                      DataChangeCallback callback, 
                                                      int intervalMs = 1000)
{
    m_impl->checkConnected();
    
    auto sub = std::make_unique<Impl::Subscription>();
    SubscriptionHandle handle = m_impl->nextHandle++;

}
```

### Purpose
- Subscribes to any 16-bit device type for change notifications.

### Parameters
| Parameter   | Type                  | Description                          |
|-------------|-----------------------|--------------------------------------|
| `deviceType`| `uint32_t`            | Device type code                     |
| `address`   | `uint16_t`            | Device address                       |
| `callback`  | `DataChangeCallback`  | Callback function                    |
| `intervalMs`| `int`                 | Polling interval in milliseconds     |


### Return Value
- `SubscriptionHandle` - Handle for unsubscribe

### Throws
- `PlcException` - If subscription fails

> Notes
- The subscription thread uses `plc_client_read_register_ex()` internally — same protocol dispatch as a normal read.

- The initial value is read at subscription time so the callback does not fire with 0 on the first change of a nonzero register.

### Example
```cpp
// Subscribe to WS100
auto handle = client.subscribeRegisterEx(0x5753, 100,
    [](const std::string& addr, uint32_t value) {
        std::cout << addr << " = " << value << std::endl;
    }, 500);

// Subscribe to RT50
auto handle2 = client.subscribeRegisterEx(0x5254, 50, callback, 500);
```

### Related Functions
- [`subscribeRegister()`](#subscriberegister) - Subscribe to D register
- [`subscribeDiscrete()`](#subscribediscrete) - Subscribe to bit

---
### `subscribeDiscrete()`
```cpp
SubscriptionHandle MPlc::Client::subscribeDiscrete(uint8_t deviceType, 
                                                    uint16_t address, 
                                                    DataChangeCallback callback, 
                                                    int intervalMs = 1000)
{
    m_impl->checkConnected();
    
    auto sub = std::make_unique<Impl::Subscription>();
    SubscriptionHandle handle = m_impl->nextHandle++;
}
```

### Purpose
- Subscribes to a bit device for change notifications.

### Parameters
| Parameter   | Type                  | Description                          |
|-------------|-----------------------|--------------------------------------|
| `deviceType`| `uint8_t`             | Device type code                     |
| `address`   | `uint16_t`            | Device address                       |
| `callback`  | `DataChangeCallback`  | Callback function                    |
| `intervalMs`| `int`                 | Polling interval in milliseconds     |


### Return Value
- `SubscriptionHandle` - Handle for unsubscribe

### Throws
- `PlcException` - If subscription fails

### Example
```cpp
// Subscribe to Y10
auto handle = client.subscribeDiscrete(0x59, 10,
    [](const std::string& addr, uint32_t value) {
        std::cout << addr << " changed to: " 
                  << (value ? "ON" : "OFF") << std::endl;
    }, 250);

// Subscribe to M100
auto handle2 = client.subscribeDiscrete(0x4D, 100, callback, 250);
```

### Related Functions
- [`subscribeRegister()`](#subscriberegister) - Subscribe to register
- [`unsubscribe()`](#unsubscribe) - Unsubscribe

---

### `unsubscribe()`
```cpp
void MPlc::Client::unsubscribe(SubscriptionHandle handle){
    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    auto it = m_impl->subscriptions.find(handle);
    if (it != m_impl->subscriptions.end()) {
        it->second->active = false;
        if (it->second->thread && it->second->thread->joinable()) {
            it->second->thread->join();
        }
        m_impl->subscriptions.erase(it);
    }
}
```

### Purpose
- Unsubscribes from a subscription, stopping the polling thread.

### Parameters
| Parameter | Type                  | Description                  |
|-----------|-----------------------|------------------------------|
| `handle`  | `SubscriptionHandle`  | Handle from subscription     |


### Example
```cpp
auto handle = client.subscribeRegister(100, callback, 500);
// ... later ...
client.unsubscribe(handle);
```

### Related Functions
- [`unsubscribeAll()`](#unsubscribeall) - Unsubscribe from all

---
### `unsubscribeAll()`
```cpp
void MPlc::Client::unsubscribeAll(){
    std::lock_guard<std::mutex> lock(m_impl->subscriptionsMutex);
    for (auto& pair : m_impl->subscriptions) {
        pair.second->active = false;
        if (pair.second->thread && pair.second->thread->joinable()) {
            pair.second->thread->join();
        }
    }
    m_impl->subscriptions.clear();
}
```

### Purpose
- Unsubscribes from all active subscriptions.

### Parameters
- None.

### Example
```cpp
client.unsubscribeAll();  // Clean up all subscriptions

```

### Related Functions
- [`unsubscribe()`](#unsubscribe) - Unsubscribe single

---

## Callbacks
### `setConnectionCallback()`
```cpp
void MPlc::Client::setConnectionCallback(ConnectionStatusCallback callback){
    m_impl->connectionCallback = callback;
}
```

### Purpose
- Sets a callback for connection status changes.

### Parameters
| Parameter  | Type                        | Description           |
|------------|-----------------------------|-----------------------|
| `callback` | `ConnectionStatusCallback`  | Callback function     |


### Example
```cpp
client.setConnectionCallback([](bool connected, const std::string& msg) {
    std::cout << "[Connection] " << (connected ? "Connected" : "Disconnected") 
              << ": " << msg << std::endl;
});
```

### Related Functions
- [`setErrorCallback()`](#seterrorcallback) - Set error callback

---

### `setErrorCallback()`
```cpp
void MPlc::Client::setErrorCallback(ErrorCallback callback){
     m_impl->errorCallback = callback;
}
```

### Purpose
- Sets a callback for error events.

### Parameters
| Parameter  | Type             | Description           |
|------------|------------------|-----------------------|
| `callback` | `ErrorCallback`  | Callback function     |


### Example
```cpp
client.setErrorCallback([](int errorCode, const std::string& msg) {
    std::cout << "[Error] Code " << errorCode << ": " << msg << std::endl;
});
```

### Related Functions
- [`setConnectionCallback()`](#setconnectioncallback) - Set connection callback

---

## Diagnostics & Configuration
### loopbackTest()
```cpp
std::vector<uint8_t> MPlc::Client::loopbackTest(const std::vector<uint8_t>& data){
    m_impl->checkConnected();
    
    std::vector<uint8_t> response(data.size());
    size_t responseLen;
    int result = plc_client_loopback_test(m_impl->client, data.data(), data.size(),
                                           response.data(), &responseLen);
    m_impl->checkResult(result, "Loopback test");
    
    response.resize(responseLen);
    return response;
}
```

### Purpose
- Performs a loopback test - PLC echoes back the sent data.

### Parameters
| Parameter | Type                          | Description        |
|-----------|-------------------------------|--------------------|
| `data`    | `const std::vector<uint8_t>&` | Data to send       |


### Return Value
- `std::vector<uint8_t>` - Echoed data from PLC

### Throws
- `PlcException` - If test fails

> Notes
- In the ASCII build the echoed bytes are the payload between `frame[5]` and `frame[N-3]`(no ERR byte in the loopback response). In the binary build, the payload after the standard frame header.

### Example
```cpp
std::vector<uint8_t> sendData = {'H', 'e', 'l', 'l', 'o'};
auto response = client.loopbackTest(sendData);

if (sendData == response) {
    std::cout << "Loopback PASSED!" << std::endl;
} else {
    std::cout << "Loopback FAILED!" << std::endl;
}
```
---

### `getLastError()`

```cpp
std::string MPlc::Client::getLastError() const{
    return plc_client_get_last_error_string(m_impl->client);
}
```

### Purpose
- Returns the last error message.

### Parameters
- None.

### Return Value
- `std::string` - Error message

### Example
```cpp
try {
    client.readRegister(100);
} catch (const MPlc::PlcException& e) {
    std::cerr << "Error: " << client.getLastError() << std::endl;
}
```
---

### `setTimeout()`
```cpp
void MPlc::Client::setTimeout(int timeoutMs){
    plc_client_set_timeout(m_impl->client, timeoutMs);
}
```

### Purpose
- Sets the timeout for communication operations.

### Parameters
| Parameter   | Type   | Description                  |
|-------------|--------|------------------------------|
| `timeoutMs` | `int`  | Timeout in milliseconds      |


### Example
```cpp
client.setTimeout(5000);  // 5 second timeout
```

---

### `setRetryCount()`
```cpp
void MPlc::Client::setRetryCount(int retryCount){
    plc_client_set_retry_count(m_impl->client, retryCount);
}
```

### Purpose
- Sets the number of retry attempts for failed operations.

### Parameters
| Parameter    | Type   | Description                  |
|--------------|--------|------------------------------|
| `retryCount` | `int`  |	Number of retries          |

### Example
```cpp
client.setRetryCount(5);  // 5 retry attempts
```
---
## Build Modes and Command Line
- The C++ wrapper is a header-only public interface on top of the C client library. It inherits the build mode from the C library — you do not build the wrapper separately.

### Build commands
```powershell
# BINARY (M-Series only)
cmake -S . -B build-binary   -DFATEK_PROTOCOL=BINARY
cmake --build build-binary   --config Release

# ASCII (FBs-Series only)
cmake -S . -B build-ascii    -DFATEK_PROTOCOL=ASCII
cmake --build build-ascii    --config Release

# COMBINED (both protocols, runtime selectable)
cmake -S . -B build-combined -DFATEK_PROTOCOL=COMBINED
cmake --build build-combined --config Release
```

### Compile-time detection in user code
```cpp
#include "MPlcClient.hpp"

int main() {
    std::cout << "Built for: " << MPLC_PROTOCOL_NAME << "\n";

#if defined(FATEK_BUILD_COMBINED)
    // ProtocolType is available; can select protocol at runtime
    MPlc::Client client;
    client.setProtocol(MPlc::ProtocolType::ASCII);
    // ...
#elif defined(FATEK_BUILD_ASCII)
    // ASCII only — ProtocolType does not exist
    MPlc::Client client;
    client.connectSerial("COM7");  // FBs defaults
#else
    // Binary only — ProtocolType does not exist
    MPlc::Client client;
    client.connectEthernet("192.168.2.4", 501);
#endif

    return 0;
}
```

Version: 1.2.0 | Last Updated: 2026-10-31