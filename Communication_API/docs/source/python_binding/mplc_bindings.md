# **Python Bindings Overview**

[![Version](https://img.shields.io/badge/version-1.2.0-blue)]()
**Module:** `mplc` | **Language:** Python | **Framework:** Pybind11

## Overview

The M-PLC Python bindings provide a complete interface to the M-PLC SDK using Pybind11. All C++ functionality is exposed with Pythonic conventions.

The bindings are **protocol-aware**: every operation works identically for the **Binary protocol (M-Series)** and the **ASCII protocol (FBs-Series)**. The protocol is fixed at compile time (`FATEK_BUILD_BINARY` / `FATEK_BUILD_ASCII`) or selectable at runtime from Python (`FATEK_BUILD_COMBINED`).

- **Pythonic API** — Follows Python conventions
- **Type Safety** — Strong typing with enums (`ExtendedDeviceType`, `DataType`, `DiscreteAction`, `ConnectionType`, `ProtocolType`)
- **Callback Support** — Python functions as callbacks
- **Thread Safety** — GIL management for blocking operations
- **Runtime Protocol Selection (COMBINED builds)** — `set_protocol()` / `get_protocol()` / `protocol_name()`
- **Zero Dependencies** — Only requires Python 3.8+

## Related Examples

> **💡 Note:** All example source files are installed with the SDK.
```
C:/Program Files/FATEK/PLC_SDK/Binary/MPLC_examples/python/ (binary Python examples)
C:/Program Files/FATEK/PLC_SDK/ASCII/FBs_ASCII_examples/python/ (ASCII Python examples)
```

| Example | Description |
|---------|-------------|
| python_example.py` | Complete Python example with all device types and operations |

## Architecture

<pre>
    ┌─────────────────────────────────────────────────────────────────┐
    │                    Python Bindings (mplc)                       │
    ├─────────────────────────────────────────────────────────────────┤
    │                                                                 │
    │  ┌─────────────────────────────────────────────────────────┐    │
    │  │                     mplc.Client                         │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │              Connection Management              │    │    │
    │  │  │             <a href="#connect">connect()</a> / <a href="#connect-ex">connect_ex()</a>            │    │    │
    │  │  │          <a href="#disconnect">disconnect()</a> / <a href="#is-connected">is_connected()</a>          │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
     │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │      Protocol Selection (COMBINED only)         │    │    │
    │  │  │     <a href="#set-protocol">set_protocol()</a> / <a href="#get-protocol">get_protocol()</a>          │    │    │
    │  │  │            <a href="#protocol-name">protocol_name()</a>                    │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │        Legacy Register Operations (D only)      │    │    │
    │  │  │        <a href="#read-register">read_register()</a> / <a href="#write-register">write_register()</a>       │    │    │
    │  │  │       <a href="#read-registers">read_registers()</a> / <a href="#write-registers">write_registers()</a>      │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │         Word Device Operations (16-bit)         │    │    │
    │  │  │      <a href="#read-word-device">read_word_device()</a> / <a href="#write-word-device">write_word_device()</a>   │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │              Batch Operations (16-bit)          │    │    │
    │  │  │     <a href="#read-registers-ex">read_registers_ex()</a> / <a href="#write-registers-ex">write_registers_ex()</a>  │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │              Batch 32-bit Operations            │    │    │
    │  │  │  <a href="#read-registers-32">read_registers_32()</a> / <a href="#write-registers-32">write_registers_32()</a>     │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                Discrete Operations              │    │    │
    │  │  │        <a href="#read-discrete">read_discrete()</a> / <a href="#write-discrete">write_discrete()</a>       │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                   PLC Control                   │    │    │
    │  │  │    <a href="#get-system-status">get_system_status()</a> / <a href="#set-run-stop">set_run_stop()</a>         │    │    │
    │  │  │     <a href="#control-discrete">control_discrete()</a> / <a href="#read-enable-status">read_enable_status()</a>   │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │       Typed Operations (Device Type + Address)  │    │    │
    │  │  │             <a href="#read-bit">read_bit()</a> / <a href="#write-bit">write_bit()</a>            │    │    │
    │  │  │          <a href="#read-uint16">read_uint16()</a> / <a href="#write-uint16">write_uint16()</a>         │    │    │
    │  │  │          <a href="#read-uint32">read_uint32()</a> / <a href="#write-uint32">write_uint32()</a>         │    │    │
    │  │  │           <a href="#read-float">read_float()</a> / <a href="#write-float">write_float()</a>          │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │       Type-Safe Operations (PlcValue)           │    │    │
    │  │  │            <a href="#read-typed">read_typed()</a> / <a href="#write-typed">write_typed()</a>         │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │            String Address Operations            │    │    │
    │  │  │                 <a href="#read">read()</a> / <a href="#write">write()</a>                │    │    │
    │  │  │         <a href="#read-multiple">read_multiple()</a> / <a href="#write-multiple">write_multiple()</a>      │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │           Convenience String Methods            │    │    │
    │  │  │      <a href="#read-uint16-str">read_uint16_str()</a> / <a href="#write-uint16-str">write_uint16_str()</a>     │    │    │
    │  │  │      <a href="#read-uint32-str">read_uint32_str()</a> / <a href="#write-uint32-str">write_uint32_str()</a>     │    │    │
    │  │  │       <a href="#read-float-str">read_float_str()</a> / <a href="#write-float-str">write_float_str()</a>      │    │    │
    │  │  │         <a href="#read-bit-str">read_bit_str()</a> / <a href="#write-bit-str">write_bit_str()</a>        │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                    Subscriptions                │    │    │
    │  │  │     <a href="#subscribe-register">subscribe_register()</a> / <a href="#subscribe-discrete">subscribe_discrete()</a> │    │    │
    │  │  │            <a href="#unsubscribe">unsubscribe()</a> / <a href="#unsubscribe-all">unsubscribe_all()</a>    │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │                    Callback                     │    │    │
    │  │  │<a href="#set-connection-callback">set_connection_callback()</a> / <a href="#set-error-callback">set_error_callback()</a> │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  │                                                         │    │
    │  │  ┌─────────────────────────────────────────────────┐    │    │
    │  │  │           Diagnostics & Configuration           │    │    │
    │  │  │         <a href="#loopback-test">loopback_test()</a> / <a href="#get-last-error">get_last_error()</a>      │    │    │
    │  │  │           <a href="#set-timeout">set_timeout()</a> / <a href="#set-retry-count">set_retry_count()</a>     │    │    │
    │  │  └─────────────────────────────────────────────────┘    │    │
    │  └─────────────────────────────────────────────────────────┘    │
    │                                                                 │
    │  ┌─────────────────────────────────────────────────────────┐    │
    │  │                     Helper Functions                    │    │
    │  │                                                         │    │
    │  │           <a href="#is-32bit-device">is_32bit_device()</a>  <a href="#is-bit-device">is_bit_device()</a>            │    │
    │  │                  <a href="#device-type-to-string">device_type_to_string()</a>                │    │
    │  └─────────────────────────────────────────────────────────┘    │
    │                                                                 │
    └─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │                    C++ Wrapper (MPlcClient)                     │
    │                                                                 │
    │  <a href="../cpp_wrapper/MPlcClient.html#connect">MPlc::Client::connect()</a>  <a href="../cpp_wrapper/MPlcClient.html#connectex">MPlc::Client::connectEx()</a>             │
    │  <a href="../cpp_wrapper/MPlcClient.html#setprotocol">MPlc::Client::setProtocol()</a>  <a href="../cpp_wrapper/MPlcClient.html#getprotocol">MPlc::Client::getProtocol()</a>    │
    │  <a href="../cpp_wrapper/MPlcClient.html#readregister">MPlc::Client::readRegister()</a>  <a href="../cpp_wrapper/MPlcClient.html#writeregister">MPlc::Client::writeRegister()</a>    │
    │  <a href="../cpp_wrapper/MPlcClient.html#readuint32">MPlc::Client::readUInt32()</a>  <a href="../cpp_wrapper/MPlcClient.html#writeuint32">MPlc::Client::writeUInt32()</a>        │
    │  <a href="../cpp_wrapper/MPlcClient.html#readfloat">MPlc::Client::readFloat()</a>  <a href="../cpp_wrapper/MPlcClient.html#writefloat">MPlc::Client::writeFloat()</a>          │
    │  <a href="../cpp_wrapper/MPlcClient.html#getsystemstatus">MPlc::Client::getSystemStatus()</a>  <a href="../cpp_wrapper/MPlcClient.html#setrunstop">MPlc::Client::setRunStop()</a>    │
    └─────────────────────────────────────────────────────────────────┘
                                │
                                ▼
    ┌─────────────────────────────────────────────────────────────────┐
    │             Protocol Library (per build mode)                    │
    │                                                                 │
    │    Binary (M-Series):  packet_maker                              │
    │    ASCII  (FBs-Series): ascii_protocol                           │
    └─────────────────────────────────────────────────────────────────┘
</pre>

## Version String

- The module reports its version through the `__version__` attribute:

```python
import mplc
print(mplc.__version__)   # "1.5.0"
```

### Protocol Name Constant
- `mplc.PROTOCOL_NAME` is a compile-time string set from `MPLC_PROTOCOL_NAME` in `MPlcClient.hpp`:

|**Build mode**	            |`mplc.PROTOCOL_NAME` value|
|-----------------------|------------------------|
|`FATEK_BUILD_BINARY`	    |`"Binary (M Series)"`|
|`FATEK_BUILD_ASCII`	    |`"ASCII (FBs Series)"`|
|`FATEK_BUILD_COMBINED`	|`"Binary + ASCII (Combined)"`|

```python
import mplc
print(f"Built for: {mplc.PROTOCOL_NAME}")
```

### Protocol Type (COMBINED only)
```python
# Only present when the SDK is built with -DFATEK_PROTOCOL=COMBINED
mplc.ProtocolType.BINARY   # 0
mplc.ProtocolType.ASCII    # 1
```

- Only available in COMBINED builds. In single-protocol builds `mplc.ProtocolType` does not exist — the protocol is compile-time fixed and `mplc.PROTOCOL_NAME` identifies it.

## Module Constants

### `Device Type Constants`

```python
# Bit devices
DEVICE_X = 0x58
DEVICE_Y = 0x59
DEVICE_M = 0x4D
DEVICE_S = 0x53
DEVICE_T = 0x54
DEVICE_C = 0x43

# 16-bit registers
REGISTER_D = 0x44
REGISTER_R = 0x52
REGISTER_F = 0x46

# 16-bit word devices
DEVICE_WX = 0x5758
DEVICE_WY = 0x5759
DEVICE_WM = 0x574D
DEVICE_WS = 0x5753
DEVICE_WT = 0x5754
DEVICE_WC = 0x5743
DEVICE_RT = 0x5254
DEVICE_RC = 0x5243

# 32-bit registers
DEVICE_DD = 0x4444
DEVICE_DR = 0x4452
DEVICE_DF = 0x4446

# Extended 32-bit
DEVICE_DWX = 0x445758
DEVICE_DWY = 0x445759
DEVICE_DWM = 0x44574D
DEVICE_DWS = 0x445753
DEVICE_DWT = 0x445754
DEVICE_DWC = 0x445743
DEVICE_DRT = 0x445254
DEVICE_DRC = 0x445243
```
---
### `Control Actions`
```python
ACTION_DISABLE = 0x01
ACTION_ENABLE = 0x02
ACTION_SET = 0x03
ACTION_RESET = 0x04
```
---
### `Data Types`
```python
TYPE_BIT = 0
TYPE_BYTE = 1
TYPE_WORD = 2
TYPE_INT = 3
TYPE_DWORD = 4
TYPE_DINT = 5
TYPE_FLOAT = 6
TYPE_AUTO = 255
```
---

## Enumerations
### `DeviceType`
```python
class DeviceType(Enum):
    X = 0x58      # Input
    Y = 0x59      # Output
    M = 0x4D      # Internal relay
    S = 0x53      # Step relay
    T = 0x54      # Timer contact
    C = 0x43      # Counter contact
```
---
### `ExtendedDeviceType`
```python
class ExtendedDeviceType(Enum):
    # Bit devices
    X = 0x58
    Y = 0x59
    M = 0x4D
    S = 0x53
    T = 0x54
    C = 0x43
    
    # 16-bit registers
    D = 0x44
    R = 0x52
    F = 0x46
    WX = 0x5758
    WY = 0x5759
    WM = 0x574D
    WS = 0x5753
    WT = 0x5754
    WC = 0x5743
    RT = 0x5254
    RC = 0x5243
    
    # 32-bit registers
    DD = 0x4444
    DR = 0x4452
    DF = 0x4446
    
    # Extended 32-bit
    DWX = 0x445758
    DWY = 0x445759
    DWM = 0x44574D
    DWS = 0x445753
    DWT = 0x445754
    DWC = 0x445743
    DRT = 0x445254
    DRC = 0x445243
```
---
### `DataType`
```python
class DataType(Enum):
    BIT = 0       # 1 bit
    BYTE = 1      # 8 bits
    WORD = 2      # 16-bit unsigned
    INT = 3       # 16-bit signed
    DWORD = 4     # 32-bit unsigned
    DINT = 5      # 32-bit signed
    FLOAT = 6     # 32-bit IEEE 754
```
---
### `DiscreteAction`
```
python
class DiscreteAction(Enum):
    DISABLE = 0x01
    ENABLE = 0x02
    SET = 0x03
    RESET = 0x04
```
---

### `ConnectionType`
```python
class ConnectionType(Enum):
    ETHERNET = 0
    SERIAL = 1
    USB = 2
```
---


## Data Structures
### `ConnectionParams`
```python
class ConnectionParams:
    ip_address: str
    port: int
    timeout_ms: int
    retry_count: int
    station_id: int
    # protocol: ProtocolType   (COMBINED builds only)
    ## In COMBINED builds, ConnectionParams also exposes a protocol attribute of type mplc.ProtocolType. In single-protocol builds the attribute is absent.
```

### `SerialParams`
```python
class SerialParams:
    port_name: str
    baud_rate: int
    data_bits: int
    stop_bits: int
    parity: str
```

### `ExtendedConnectionParams`
```python
class ExtendedConnectionParams:
    type: ConnectionType
    timeout_ms: int
    retry_count: int
    station_id: int
    ip_address: str
    port: int
    serial: SerialParams
    # protocol: ProtocolType   (COMBINED builds only)
```

### `SystemStatus`
```python
class SystemStatus:
    is_running: bool
    battery_low: bool
    checksum_error: bool
    memory_card_present: bool
    watchdog_timeout: bool
    id_set: bool
    emergency_stop: bool
    
    def __str__(self) -> str: ...
```

### `PlcValue`
```python
class PlcValue:
    def __init__(self): ...
    def __init__(self, value: bool): ...      # BIT
    def __init__(self, value: int): ...       # 16-bit or 32-bit
    def __init__(self, value: float): ...     # FLOAT
    
    def is_bit(self) -> bool: ...
    def is_word(self) -> bool: ...
    def is_int(self) -> bool: ...
    def is_dword(self) -> bool: ...
    def is_dint(self) -> bool: ...
    def is_float(self) -> bool: ...
    
    def as_bit(self) -> bool: ...
    def as_word(self) -> int: ...
    def as_int(self) -> int: ...
    def as_dword(self) -> int: ...
    def as_dint(self) -> int: ...
    def as_float(self) -> float: ...
```
---

## Helper Functions
### `is_32bit_device()`
```python
def is_32bit_device(type: ExtendedDeviceType) -> bool
```

### Purpose
- Checks if a device type is 32-bit.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type to check                 |

### Return Value
- `bool` - True if 32-bit, False otherwise

### Example
```python
if mplc.is_32bit_device(mplc.ExtendedDeviceType.DD):
    print("DD is 32-bit")
```
---

### `is_bit_device()`
```python
def is_bit_device(type: ExtendedDeviceType) -> bool
```

### Purpose
- Checks if a device type is a bit device.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type to check                 |

### Return Value
- `bool` - True if bit device, False otherwise

### Example
```python
if mplc.is_bit_device(mplc.ExtendedDeviceType.X):
    print("X is a bit device")
```
---

### `device_type_to_string()`
```python
def device_type_to_string(type: ExtendedDeviceType) -> str
```

### Purpose
- Converts a device type to its string representation.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |

### Return Value
- `str` - String representation (e.g., "D", "DD")

### Example
```python
name = mplc.device_type_to_string(mplc.ExtendedDeviceType.D)
print(name)  # "D"
```
---
### Alignment Rule
- Two device families require aligned addresses:

|Overlay device      |Binary stride (M-Series)	    |ASCII stride (FBs-Series)|
|--------------------|---------------------------|------------------------|
|`WX, WY, WM`	      |multiple of 16	                |multiple of 8|
|`DWX, DWY, DWM`    |multiple of 32	                |multiple of 16|

A misaligned call raises `mplc.PlcException` with the message:

```text
"<operation> failed: Address not aligned for device 0x.. at address ..
 (WX/WY/WM and DWX/DWY/DWM require aligned addresses)"
```

No alignment requirement for all other device types.
---


## Class: `Client`
## [`Function Reference`](#architecture)
### [`Connection Management`](#connection-management-1)
| Method          | Description                        | Link                                         |
|-----------------|------------------------------------|----------------------------------------------|
| `connect()`     | Connect via Ethernet (legacy)      | [`Details`](#connect)                 |
| `connect_ex()`  | Connect via Ethernet/Serial/USB    | [`Details`](#connect_ex)              |
| `connect_serial()` |Primitive-argument serial connect |	[`Details`](#connect_serial)|
|`connect_ethernet()` |Primitive-argument Ethernet connect|	[`Details`](#connect_ethernet)|
| `disconnect()`  | Disconnect from PLC                | [`Details`](#disconnect)                     |
| `is_connected()`| Check connection status            | [`Details`](#is_connected)                   |

### [`Protocol Selection (COMBINED only)`](#protocol-selection-combined-only)
|Method         |   Description	        |   Link    |
|---------------|-----------------------|-----------|
|`set_protocol()`	|Select active protocol	|Details    |
|`get_protocol()`	|Query active protocol	|Details    |
|`protocol_name()`	|Protocol enum → human string	|Details    |

### [`Legacy Register Operations (D only)`](#legacy-register-operations-d-only-1)
| Method             | Description              | Link                                |
|--------------------|--------------------------|-------------------------------------|
| `read_register()`  | Read 16-bit D register   | [`Details`](#read_register)         |
| `write_register()` | Write 16-bit D register  | [`Details`](#write_register)        |
| `read_registers()` | Batch read D registers   | [`Details`](#read_registers)        |
| `write_registers()`| Batch write D registers  | [`Details`](#write_registers)       |

### [`Word Device Operations (16-bit)`](#word-device-operations-16-bit-1)
| Method                  | Description              | Link                                      |
|-------------------------|--------------------------|-------------------------------------------|
| `read_word_device()`    | Read 16-bit word device  | [`Details`](#read_word_device)            |
| `write_word_device()`   | Write 16-bit word device | [`Details`](#write_word_device)           |

### [`Batch 16-bit Operations`](#batch-16-bit-operations-1)
| Method                  | Description                     | Link                                      |
|-------------------------|---------------------------------|-------------------------------------------|
| `read_registers_ex()`   | Batch read 16-bit any device    | [`Details`](#read_registers_ex)           |
| `write_registers_ex()`  | Batch write 16-bit any device   | [`Details`](#write_registers_ex)          |

### [`Batch 32-bit Operations`](#batch-32-bit-operations-1)
| Method                  | Description                     | Link                                      |
|-------------------------|---------------------------------|-------------------------------------------|
| `read_registers_32()`   | Batch read 32-bit any device    | [`Details`](#read_registers_32)           |
| `write_registers_32()`  | Batch write 32-bit any device   | [`Details`](#write_registers_32)          |

### [`Discrete Operations`](#discrete-operations-1)
| Method             | Description       | Link                                |
|--------------------|-------------------|-------------------------------------|
| `read_discrete()`  | Read single bit   | [`Details`](#read_discrete)         |
| `write_discrete()` | Write single bit  | [`Details`](#write_discrete)        |

### [`PLC Control`](#plc-control-1)
| Method                  | Description                  | Link                                      |
|-------------------------|------------------------------|-------------------------------------------|
| `get_system_status()`   | Get PLC system status        | [`Details`](#get_system_status)           |
| `set_run_stop()`        | Control RUN/STOP             | [`Details`](#set_run_stop)                |
| `control_discrete()`    | Single point control         | [`Details`](#control_discrete)            |
| `read_enable_status()`  | Read enable/disable status   | [`Details`](#read_enable_status)          |

### [`Typed Operations (Device Type + Address)`](#typed-operations-device-type--address-1)
| Method             | Description              | Link                                |
|--------------------|--------------------------|-------------------------------------|
| `read_bit()`       | Read bit                 | [`Details`](#read_bit)              |
| `write_bit()`      | Write bit                | [`Details`](#write_bit)             |
| `read_uint16()`    | Read 16-bit unsigned     | [`Details`](#read_uint16)           |
| `write_uint16()`   | Write 16-bit unsigned    | [`Details`](#write_uint16)          |
| `read_int16()`     | Read 16-bit signed       | [`Details`](#read_int16)            |
| `write_int16()`    | Write 16-bit signed      | [`Details`](#write_int16)           |
| `read_uint32()`    | Read 32-bit unsigned     | [`Details`](#read_uint32)           |
| `write_uint32()`   | Write 32-bit unsigned    | [`Details`](#write_uint32)          |
| `read_int32()`     | Read 32-bit signed       | [`Details`](#read_int32)            |
| `write_int32()`    | Write 32-bit signed      | [`Details`](#write_int32)           |
| `read_float()`     | Read IEEE 754 float      | [`Details`](#read_float)            |
| `write_float()`    | Write IEEE 754 float     | [`Details`](#write_float)           |

### [`Type-Safe Operations (PlcValue)`](#type-safe-operations-plcvalue-1)
| Method          | Description          | Link                                |
|-----------------|----------------------|-------------------------------------|
| `read_typed()`  | Read as PlcValue     | [`Details`](#read_typed)            |
| `write_typed()` | Write PlcValue       | [`Details`](#write_typed)           |

### [`String Address Operations`](#string-address-operations-1)
| Method             | Description                        | Link                                |
|--------------------|------------------------------------|-------------------------------------|
| `read()`           | Read via string address            | [`Details`](#read)                  |
| `write()`          | Write via string address           | [`Details`](#write)                 |
| `read_multiple()`  | Batch read via string addresses    | [`Details`](#read_multiple)         |
| `write_multiple()` | Batch write via string addresses   | [`Details`](#write_multiple)        |

### [`Convenience String Methods`](#convenience-string-methods-1)
| Method                | Description                  | Link                                      |
|-----------------------|------------------------------|-------------------------------------------|
| `read_uint16_str()`   | Read 16-bit via string       | [`Details`](#read_uint16_str)             |
| `write_uint16_str()`  | Write 16-bit via string      | [`Details`](#write_uint16_str)            |
| `read_uint32_str()`   | Read 32-bit via string       | [`Details`](#read_uint32_str)             |
| `write_uint32_str()`  | Write 32-bit via string      | [`Details`](#write_uint32_str)            |
| `read_float_str()`    | Read float via string        | [`Details`](#read_float_str)              |
| `write_float_str()`   | Write float via string       | [`Details`](#write_float_str)             |
| `read_bit_str()`      | Read bit via string          | [`Details`](#read_bit_str)                |
| `write_bit_str()`     | Write bit via string         | [`Details`](#write_bit_str)               |

### [`Subscriptions`](#subscriptions-1)
| Method                  | Description                  | Link                                      |
|-------------------------|------------------------------|-------------------------------------------|
| `subscribe_register()`  | Subscribe to D register      | [`Details`](#subscribe_register)          |
| `subscribe_discrete()`  | Subscribe to bit device      | [`Details`](#subscribe_discrete)          |
| `unsubscribe()`         | Unsubscribe                  | [`Details`](#unsubscribe)                 |
| `unsubscribe_all()`     | Unsubscribe from all         | [`Details`](#unsubscribe_all)             |

### [`Callbacks`](#callbacks-1)
| Method                        | Description                  | Link                                      |
|-------------------------------|------------------------------|-------------------------------------------|
| `set_connection_callback()`   | Set connection callback      | [`Details`](#set_connection_callback)     |
| `set_error_callback()`        | Set error callback           | [`Details`](#set_error_callback)          |

### [`Diagnostics & Configuration`](#diagnostics--configuration-1)
| Method             | Description              | Link                                |
|--------------------|--------------------------|-------------------------------------|
| `loopback_test()`  | Communication test       | [`Details`](#loopback_test)         |
| `get_last_error()` | Get last error           | [`Details`](#get_last_error)        |
| `set_timeout()`    | Set timeout              | [`Details`](#set_timeout)           |
| `set_retry_count()`| Set retry count          | [`Details`](#set_retry_count)       |

---

## Detailed Function Documentation
### Connection Management
### `connect()`
```python
def connect(params: ConnectionParams) -> None
```

### Purpose
- Connects to a PLC via Ethernet `(TCP/IP)`. This is the legacy connection method.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `params`         | `ConnectionParams`         | Connection parameters                |

### Raises
- `PlcException` - If connection fails

> **Notes**
In COMBINED builds, `params.protocol` is respected. In single-protocol builds, no `protocol` attribute exists and the protocol is compile-time fixed.

### Example
```python
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1
# params.protocol = mplc.ProtocolType.BINARY   # COMBINED builds only

client.connect(params)
print("Connected!")
```

### Related Functions
- [`connect_ex()`](#connect_ex) - Extended connection
- [`disconnect()`](#disconnect) - Disconnect
- [`is_connected()`](#is_connected) - Check connection
- [`connect_serial()`](#connect_serial) — Primitive serial connect
- [`connect_ethernet()`](#connect_ethernet) — Primitive Ethernet connect

---

### `connect_ex()`
```python
def connect_ex(params: ExtendedConnectionParams) -> None
```

### Purpose
- Connects to a PLC via Ethernet, Serial, or USB.

### Parameters
| Parameter        | Type                           | Description                          |
|------------------|--------------------------------|--------------------------------------|
| `params`         | `ExtendedConnectionParams`     | Extended connection parameters       |

### Raises
- `PlcException` - If connection fails

### Example: Ethernet
```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.ETHERNET
params.ip_address = "192.168.2.4"
params.port = 501
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1

client.connect_ex(params)
```

### Example: Serial
```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.SERIAL
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1
params.serial.port_name = "COM3"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'

client.connect_ex(params)
```

### Example: USB
```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.USB
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1
params.serial.port_name = "COM5"
params.serial.baud_rate = 9600
params.serial.data_bits = 8
params.serial.stop_bits = 1
params.serial.parity = 'N'

client.connect_ex(params)
```

### Example: ASCII over Serial (COMBINED build)
```python
params = mplc.ExtendedConnectionParams()
params.type = mplc.ConnectionType.SERIAL
params.timeout_ms = 3000
params.retry_count = 3
params.station_id = 1
params.serial.port_name = "COM7"
params.serial.baud_rate = 9600
params.serial.data_bits = 7
params.serial.stop_bits = 1
params.serial.parity = 'E'
params.protocol = mplc.ProtocolType.ASCII   # COMBINED builds only

client.connect_ex(params)
```

### Related Functions
- [`connect()`](#connect) - Legacy Ethernet connection
- [`disconnect()`](#disconnect) - Disconnect
- [`set_protocol()`](#set_protocol) — Change protocol without reconnecting

---
### `connect_serial()`

```python
# COMBINED builds
def connect_serial(port_name: str,
                   baud_rate: int = 9600,
                   data_bits: int = 7,
                   stop_bits: int = 1,
                   parity: str = 'E',
                   station_id: int = 1,
                   timeout_ms: int = 3000,
                   protocol: ProtocolType = ProtocolType.ASCII) -> None

# Single-protocol builds
def connect_serial(port_name: str,
                   baud_rate: int = 9600,
                   data_bits: int = 7,
                   stop_bits: int = 1,
                   parity: str = 'E',
                   station_id: int = 1,
                   timeout_ms: int = 3000) -> None
```

### Purpose
- Primitive-argument serial connect. Builds an `ExtendedConnectionParams` internally and calls `connect_ex()`.

### Parameters
|   Parameter	|   Type	            |Description|
|---------------|-----------------------|------------|
|   `port_name`	|   `str`	                |COM port name|
|   `baud_rate`	|   `int`	                |Default 9600|
|   `data_bits`	|   `int`	                |Default 7 (FBs convention)|
|   `stop_bits`	|   `int`	                |Default 1|
|   `parity`	    |   `str`	                |Default 'E' (FBs convention)|
|   `station_id`	|   `int`	                |Default 1|
|   `timeout_ms`	|   `int`	                |Default 3000|
|   `protocol`	|   `ProtocolType`	    |COMBINED only, default ASCII|

### Raises
- `PlcException` — If connection fails

> Notes
- Defaults are tuned for FBs-Series PLCs (`7E1`, station 1, ASCII). For M-Series binary, pass `data_bits=8, parity='N', protocol=mplc.ProtocolType.BINARY` explicitly.

- The `protocol` keyword does not exist in single-protocol builds.

### Example
```python
# FBs-Series defaults (ASCII)
client.connect_serial("COM7")

# M-Series over serial (COMBINED build)
client.connect_serial("COM3", 9600, 8, 1, 'N', 1, 3000,
                      protocol=mplc.ProtocolType.BINARY)
```

### Related Functions
- [`connect_ethernet()`](#connect_ethernet) — Primitive Ethernet connect
- [`connect_ex()`](#connect_ex) — Generic connect

---

### connect_ethernet()

```python
# COMBINED builds
def connect_ethernet(ip_address: str,
                     port: int = 500,
                     station_id: int = 1,
                     timeout_ms: int = 3000,
                     protocol: ProtocolType = ProtocolType.BINARY) -> None

# Single-protocol builds
def connect_ethernet(ip_address: str,
                     port: int = 500,
                     station_id: int = 1,
                     timeout_ms: int = 3000) -> None
```

### Purpose
Primitive-argument Ethernet connect. Builds an `ExtendedConnectionParams` internally and calls `connect_ex()`.

### Parameters
|   Parameter	|   Type	        |Description|
|---------------|-------------------|--------------|
|   `ip_address`	|   `str`	            |PLC IP address|
|   `port`	    |   `int`	            |Default 500|
|   `station_id`	|   `int`	            |Default 1|
|   `timeout_ms`	|   `int`	            |Default 3000|
|   `protocol`	|   `ProtocolType`	|COMBINED only, default BINARY|

### Raises
- `PlcException` — If connection fails

### Example
```python
client.connect_ethernet("192.168.2.4", port=501)
```

### Related Functions
- [`connect_serial()`](#connect_serial) — Primitive serial connect
- [`connect_ex()`](#connect_ex) — Generic connect
---

### `disconnect()`
```python
def disconnect() -> None
```

### Purpose
- Disconnects from the PLC and closes the transport connection.

### Parameters
- None.

### Example
```python
client.disconnect()
print("Disconnected")
```

### Related Functions
- [`connect()`](#connect) - Connect
- [`connect_ex()`](#connect_ex) - Extended connect

---
### `is_connected()`
```python
def is_connected() -> bool
```

### Purpose
- Checks if the client is currently connected to a PLC.

### Parameters
- None.

### Return Value
- `bool` - True if connected, False otherwise

### Example
```python
if client.is_connected():
    print("Connected to PLC")
else:
    print("Not connected")
```

### Related Functions
- [`connect()`](#connect) - Connect
- [`connect_ex()`](#connect_ex) - Extended connect

---

## Protocol Selection
### `set_protocol()`

```python
# COMBINED builds only
def set_protocol(protocol: ProtocolType) -> None
```

### Purpose
- Selects the active protocol for subsequent operations. COMBINED builds only.

### Parameters
|Parameter	|Type	        |Description|
|-------------|--------------|------------|
|protocol	|ProtocolType	|BINARY or ASCII|

### Raises
PlcException — If the native call fails

### Example
```python
# Only in COMBINED builds:
client.set_protocol(mplc.ProtocolType.ASCII)
```

### Related Functions
get_protocol() — Query current protocol
protocol_name() — Enum → string

---

### `get_protocol()`

```python
# COMBINED builds only
def get_protocol() -> ProtocolType
```

### Purpose
- Returns the currently selected protocol. **COMBINED** builds only.

### Return Value
- Active `ProtocolType`

### Example
```python
p = client.get_protocol()
print(f"Active: {client.protocol_name()}")
```
---

### `protocol_name()`

```python
def protocol_name() -> str
```

### Purpose
- Returns the current protocol name. Available in every build mode — returns `mplc.PROTOCOL_NAME` in single-protocol builds, and the active protocol's name in COMBINED builds.

### Return Value
- `str`

### Example
```python
print(f"Protocol: {client.protocol_name()}")
```
---

## Legacy Register Operations (D only)
### `read_register()`
```python
def read_register(address: int) -> int
```

### Purpose
- Reads a 16-bit value from a `D` register (Data Register).

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `int`                      | Register address (0-4095)            |

### Return Value
- `int` - Read value (0-65535)

### Raises
- `PlcException` - If read fails

### Example
```python
value = client.read_register(100)
print(f"D100 = {value}")
```

### Related Functions
- [`write_register()`](#write_register) - Write D register
- [`read_registers()`](#read_registers) - Batch read

---
### `write_register()`
```python
def write_register(address: int, value: int) -> None
```

### Purpose
- Writes a 16-bit value to a D register (Data Register).

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `int`                      | Register address (0-4095)            |
| `value`          | `int`                      | Value to write (0-65535)             |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_register(200, 12345)
print("D200 = 12345 written")
```
### Related Functions
- [`read_register()`](#read_register) - Read D register
- [`write_registers()`](#write_registers)- Batch write

---

### `read_registers()`
```python
def read_registers(start_address: int, count: int) -> List[int]
```

### Purpose
- Batch reads multiple D registers.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `start_address`  | `int`                      | Starting address                     |
| `count`          | `int`                      | Number of registers (1-64)           |

### Return Value
-`List[int]` - List of read values

### Raises
- `PlcException` - If read fails

### Example
```python
values = client.read_registers(100, 5)
for i, val in enumerate(values):
    print(f"D{100 + i} = {val}")
```

### Related Functions
- [`write_registers()`](#write_registers) - Batch write
- [`read_register()`](#read_register) - Single read

---

### `write_registers()`
```python
def write_registers(start_address: int, values: List[int]) -> None
```

### Purpose
- Batch writes multiple D registers.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `start_address`  | `int`                      | Starting address                     |
| `values`         | `List[int]`                | Values to write (1-64)               |

### Raises
- `PlcException` - If write fails

### Example
```python
values = [100, 200, 300]
client.write_registers(200, values)
print("D200-D202 written")
```

### Related Functions
- [`read_registers()`](#read_registers) - Batch read
- [`write_register()`](#write_register) - Single write

---

## Word Device Operations (16-bit)
### `read_word_device()`
```python
def read_word_device(type: ExtendedDeviceType, address: int) -> int
```

### Purpose
- Reads a 16-bit value from any word device type `(WS, WT, WC, RT, RC, WX, WY, WM)`.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### Example
```python
# Read WS100 (Word Step)
ws100 = client.read_word_device(mplc.ExtendedDeviceType.WS, 100)
print(f"WS100 = {ws100}")

# Read RT50 (Retentive Timer)
rt50 = client.read_word_device(mplc.ExtendedDeviceType.RT, 50)
print(f"RT50 = {rt50}")
```

### Related Functions
- [`write_word_device()`](#write_word_device) - Write word device

---
### `write_word_device()`
```python
def write_word_device(type: ExtendedDeviceType, address: int, value: int) -> None
```

### Purpose
- Writes a 16-bit value to any writable word device type `(WS, WT, WC, RT, RC, WY, WM)`.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |
| `value`          | `int`                      | Value to write                       |

### Raises
- `PlcException` - If write fails

### Example
```python
# Write to WS200
client.write_word_device(mplc.ExtendedDeviceType.WS, 200, 5678)
print("WS200 = 5678 written")

# Write to RT50
client.write_word_device(mplc.ExtendedDeviceType.RT, 50, 1234)
print("RT50 = 1234 written")
```

### Related Functions
- [`read_word_device()`](#read_word_device) - Read word device

---

## Batch 16-bit Operations
### `read_registers_ex()`
```python
def read_registers_ex(type: ExtendedDeviceType, start_address: int, count: int) -> List[int]
```

### Purpose
- Batch reads multiple 16-bit values from any device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `start_address`  | `int`                      | Starting address                     |
| `count`          | `int`                      | Number of values (1-64)              |

### Return Value
- `List[int]` - List of read values

### Raises
- `PlcException` - If read fails

### Example
```python
# Batch read WS100-WS104
values = client.read_registers_ex(mplc.ExtendedDeviceType.WS, 100, 5)
for i, val in enumerate(values):
    print(f"WS{100 + i} = {val}")
```

### Related Functions
- [`write_registers_ex()`](#write_registers_ex) - Batch write 16-bit

---

### `write_registers_ex()`
```python
def write_registers_ex(type: ExtendedDeviceType, start_address: int, values: List[int]) -> None
```

### Purpose
- Batch writes multiple 16-bit values to any device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `start_address`  | `int`                      | Starting address                     |
| `values`         | `List[int]`                | Values to write (1-64)               |

### Raises
- `PlcException` - If write fails

### Example
```python
# Batch write to RT50-RT52
values = [111, 222, 333]
client.write_registers_ex(mplc.ExtendedDeviceType.RT, 48, values)
print("RT50-RT52 written")
```

### Related Functions
- [`read_registers_ex()`](#read_registers_ex) - Batch read 16-bit

---

## Batch 32-bit Operations
### `read_registers_32()`
```python
def read_registers_32(type: ExtendedDeviceType, start_address: int, count: int) -> List[int]
```

### Purpose
- Batch reads multiple 32-bit values from any 32-bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `start_address`  | `int`                      | Starting address                     |
| `count`          | `int`                      | Number of values (1-32)              |

### Return Value
- `List[int]` - List of read values

### Raises
- `PlcException` - If read fails

> **Notes — ASCII build**
In the ASCII build, `read_registers_32()` is implemented as a loop of `read_uint32()` calls (one frame per element). The binary build uses a single frame with `NUM = count * 2`. Results are identical.

### Example
```python
# Batch read DD100-DD103
values = client.read_registers_32(mplc.ExtendedDeviceType.DD, 100, 4)
for i, val in enumerate(values):
    print(f"DD{100 + i} = {val} (0x{val:08X})")
```

### Related Functions
- [`write_registers_32()`](#write_registers_32) - Batch write 32-bit

---

### `write_registers_32()`
```python
def write_registers_32(type: ExtendedDeviceType, start_address: int, values: List[int]) -> None
```

### Purpose
- Batch writes multiple 32-bit values to any 32-bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `start_address`  | `int`                      | Starting address                     |
| `values`         | `List[int]`                | Values to write (1-32)               |

### Raises
- `PlcException` - If write fails

> **Notes — ASCII build**
Same as `read_registers_32()` — the ASCII build loops per element.

### Example
```python
# Batch write to DD200-DD202
values = [0x11111111, 0x22222222, 0x33333333]
client.write_registers_32(mplc.ExtendedDeviceType.DD, 200, values)
print("DD200-DD202 written")
```
### Related Functions
- [`read_registers_32()`](#read_registers_32) - Batch read 32-bit

--- 

## Discrete Operations
### `read_discrete()`
```python
def read_discrete(device_type: int, address: int) -> bool
```

### Purpose
- Reads a single discrete (bit) value from any bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `device_type`    | `int`                      | Device type code                     |
| `address`        | `int`                      | Device address                       |

### Return Value
- `bool` - True if ON, False if OFF

### Raises
- `PlcException` - If read fails

### Example
```python
x0 = client.read_discrete(0x58, 0)      # Read X0
y10 = client.read_discrete(0x59, 10)    # Read Y10
m100 = client.read_discrete(0x4D, 100)  # Read M100

print(f"X0 = {'ON' if x0 else 'OFF'}")
```

### Related Functions
- [`write_discrete()`](#write_discrete) - Write bit

---
### `write_discrete()`
```python
def write_discrete(device_type: int, address: int, value: bool) -> None
```

### Purpose
- Writes a single discrete (bit) value to any writable bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `device_type`    | `int`                      | Device type code                     |
| `address`        | `int`                      | Device address                       |
| `value`          | `bool`                     | True=ON, False=OFF                   |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_discrete(0x59, 10, True)    # Y10 = ON
client.write_discrete(0x4D, 100, False)  # M100 = OFF
```

### Related Functions
- [`read_discrete()`](#read_discrete) - Read bit

---
## PLC Control
### `get_system_status()`
```python
def get_system_status() -> SystemStatus
```

### Purpose
- Reads the PLC system status.

### Parameters
- None.

### Return Value
- `SystemStatus` - Structure containing all status fields

### Raises
- `PlcException` - If read fails

### Example
```python
status = client.get_system_status()

print(f"RUN: {'RUNNING' if status.is_running else 'STOPPED'}")
print(f"Battery: {'LOW' if status.battery_low else 'OK'}")
print(f"SD Card: {'Present' if status.memory_card_present else 'None'}")
print(f"WDT: {'TIMEOUT' if status.watchdog_timeout else 'OK'}")

# Or use str()
print(status)
```

### Related Functions
- [`set_run_stop()`](#set_run_stop) - Control RUN/STOP

---

### `set_run_stop()`
```python
def set_run_stop(run: bool) -> None
```

### Purpose
- Controls PLC execution state (RUN or STOP).

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `run`            | `bool`                     | True=RUN, False=STOP                 |

### Raises
- `PlcException` - If command fails

### ⚠️ Warning
- Use this function with caution! Stopping a PLC will halt program execution.

### Example
```python
# Stop PLC
client.set_run_stop(False)
print("PLC STOPPED")

# Run PLC
client.set_run_stop(True)
print("PLC RUNNING")
```

### Related Functions
- [`get_system_status()`](#get_system_status) - Read current state

---

### `control_discrete()`
```python
def control_discrete(device_type: int, address: int, action: int) -> None
```

### Purpose
- Performs single discrete control operations (ENABLE, DISABLE, SET, RESET).

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `device_type`    | `int`                      | Device type code                     |
| `address`        | `int`                      | Device address                       |
| `action`         | `int`                      | Control action (1-4)                 |

### Raises
- `PlcException` - If command fails

### Example
```python
# Enable Y10 (Force ON)
client.control_discrete(0x59, 10, mplc.ACTION_ENABLE)

# Disable Y10 (Force OFF)
client.control_discrete(0x59, 10, mplc.ACTION_DISABLE)
```

### Related Functions
- [`read_enable_status()`](#read_enable_status) - Read enable status

---
### `read_enable_status()`
```python
def read_enable_status(device_type: int, start_address: int, count: int) -> List[bool]
```

### Purpose
- Reads the `ENABLE/DISABLE` status of discrete points.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `device_type`    | `int`                      | Device type code                     |
| `start_address`  | `int`                      | Starting address                     |
| `count`          | `int`                      | Number of points (1-256)             |

### Return Value
- `List[bool]` - Enable status (True=ENABLED, False=DISABLED)

### Raises
- `PlcException` - If read fails

### Example
```python
enabled = client.read_enable_status(0x59, 0, 8)  # Y0-Y7
for i, en in enumerate(enabled):
    print(f"Y{i}: {'ENABLED' if en else 'DISABLED'}")
```

### Related Functions
- [`control_discrete()`](#control_discrete) - Control enable/disable

---

## Typed Operations (Device Type + Address)
### `read_bit()`
```python
def read_bit(type: ExtendedDeviceType, address: int) -> bool
```

### Purpose
- Reads a bit value from any bit device type using ExtendedDeviceType.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |

### Return Value
- `bool` - True if ON, False if OFF

### Raises
- `PlcException` - If read fails

### Example
```python
x0 = client.read_bit(mplc.ExtendedDeviceType.X, 0)
y10 = client.read_bit(mplc.ExtendedDeviceType.Y, 10)
m100 = client.read_bit(mplc.ExtendedDeviceType.M, 100)
```
### Related Functions
- [`write_bit()`](#write_bit) - Write bit

---
### `write_bit()`
```python
def write_bit(type: ExtendedDeviceType, address: int, value: bool) -> None
```

### Purpose
- Writes a bit value to any writable bit device type using ExtendedDeviceType.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |
| `value`          | `bool`                     | True=ON, False=OFF                   |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_bit(mplc.ExtendedDeviceType.Y, 10, True)    # Y10 = ON
client.write_bit(mplc.ExtendedDeviceType.M, 100, False)  # M100 = OFF
```

### Related Functions
-[`read_bit()`](#read_bit) - Read bit

---

### `read_uint16()`
```python
# Typed overload
def read_uint16(type: ExtendedDeviceType, address: int) -> int

# String overload (equivalent to read_uint16_str)
def read_uint16(address: str) -> int
```

### Purpose
- Reads a 16-bit unsigned value from any 16-bit device type.

### Parameters (typed overload)
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |

### Parameters (string overload)
| Parameter	| Type	    | Description| 
|------------|------------|---------------|
| `address`	    | `str`	        | String address (e.g. "D100")| 

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### Example
```python
d100  = client.read_uint16(mplc.ExtendedDeviceType.D, 100)
ws100 = client.read_uint16(mplc.ExtendedDeviceType.WS, 100)
rt50  = client.read_uint16(mplc.ExtendedDeviceType.RT, 50)
d200  = client.read_uint16("D200")   # string overload
```

### Related Functions
- [`write_uint16()`](#write_uint16) - Write 16-bit

---
### `write_uint16()`
```python
# Typed overload
def write_uint16(type: ExtendedDeviceType, address: int, value: int) -> None

# String overload (equivalent to write_uint16_str)
def write_uint16(address: str, value: int) -> None
```

### Purpose
- Writes a 16-bit unsigned value to any writable 16-bit device type.

### Parameters  (typed overload)
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |
| `value`          | `int`                      | Value to write (0-65535)             |

### Parameters (string overload)
|   Parameter	|   Type	|Description|
|---------------|-----------|-------------|
|   `address`	    |   `str`  |String address|
|   `value`	    |   `int`	    |Value to write|

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_uint16(mplc.ExtendedDeviceType.D, 200, 12345)
client.write_uint16(mplc.ExtendedDeviceType.WS, 200, 5678)
client.write_uint16("D300", 4321)
```

### Related Functions
-[`read_uint16()`](#read_uint16) - Read 16-bit

---

### `read_uint32()`
```python
# Typed overload
def read_uint32(type: ExtendedDeviceType, address: int) -> int

# String overload (equivalent to read_uint32_str)
def read_uint32(address: str) -> int
```

### Purpose
- Reads a 32-bit unsigned value from any 32-bit device type.

### Parameters (typed overload)
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |

### Parameters (string overload)
|   Parameter	|Type	|Description|
|---------------|-------|-------------|
|   address	    |str	|String address|

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### **Behaviour note — ASCII wire semantics**
On the ASCII build, `read_uint32()` uses `CMD 46H` with `NUM=01` on the literal `DDn/DRn/DFn` address (one 32-bit element = 8 hex chars). The binary build uses `NUM=02` (two 16-bit word reads, combined high-word-first). Both paths produce identical results — handled transparently by the C library.

### Example
```python
dd100 = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
dr200 = client.read_uint32(mplc.ExtendedDeviceType.DR, 200)
d     = client.read_uint32("DD300")
```

### Related Functions
- [`write_uint32()`](#write_uint32) - Write 32-bit

---

### `write_uint32()`
```python
# Typed overload
def write_uint32(type: ExtendedDeviceType, address: int, value: int) -> None

# String overload (equivalent to write_uint32_str)
def write_uint32(address: str, value: int) -> None
```

### Purpose
- Writes a 32-bit unsigned value to any writable 32-bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |
| `value`          | `int`                      | Value to write                       |

### Raises
- `PlcException` - If write fails

### **Behaviour note — ASCII wire semantics**
Same as `read_uint32()` — internal ASCII NUM=01 + 8 hex chars; binary NUM=02 + 4 bytes.

### Example
```python
client.write_uint32(mplc.ExtendedDeviceType.DD, 300, 0x12345678)
client.write_uint32(mplc.ExtendedDeviceType.DR, 400, 0xAABBCCDD)
```

### Related Functions
- [`read_uint32()`](#read_uint32) - Read 32-bit

---
### `read_float()`
```python
def read_float(type: ExtendedDeviceType, address: int) -> float
```

### Purpose
- Reads an IEEE 754 float value from any 32-bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |

### Return Value
- `float` - Read float value

### Raises
- `PlcException` - If read fails

### Example
```python
# Most common use case - DR as float
pressure = client.read_float(mplc.ExtendedDeviceType.DR, 100)
temperature = client.read_float(mplc.ExtendedDeviceType.DD, 200)

print(f"Pressure = {pressure:.2f} kPa")
```

### Related Functions
- [`write_float()`](#write_float) - Write float
- [`read_uint32()`](#read_uint32) - Read raw 32-bit

---
### `write_float()`
```python
def write_float(type: ExtendedDeviceType, address: int, value: float) -> None
```

### Purpose
- Writes an IEEE 754 float value to any writable 32-bit device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `type`           | `ExtendedDeviceType`       | Device type                          |
| `address`        | `int`                      | Device address                       |
| `value`          | `float`                    | Float value to write                 |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_float(mplc.ExtendedDeviceType.DR, 200, 123.456)
client.write_float(mplc.ExtendedDeviceType.DD, 300, 3.14159)
```

### Related Functions
- [`read_float()`](#read_float) - Read float

---

## Type-Safe Operations (PlcValue)
### `read_typed()`
```python
def read_typed(address: str) -> PlcValue
```

### urpose
- Reads a value from any device type and returns it as a type-safe PlcValue.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `str`                      | String address                       |

### Return Value
- `PlcValue` - Type-safe value union

### Raises
- `PlcException` - If read fails

### Example
```python
value = client.read_typed("D100")
if value.is_word():
    print(f"D100 = {value.as_word()}")

float_value = client.read_typed("DR100")
if value.is_float():
    print(f"DR100 = {float_value.as_float():.6f}")
```

### Related Functions
- [`write_typed()`](#write_typed) - Write PlcValue
----

### `write_typed()`
```python
def write_typed(address: str, value: PlcValue) -> None
```

### Purpose
- Writes a type-safe PlcValue to any device type.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `str`                      | String address                       |
| `value`          | `PlcValue`                 | Type-safe value to write             |

### Raises
- `PlcException` - If write fails

### Example
```python
# Write WORD to D100
client.write_typed("D100", mplc.PlcValue(12345))

# Write FLOAT to DR200
client.write_typed("DR200", mplc.PlcValue(123.456))

# Write BIT to Y10
client.write_typed("Y10", mplc.PlcValue(True))
```

### Related Functions
- [`read_typed()`](#read_typed) - Read PlcValue

---

## String Address Operations
### `read()`
```python
def read(address: str) -> int
```

### Purpose
- Reads a value from any device type using a string address.

### Parameters
 Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `str`                      | String address (e.g., "D100")        |

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### Example
```python
d100 = client.read("D100")
ws100 = client.read("WS100")
dd100 = client.read("DD100")
rt50 = client.read("RT50")
```

### Related Functions
-[`write()`](#write) - Write via string address
-[`read_multiple()`](#read_multiple) - Batch read

---
### `write()`
```python
def write(address: str, value: int) -> None
```

### Purpose
- Writes a value to any device type using a string address.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `str`                      | String address                       |
| `value`          | `int`                      | Value to write                       |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write("D100", 12345)
client.write("WS100", 5678)
client.write("DD100", 0x12345678)
```

### Related Functions
- [`read()`](#read) - Read via string address
- [`write_multiple()`](#write_multiple) - Batch write

---
### `read_multiple()`
```python
def read_multiple(addresses: List[str]) -> List[int]
```

### Purpose
- Batch reads multiple values from different device types using string addresses.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `addresses`      | `List[str]`                | List of string addresses             |

### Return Value
List[int] - List of read values

### Raises
- `PlcException` - If read fails

### Example
```python
addresses = ["D100", "D200", "WS100", "DD100"]
values = client.read_multiple(addresses)

for addr, val in zip(addresses, values):
    print(f"{addr} = {val}")
```

### Related Functions
- [`write_multiple()`](#write_multiple) - Batch write

---

### `write_multiple()`
```python
def write_multiple(addresses: List[str], values: List[int]) -> None
```

### Purpose
- Batch writes multiple values to different device types using string addresses.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `addresses`      | `List[str]`                | List of string addresses             |
| `values`         | `List[int]`                | List of values to write              |

### Raises
- `PlcException` - If write fails or address/value count mismatch

### Example
```python
addresses = ["D300", "D301", "D302"]
values = [111, 222, 333]

client.write_multiple(addresses, values)
print("All values written!")
```

### Related Functions
- [`read_multiple()`](#read_multiple) - Batch read

---

## Convenience String Methods
### `read_uint16_str()`
```python
def read_uint16_str(address: str) -> int
```

### Purpose
- Reads a 16-bit unsigned value from any device type using a string address.

### Parameters
| Parameter        | Type                       | Description                          |
|------------------|----------------------------|--------------------------------------|
| `address`        | `str`                      | String address                       |

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### Example
```python
d100 = client.read_uint16_str("D100")
ws100 = client.read_uint16_str("WS100")
```

### Related Functions
- [`write_uint16_str()`](#write_uint16_str) - Write 16-bit via string

---

### `write_uint16_str()`
```python
def write_uint16_str(address: str, value: int) -> None
```

### Purpose
- Writes a 16-bit unsigned value to any device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address                       |
| `value`          | `int`      | Value to write (0-65535)             

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_uint16_str("D200", 12345)
client.write_uint16_str("WS200", 5678)
```

### Related Functions
- [`read_uint16_str()`](#read_uint16_str) - Read 16-bit via string

---

### `read_uint32_str()`
```python
def read_uint32_str(address: str) -> int
```

### Purpose
- Reads a 32-bit unsigned value from any device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address                       |

### Return Value
- `int` - Read value

### Raises
- `PlcException` - If read fails

### Example
```python
dd100 = client.read_uint32_str("DD100")
dr200 = client.read_uint32_str("DR200")
```

### Related Functions
- [`write_uint32_str()`](#write_uint32_str) - Write 32-bit via string

---
### `write_uint32_str()`
```python
def write_uint32_str(address: str, value: int) -> None
```

### Purpose
- Writes a 32-bit unsigned value to any device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address                       |
| `value`          | `int`      | Value to write                       |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_uint32_str("DD300", 0x12345678)
client.write_uint32_str("DR400", 0xAABBCCDD)
```

### Related Functions
- [`read_uint32_str()`](#read_uint32_str) - Read 32-bit via string

---

### `read_float_str()`
```python
def read_float_str(address: str) -> float
```
### Purpose
- Reads an IEEE 754 float value from any 32-bit device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address (e.g., "DR100")       |

### Return Value
- `float` - Read float value

### Raises
- `PlcException` - If read fails

### Example
```python
# Most common use case - DR as float
pressure = client.read_float_str("DR100")
temperature = client.read_float_str("DD200")

print(f"Pressure = {pressure:.2f} kPa")
```

### Related Functions
- [`write_float_str()`](#write_float_str) - Write float via string

---
### `write_float_str()`
```python
def write_float_str(address: str, value: float) -> None
```

### Purpose
- Writes an `IEEE 754` float value to any writable 32-bit device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address                       |
| `value`          | `float`    | Float value to write                 |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_float_str("DR200", 123.456)
client.write_float_str("DD300", 3.14159)
client.write_float_str("DF400", -987.654)
```

### Related Functions
- [`read_float_str()`](#read_float_str) - Read float via string

---

### `read_bit_str()`
```python
def read_bit_str(address: str) -> bool
```

### Purpose
- Reads a bit value from any bit device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address (e.g., "X0", "Y10")   |

### Return Value
- `bool` - True if ON, False if OFF

### Raises
- `PlcException` - If read fails

### Example
```python
x0 = client.read_bit_str("X0")
y10 = client.read_bit_str("Y10")
m100 = client.read_bit_str("M100")

print(f"X0 = {'ON' if x0 else 'OFF'}")
```

### Related Functions
- [`write_bit_str()`](#write_bit_str) - Write bit via string

---
### `write_bit_str()`
```python
def write_bit_str(address: str, value: bool) -> None
```

### Purpose
- Writes a bit value to any writable bit device type using a string address.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `str`      | String address                       |
| `value`          | `bool`     | True=ON, False=OFF                   |

### Raises
- `PlcException` - If write fails

### Example
```python
client.write_bit_str("Y10", True)    # Y10 = ON
client.write_bit_str("M100", False)  # M100 = OFF
```

### Related Functions
- [`read_bit_str()`](#read_bit_str) - Read bit via string

---

## Subscriptions
### `subscribe_register()`
```python
def subscribe_register(address: int, callback: Callable, interval_ms: int = 1000) -> int
```

### Purpose
- Subscribes to a `D` register for change notifications. A background thread polls the register at the specified interval.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `address`        | `int`      | D register address                   |
| `callback`       | `Callable` | Callback function (address, value)   |
| `interval_ms`    | `int`      | Polling interval in milliseconds     |

### Return Value
- `int` - Handle for unsubscribe

### Raises
- `PlcException` - If subscription fails

### Example
```python
def on_change(addr, value):
    print(f"{addr} changed to: {value}")

handle = client.subscribe_register(100, on_change, 500)
```

### Related Functions
- [`subscribe_discrete()`](#subscribe_discrete) - Subscribe to bit
- [`unsubscribe()`](#unsubscribe) - Unsubscribe

---
### `subscribe_discrete()`
```python
def subscribe_discrete(device_type: int, address: int, callback: Callable, interval_ms: int = 1000) -> int
```

### Purpose
- Subscribes to a bit device for change notifications.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `device_type`    | `int`      | Device type code                     |
| `address`        | `int`      | Device address                       |
| `callback`       | `Callable` | Callback function (address, value)   |
| `interval_ms`    | `int`      | Polling interval in milliseconds     |

### Return Value
- `int` - Handle for unsubscribe

### Raises
- `PlcException` - If subscription fails

### Example
```python
def on_change(addr, value):
    print(f"{addr} changed to: {'ON' if value else 'OFF'}")

handle = client.subscribe_discrete(0x59, 10, on_change, 250)
```

### Related Functions
- [`subscribe_register()`](#subscribe_register) - Subscribe to register
- [`unsubscribe()`](#unsubscribe) - Unsubscribe

---
### `unsubscribe()`
```python
def unsubscribe(handle: int) -> None
```

### Purpose
- Unsubscribes from a subscription, stopping the polling thread.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `handle`         | `int`      | Handle from subscription             |

### Example
```python
client.unsubscribe(handle)
```

### Related Functions
- [`unsubscribe_all()`](#unsubscribe_all) - Unsubscribe from all
---

### `unsubscribe_all()`
```python
def unsubscribe_all() -> None
```

### Purpose
- Unsubscribes from all active subscriptions.

### Parameters
- None.

### Example
```python
client.unsubscribe_all()  # Clean up all subscriptions
```

### Related Functions
- [`unsubscribe()`](#unsubscribe) - Unsubscribe single

---

## Callbacks
### `set_connection_callback()`
```python
def set_connection_callback(callback: Callable) -> None
```

### Purpose
- Sets a callback for connection status changes.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `callback`       | `Callable` | Callback function (connected, message)|

### Example
```python
def on_connection(connected, message):
    status = "Connected" if connected else "Disconnected"
    print(f"[Connection] {status}: {message}")

client.set_connection_callback(on_connection)
```

### Related Functions
- [`set_error_callback()`](#set_error_callback) - Set error callback
---

### `set_error_callback()`
```python
def set_error_callback(callback: Callable) -> None
```

### Purpose
- Sets a callback for error events.

### Parameters

| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `callback`       | `Callable` | Callback function (error_code, message)|

### Example
```python
def on_error(error_code, message):
    print(f"[Error] Code {error_code}: {message}")

client.set_error_callback(on_error)
```

### Related Functions
- [`set_connection_callback()`](#set_connection_callback) - Set connection callback

---

## Diagnostics & Configuration
### loopback_test()
```python
def loopback_test(data: bytes) -> bytes
```

### Purpose
- Performs a loopback test - PLC echoes back the sent data.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `data`           | `bytes`    | Data to send                         |

### Return Value
- `bytes` - Echoed data from PLC

### Raises
- `PlcException` - If test fails

> **Notes**
In the ASCII build the echoed bytes are the payload between `frame[5]` and `frame[N-3]` (no ERR byte in the loopback response). In the binary build, the payload after the standard frame header.

### Example
```python
response = client.loopback_test(b"Hello PLC!")
if response == b"Hello PLC!":
    print("Loopback PASSED!")
```
---

### `get_last_error()`
```python
def get_last_error() -> str
```

### Purpose
- Returns the last error message.

### Parameters
- None.

### Return Value
- `str` - Error message

### Example
```python
try:
    client.read_register(100)
except mplc.PlcException:
    print(f"Error: {client.get_last_error()}")
```

----

### `set_timeout()`
```python
def set_timeout(timeout_ms: int) -> None
```

### Purpose
- Sets the timeout for communication operations.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `timeout_ms`     | `int`      | Timeout in milliseconds              |

### Example
```python
client.set_timeout(5000)  # 5 second timeout
```
---

###  `set_retry_count()`
```python
def set_retry_count(retry_count: int) -> None
```

### Purpose
- Sets the number of retry attempts for failed operations.

### Parameters
| Parameter        | Type       | Description                          |
|------------------|------------|--------------------------------------|
| `retry_count`    | `int`      | Number of retries                    |

### Example
```python
client.set_retry_count(5)  # 5 retry attempts
```

### Usage Example
```python
import mplc
import time

def on_change(address, value):
    print(f"{address} changed to: {value}")

# Identify the build
print(f"SDK built for: {mplc.PROTOCOL_NAME}")
print(f"Python binding version: {mplc.__version__}")

# Create client
client = mplc.Client()

# Connect via Ethernet (binary build)
params = mplc.ConnectionParams()
params.ip_address = "192.168.2.4"
params.port = 501
params.timeout_ms = 3000

try:
    client.connect(params)
    print(f"Connected — active protocol: {client.protocol_name()}")

    # Read D100
    d100 = client.read_register(100)
    print(f"D100 = {d100}")

    # Write to D200
    client.write_register(200, 12345)
    print("D200 = 12345 written")

    # Read float from DR100
    pressure = client.read_float(mplc.ExtendedDeviceType.DR, 100)
    print(f"Pressure = {pressure:.2f} kPa")

    # Subscribe with callback
    handle = client.subscribe_register(100, on_change, 500)

    time.sleep(5)
    client.unsubscribe(handle)

    client.disconnect()

except mplc.PlcException as e:
    print(f"PLC Error: {e}")
```
---
### Complete Usage Example — ASCII (COMBINED build only)
```python
import mplc
import time

# Only in COMBINED builds — protocol can be selected at runtime
client = mplc.Client()
client.set_protocol(mplc.ProtocolType.ASCII)

# Serial to a FBs-Series PLC
client.connect_serial("COM7", baud_rate=9600, data_bits=7,
                      stop_bits=1, parity='E', station_id=1,
                      timeout_ms=3000,
                      protocol=mplc.ProtocolType.ASCII)

try:
    # Read WS96 (aligned start for ASCII stride 8)
    values = client.read_registers_ex(mplc.ExtendedDeviceType.WS, 96, 5)
    for i, v in enumerate(values):
        print(f"WS{96+i} = {v}")

    # Write a 32-bit value to DD
    client.write_uint32(mplc.ExtendedDeviceType.DD, 100, 0x12345678)
    back = client.read_uint32(mplc.ExtendedDeviceType.DD, 100)
    print(f"DD100 round-trip: 0x{back:08X}")

    # Loopback
    echo = client.loopback_test(b"ABCDEFG")
    assert echo == b"ABCDEFG", "Loopback failed!"

finally:
    client.disconnect()
```
---

## Exceptions
### `PlcException`
```python
try:
    client.read_register(100)
except mplc.PlcException as e:
    print(f"PLC Error: {e}")
```
All PLC operations raise `mplc.PlcException` on failure. The exception message is the same string returned by `get_last_error()`.

---
### Build Modes and Command Line
- The Python extension module `(mplc.pyd)` is compiled from `mplc_bindings.cpp` and inherits its build mode from the C client library.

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

The extension module lands in `build-<mode>/python/mplc.pyd`. Import it by adding the appropriate folder to `PYTHONPATH`:

```powershell
$env:PYTHONPATH = "C:\Program Files\MPlcSDK_Binary_V1.2.0\python"
python -c "import mplc; print(mplc.__version__)"
```

#### Detecting the build mode from Python
```python
import mplc

# Always available
print(mplc.PROTOCOL_NAME)          # "Binary (M Series)" | "ASCII (FBs Series)" | "Binary + ASCII (Combined)"

# Available only in COMBINED builds
if hasattr(mplc, "ProtocolType"):
    print("Runtime protocol selection: YES")
else:
    print("Runtime protocol selection: NO")
```

## Version 
Version: 1.2.0 | Last Updated: 2026-11-04