# MPlcClient.hpp - Modern C++ Wrapper

[![Version](https://img.shields.io/badge/version-1.0.4-blue)]()
**File:** `MPlcClient.hpp` / `MPlcClient.cpp` | **Module:** [`cpp_wrapper`](cpp_wrapper.md)

## Overview

The M-PLC C++ Wrapper provides a **modern, type-safe, RAII-based interface** for the C client library. It features:

- **RAII Pattern** - Automatic resource cleanup
- **Exception Handling** - `PlcException` for error reporting
- **Type Safety** - Strongly typed enums and templates
- **Lambda Callbacks** - Modern C++ callback support
- **Thread-Safe Subscriptions** - Background polling with callbacks
- **Zero External Dependencies** - Uses only C++17 standard library

## 📁 Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
(C:/Program Files/MPlcSDK_V1.0.4/examples/)
```

| Example | Description |
|---------|-------------|
| `cpp_example.cpp`| Modern C++ with RAII, templates, and all operations |
| `cpp_callbacks_example.cpp`| Lambda callbacks and subscriptions with polling threads |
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
                        │               <a href="../client_lib/plc_client.md#plc_client_create">plc_client_create()</a>   <a href="../client_lib/plc_client.md#plc_client_destroy">plc_client_destroy()</a>                 │
                        │               <a href="../client_lib/plc_client.md#plc_client_connect">plc_client_connect()</a>  <a href="../client_lib/plc_client.md#plc_client_connect_ex">plc_client_connect_ex()</a>              │
                        │         <a href="../client_lib/plc_client.md#plc_client_read_register">plc_client_read_register()</a>  <a href="../client_lib/plc_client.md#plc_client_write_register">plc_client_write_register()</a>          │
                        │         <a href="../client_lib/plc_client.md#plc_client_read_register_32">plc_client_read_register_32()</a>  <a href="../client_lib/plc_client.md#plc_client_write_register_32">plc_client_write_register_32()</a>    │
                        │         <a href="../client_lib/plc_client.md#plc_client_random_read">plc_client_random_read()</a>  <a href="../client_lib/plc_client.md#plc_client_random_write">plc_client_random_write()</a>              │
                        │         <a href="../client_lib/plc_client.md#plc_client_get_system_status">plc_client_get_system_status()</a>  <a href="../client_lib/plc_client.md#plc_client_set_run_stop">plc_client_set_run_stop()</a>        │
                        │         <a href="../client_lib/plc_client.md#plc_client_loopback_test">plc_client_loopback_test()</a>  <a href="../client_lib/plc_client.md#plc_client_read_typed">plc_client_read_typed()</a>              │
                        └──────────────────────────────────────────────────────────────────────────┘
</pre>

## Function Categories

| Category | Methods | Link |
|----------|---------|------|
| **Connection Management** | `connect()`, `connectEx()`, `disconnect()`, `isConnected()` | [Details](#connection-management) |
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

# Connection Management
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
- Connects to a PLC via Ethernet (TCP/IP). This is the legacy connection method.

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

client.connect(params);
std::cout << "Connected!" << std::endl;
```

### Related Functions
- [`connectEx()`](#connectex) - Extended connection
- [`disconnect()`](#disconnect) - Disconnect
- [`isConnected()`](#isConnected) - Check connection

----
### `connectEx()`
```cpp
void MPlc::Client::connectEx(const ExtendedConnectionParams& params){
    ::ExtendedConnectionParams cParams;
    cParams.type = static_cast<::ConnectionType>(params.type);
    cParams.timeoutMs = params.timeoutMs;
    cParams.retryCount = params.retryCount;
    cParams.stationId = params.stationId;

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
}
```

### Purpose
- Connects to a PLC via Ethernet, Serial, or USB.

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

client.connectEx(params);
```

### Related Functions
- [`connect()`](#connect) - Legacy Ethernet connection
- [`disconnect()`](#disconnect) - Disconnect
- [`isConnected()`](#isconnected) - Check connection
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
- [`isConnected()`](#is) - Check connection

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
---

# Legacy Register Operations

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
---

# Word Device Operations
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
---

# Batch 16-bit Operations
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
---

# Batch 32-bit Operations
###  `readRegisters32()`
```cpp
std::vector<uint32_t> MPlc::Client::readRegisters32(ExtendedDeviceType type, 
                                                     uint16_t startAddress, 
                                                     uint16_t count)
```

### Purpose
- Batch reads multiple 32-bit values from any 32-bit device type.

### Parameters
| Parameter    | Type               | Description             |
|--------------|--------------------|-------------------------|
| type         | ExtendedDeviceType | Device type             |
| startAddress | uint16_t           | Starting address        |
| count        | uint16_t           | Number of values (1-32) |

### Return Value
- `std::vector<uint32_t>` - Vector of read values

### Throws
- `PlcException` - If read fails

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

---

### `writeRegisters32()`
```cpp
void MPlc::Client::writeRegisters32(ExtendedDeviceType type, 
                                     uint16_t startAddress, 
                                     const std::vector<uint32_t>& values)
```

### Purpose
- Batch writes multiple 32-bit values to any 32-bit device type.

### Parameters
| Parameter    | Type                          | Description             |
|--------------|-------------------------------|-------------------------|
| type         | ExtendedDeviceType            | Device type             |
| startAddress | uint16_t                      | Starting address        |
| values       | const std::vector<uint32_t>&  | Values to write (1-32)  |

### Throws
- `PlcException` - If write fails

### Example
```cpp
std::vector<uint32_t> values = {0x11111111, 0x22222222, 0x33333333};
client.writeRegisters32(MPlc::ExtendedDeviceType::DD, 200, values);
std::cout << "DD200-DD202 written" << std::endl;
```

### Related Functions
- [`readRegisters32()`](#readregisters32) - Batch read 32-bit
- [`writeRegistersEx()`](#writeregistersex) - Batch write 16-bit

---
---
# Discrete Operations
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
---
# PLC Control
### `getSystemStatus()`
```cpp
SystemStatus MPlc::Client::getSystemStatus(){
    m_impl->checkConnected();
    
    PlcSystemStatus cStatus;
    int result = plc_client_get_system_status(m_impl->client, &cStatus);
    m_impl->checkResult(result, "Get system status");

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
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
---
# Typed Operations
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
- [`readInt16()`](#readint16) - Read signed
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
- [`writeInt16()`](#writeint16) - Write signed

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
---
# Type-Safe Operations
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
---

# String Address Operations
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
- `PlcException` - If write fails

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

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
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

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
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
---

# Convenience String Methods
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
- [`writeUInt16()_str`](#writeuint16) - Write 16-bit via string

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
- [`readUInt32()`](#readuint32_str) - Read raw 32-bit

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
---

# Subscriptions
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

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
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

    // full code implementation in File: cpp_wrapper/MPlcClient.cpp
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
---

# Callbacks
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
---

# Diagnostics & Configuration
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
---
## Version History
|   Version	|   Date	    |   Changes|   
|-----------|-----------------|--------|
|   1.0.3	|   2026-06-15	|   Complete documentation with architecture diagram and cross-linking|    
|   1.0.0	|   2024-12-23	|   Initial implementation|    



