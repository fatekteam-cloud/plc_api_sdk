# 4. API Reference

Everything in this chapter is declared in `plc_client_binary.h` (C) and
`MPlcClient.hpp` (C++). Both are always available; pick whichever suits your
codebase.

!!! note "Conventions"
    * C functions return `0` on success and non-zero on failure, unless stated
      otherwise. On failure use `plc_client_get_last_error_string()`.
    * C++ methods throw `MPlc::PlcException` on failure.
    * "16-bit device" means `D`, `R`, `F`, `WX`, `WY`, `WM`, `WS`, `WT`, `WC`,
      `RT`, `RC`. "32-bit device" means `DD`, `DR`, `DF`, `DWX`, `DWY`, `DWM`,
      `DWS`, `DWT`, `DWC`, `DRT`, `DRC`.

## 4.1 Device types and address ranges

### Bit devices

| Prefix | Constant | Description | Range |
|---|---|---|---|
| `X` | `DEVICE_TYPE_X` (`0x58`) | Digital input | 0 – 1023 |
| `Y` | `DEVICE_TYPE_Y` (`0x59`) | Digital output | 0 – 1023 |
| `M` | `DEVICE_TYPE_M` (`0x4D`) | Internal relay | 0 – 25599 |
| `S` | `DEVICE_TYPE_S` (`0x53`) | Step relay | 0 – 3103 |
| `T` | `DEVICE_TYPE_T` (`0x54`) | Timer contact | 0 – 1023 |
| `C` | `DEVICE_TYPE_C` (`0x43`) | Counter contact | 0 – 1279 |

### 16-bit register devices

| Prefix | Constant | Description | Range |
|---|---|---|---|
| `D` | `DEVICE_TYPE_D` (`0x44`) | Data register | 0 – 7999 |
| `R` | `DEVICE_TYPE_R` (`0x52`) | Register | 0 – 47319 |
| `F` | `DEVICE_TYPE_F` (`0x46`) | File register | 0 – 32767 |
| `WX` | `DEVICE_TYPE_WX` (`0x5758`) | Word input | 0 – 1008, ×16 |
| `WY` | `DEVICE_TYPE_WY` (`0x5759`) | Word output | 0 – 1008, ×16 |
| `WM` | `DEVICE_TYPE_WM` (`0x574D`) | Word internal relay | 0 – 25584, ×16 |
| `WS` | `DEVICE_TYPE_WS` (`0x5753`) | Word step | 0 – 3088, ×16 |
| `WT` | `DEVICE_TYPE_WT` (`0x5754`) | Word timer | 0 – 1008, ×16 |
| `WC` | `DEVICE_TYPE_WC` (`0x5743`) | Word counter | 0 – 1264, ×16 |
| `RT` | `DEVICE_TYPE_RT` (`0x5254`) | Retentive timer | 0 – 1024 |
| `RC` | `DEVICE_TYPE_RC` (`0x5243`) | Retentive counter | 0 – 1024 |

### 32-bit (double word) devices

| Prefix | Constant | Range | Alignment |
|---|---|---|---|
| `DD` | `DEVICE_TYPE_DD` (`0x4444`) | 0 – 7998 | ×2 |
| `DR` | `DEVICE_TYPE_DR` (`0x4452`) | 0 – 47318 | ×2 |
| `DF` | `DEVICE_TYPE_DF` (`0x4446`) | 0 – 32766 | ×2 |
| `DWX` | `DEVICE_TYPE_DWX` (`0x445758`) | 0 – 992 | ×32 |
| `DWY` | `DEVICE_TYPE_DWY` (`0x445759`) | 0 – 992 | ×32 |
| `DWM` | `DEVICE_TYPE_DWM` (`0x44574D`) | 0 – 25568 | ×32 |
| `DWS` | `DEVICE_TYPE_DWS` (`0x445753`) | 0 – 3072 | ×32 |
| `DWT` | `DEVICE_TYPE_DWT` (`0x445754`) | 0 – 992 | ×32 |
| `DWC` | `DEVICE_TYPE_DWC` (`0x445743`) | 0 – 1248 | ×32 |
| `DRT` | `DEVICE_TYPE_DRT` (`0x445254`) | 0 – 1022 | ×2 |
| `DRC` | `DEVICE_TYPE_DRC` (`0x445243`) | 0 – 254 | ×2 |

!!! warning "Address alignment is enforced"
    A 32-bit device occupies two consecutive 16-bit words, so its address must
    start on an even word (`DR0`, `DR2`, `DR4` …). The PLC itself accepts an odd
    address and silently returns the pair that *contains* it, so `DR1` and `DR2`
    read overlapping data - a write through `DR1` lands in `DR2`'s low word.
    The library therefore rejects unaligned addresses before sending.

    `WX`/`WY`/`WM`/`WS`/`WT`/`WC` address a *group* of 16 bit devices and
    `DWX`/`DWY`/`DWM`/`DWS`/`DWT`/`DWC` a group of 32, so they require a
    multiple of 16 and 32 respectively. The PLC also accepts an unaligned
    address here and returns the containing group, which reads or writes the
    wrong bits.

    Ranges come from the WinProladder "Discrete & Register Allocation" dialog
    for the target CPU and were verified against an M-series PLC.

!!! note "Ranges are per CPU model"
    `get_device_type_max_address()` reports the limit this build enforces. Two
    hardware caveats found on the bench unit (192.168.0.9):

    * `DRC` is listed as 0–1278 in the allocation dialog but the CPU answers
      `0x0A` (illegal address) from `DRC256` up; this build enforces 0–254.
    * `R` is not contiguous. The bench CPU rejects `R17156`–`R17407`,
      `R17920`–`R18175`, `R19712`–`R19967`, `R20992`–`R21503`,
      `R21508`–`R21759` and `R22272`–`R23039`. The parser keeps `R` contiguous
      because the holes are a property of the CPU's memory map, not of the
      address syntax; the PLC reports them as `0x0A` / `0x04` and the library
      surfaces that as `PlcException`.

!!! danger "Type-code aliasing: R17152–17155 and R21504–21507"
    The Binary protocol encodes a device type as that device's ASCII letters:
    `R` is `0x52`, `RC` is `0x52 0x43`, `RT` is `0x52 0x54`. The address follows
    as two big-endian bytes, so reading `R17152` sends `01 52 43 00`. The PLC
    parses the type by consuming bytes until it has a known code, so it takes the
    `0x43` as the second half of `RC` and shifts the address by one byte: the
    remaining `0x00` and the frame's CRC low byte become the address.

    Measured on the bench CPU:

    | Request | Parsed as | PLC answer |
    |---|---|---|
    | `R17152` (`01 52 43 00`) | `RC63` (CRC low byte = `0x3F`) | `0x00` — **wrong data** |
    | `R17153` (`01 52 43 01`) | `RC510` | `0x00` — **wrong data** |
    | `R17156` (`01 52 43 04`) | `RC1086`, out of range | `0x0A` |
    | `R21504` (`01 52 54 00`) | `RT<CRC low byte>` | `0x00` — **wrong data** |
    | `R17920` (`01 52 46 00`) | no `RF` type exists | `0x04` |

    Only high bytes that complete a **real** two-letter code are dangerous. For
    `R` those are `0x43` (`C` → `RC`) and `0x54` (`T` → `RT`), which is why
    exactly those two pages return `0x00` with data from another device while the
    other eight letter pages are cleanly rejected. The same pattern shows up in
    `F` and `DF` (2,560 and 1,280 blocked addresses respectively, both
    `10 × 256/stride`), but there is no `F?` type so those are all `0x04`.

    `parse_plc_address()` rejects these addresses client side, derived from the
    device table rather than hard-coded, so a caller gets a clear error instead of
    a plausible value from the wrong register.

### Parsing addresses in C

```c
#include "address_parser.h"

ParsedAddress pa;
if (parse_plc_address("DD100", &pa) == 0 && pa.isValid) {
    printf("type=0x%X addr=%u bit=%d\n", pa.deviceType, pa.address, pa.isBitDevice);
} else {
    printf("bad address: %s\n", pa.errorMsg);
}
```

| Function | Purpose |
|---|---|
| `parse_plc_address(str, &result)` | Split `"DD100"` into device type, numeric address, bit/word flag |
| `is_valid_plc_address(str)` | Quick syntax check, no struct needed |
| `get_device_type_name(type)` | `0x4444` → `"DD"` |
| `is_32bit_device_type(type)` | `true` for `DD`, `DR`, `DF`, `DW*`, `DRT`, `DRC` |
| `get_device_type_alignment(type)` | `1`, `2`, `16` or `32` |
| `get_device_type_max_address(type)` | Highest address the build accepts |

`ParsedAddress` carries `deviceType`, `address`, `isBitDevice`, `is32Bit`,
`isValid` and `errorMsg`. Every rejection path fills `errorMsg` with a message
that names the offending address and the rule it broke, so it can be shown to
the user directly:

```
Address 8000 out of range for D (valid: 0-7999)
Address DR3 is not aligned: DR requires a multiple of 2 (e.g. DR0, DR2 ...)
'D' has no address number after 'D'
```

The C++ wrapper's `Client::parseAddress()` and the C layer's
`plc_client_read*`/`write*` string entry points both delegate to
`parse_plc_address()`, so the syntax has exactly one implementation per
protocol. A malformed address raises `MPlc::PlcException` from C++ and sets the
client error from C.

## 4.2 Client lifecycle (C)

```c
PlcClient* plc_client_create(void);
void       plc_client_destroy(PlcClient* client);
```

| Function | Notes |
|---|---|
| `plc_client_create` | Returns `NULL` only on allocation failure |
| `plc_client_destroy` | Disconnects if still connected, frees everything. Do not use the handle afterwards |

## 4.3 Connecting

### `plc_client_connect`

```c
int plc_client_connect(PlcClient* client, const ConnectionParams* params);
```

`ConnectionParams` (Ethernet-oriented, kept for compatibility):

| Field | Type | Meaning |
|---|---|---|
| `ipAddress` | `char*` | PLC IP address |
| `port` | `int` | TCP port (M-Series default 501) |
| `timeoutMs` | `int` | Per-request timeout |
| `retryCount` | `int` | Retries before giving up |
| `stationId` | `uint8_t` | PLC station number |

### `plc_client_connect_ex`

```c
int plc_client_connect_ex(PlcClient* client, const ExtendedConnectionParams* params);
```

`ExtendedConnectionParams` supports Ethernet, serial and USB:

| Field | Type | Meaning |
|---|---|---|
| `type` | `ConnectionType` | `CONNECTION_ETHERNET`, `CONNECTION_SERIAL`, `CONNECTION_USB` |
| `connection.ethernet.ipAddress` | `char*` | Ethernet only |
| `connection.ethernet.port` | `int` | Ethernet only |
| `connection.serial.portName` | `char[16]` | `"COM3"` |
| `connection.serial.baudRate` | `int` | e.g. 9600 |
| `connection.serial.dataBits` | `int` | 7 or 8 |
| `connection.serial.stopBits` | `int` | 1 or 2 |
| `connection.serial.parity` | `char` | `'N'`, `'E'`, `'O'` |
| `timeoutMs` | `int` | Per-request timeout |
| `retryCount` | `int` | Retries |
| `stationId` | `uint8_t` | PLC station number |

Zero-initialise the struct (`memset`) before filling it in — the serial
sub-struct has a fixed-size char array and leaving it uninitialised can produce
a garbage port name.

### Primitive connect helpers

```c
int plc_client_connect_ethernet(PlcClient* client, const char* ipAddress,
                                int port, uint8_t stationId, int timeoutMs);

int plc_client_connect_serial(PlcClient* client, const char* portName,
                              int baudRate, int dataBits, int stopBits,
                              char parity, uint8_t stationId, int timeoutMs);
```

Same effect as the struct forms, no struct to fill in.

### Disconnect and state

```c
void plc_client_disconnect(PlcClient* client);
int  plc_client_is_connected(PlcClient* client);   /* 1 = connected, 0 = not */
```

`plc_client_disconnect` is safe to call when already disconnected.

## 4.4 Register operations

### Legacy 16-bit-only forms

```c
int plc_client_read_register (PlcClient* c, uint16_t address, uint16_t* value);
int plc_client_write_register(PlcClient* c, uint16_t address, uint16_t value);
int plc_client_read_registers (PlcClient* c, uint16_t start, uint16_t count,
                               uint16_t* values);
int plc_client_write_registers(PlcClient* c, uint16_t start, uint16_t count,
                               const uint16_t* values);
```

These always target `D` registers and exist for older code. New code should use
the `_ex` variants, which take an explicit device type.

### 16-bit with explicit device type

```c
int plc_client_read_register_ex (PlcClient* c, uint32_t deviceType,
                                 uint16_t address, uint16_t* value);
int plc_client_write_register_ex(PlcClient* c, uint32_t deviceType,
                                 uint16_t address, uint16_t value);
int plc_client_read_registers_ex (PlcClient* c, uint32_t deviceType,
                                  uint16_t start, uint16_t count, uint16_t* values);
int plc_client_write_registers_ex(PlcClient* c, uint32_t deviceType,
                                  uint16_t start, uint16_t count,
                                  const uint16_t* values);
```

`deviceType` is one of the `DEVICE_TYPE_*` constants (or the numeric value of
`MPlc::ExtendedDeviceType`).

```c
uint16_t d100;
plc_client_read_register_ex(client, DEVICE_TYPE_D, 100, &d100);

uint16_t block[8];
plc_client_read_registers_ex(client, DEVICE_TYPE_D, 100, 8, block);
```

### 32-bit with explicit device type

```c
int plc_client_read_register_32 (PlcClient* c, uint32_t deviceType,
                                 uint16_t address, uint32_t* value);
int plc_client_write_register_32(PlcClient* c, uint32_t deviceType,
                                 uint16_t address, uint32_t value);
int plc_client_read_registers_32 (PlcClient* c, uint32_t deviceType,
                                  uint16_t start, uint16_t count, uint32_t* values);
int plc_client_write_registers_32(PlcClient* c, uint32_t deviceType,
                                  uint16_t start, uint16_t count,
                                  const uint32_t* values);
```

`count` is the number of **32-bit** values, not the number of words.

```c
uint32_t dd[4];
plc_client_read_registers_32(client, DEVICE_TYPE_DD, 100, 4, dd);
```

### String-address forms

```c
int plc_client_read_string (PlcClient* c, const char* address, uint32_t* value);
int plc_client_write_string(PlcClient* c, const char* address, uint32_t value);
```

The address is parsed at call time; the width is chosen from the device type
(16-bit device → one word, 32-bit device → two words, bit device → one bit
reported as 0/1). This is the most convenient API and the one the examples use.

```c
uint32_t v;
plc_client_read_string(client, "DD100", &v);   /* reads 32 bits */
plc_client_read_string(client, "M0",    &v);   /* v = 0 or 1 */
```

### Multiple arbitrary addresses

```c
int plc_client_read_multiple_string (PlcClient* c, const char** addresses,
                                     int count, uint32_t* values);
int plc_client_write_multiple_string(PlcClient* c, const char** addresses,
                                     const uint32_t* values, int count);
```

`count` must be between 1 and 64. Each address is read with its own request, so
this is a convenience wrapper rather than a single frame.

## 4.5 Discrete (bit) operations

```c
int plc_client_read_discrete_single (PlcClient* c, uint8_t deviceType,
                                     uint16_t address, uint8_t* value);
int plc_client_write_discrete_single(PlcClient* c, uint8_t deviceType,
                                     uint16_t address, uint8_t value);
int plc_client_read_discrete_batch  (PlcClient* c, uint8_t deviceType,
                                     uint16_t start, uint16_t count,
                                     uint8_t* values);
int plc_client_write_discrete_batch (PlcClient* c, uint8_t deviceType,
                                     uint16_t start, uint16_t count,
                                     const uint8_t* values);
```

`values` holds one byte per point, each `0` or `1`.

```c
uint8_t m[16];
plc_client_read_discrete_batch(client, DEVICE_TYPE_M, 0, 16, m);

plc_client_write_discrete_single(client, DEVICE_TYPE_M, 0, 1);
```

### Enable / disable status

```c
int plc_client_read_enable_status(PlcClient* c, uint8_t deviceType,
                                  uint16_t start, uint16_t count,
                                  uint8_t* enabled);
```

Reports the PLC's enable/disable state per point — useful for diagnosing why a
write to an output has no effect.

## 4.6 Random (mixed) access

Read or write a list of arbitrary points of mixed types in a single exchange.

```c
typedef struct {
    uint32_t deviceType;
    uint16_t address;
    uint8_t  isBit;      /* 1 = bit device, 0 = register */
} RandomReadItem;

typedef struct {
    uint8_t  success;
    uint8_t  errorCode;
    uint32_t value;
} RandomReadResult;

typedef struct {
    uint32_t deviceType;
    uint16_t address;
    uint8_t  isBit;
    uint32_t value;
} RandomWriteItem;

int plc_client_random_read (PlcClient* c, const RandomReadItem* items,
                            uint16_t count, RandomReadResult* results);
int plc_client_random_write(PlcClient* c, const RandomWriteItem* items,
                            uint16_t count);
```

`random_read` returns per-item status in `results[i].success`, so a single bad
address does not fail the whole batch.

```c
RandomReadItem items[3] = {
    { DEVICE_TYPE_D,  100, 0 },
    { DEVICE_TYPE_M,  0,   1 },
    { DEVICE_TYPE_DD, 200, 0 },
};
RandomReadResult res[3];
if (plc_client_random_read(client, items, 3, res) == 0) {
    for (int i = 0; i < 3; ++i)
        printf("item %d: %s value=%u\n", i, res[i].success ? "ok" : "fail",
               res[i].value);
}
```

## 4.7 PLC control

### System status

```c
typedef struct {
    uint8_t isRunning;
    uint8_t batteryLow;
    uint8_t checksumError;
    uint8_t memoryCardPresent;
    uint8_t watchdogTimeout;
    uint8_t idSet;
    uint8_t emergencyStop;
    uint8_t reserved;
} PlcSystemStatus;

int plc_client_get_system_status(PlcClient* c, PlcSystemStatus* status);
```

```c
PlcSystemStatus st;
if (plc_client_get_system_status(client, &st) == 0) {
    printf("running=%d batteryLow=%d emergencyStop=%d\n",
           st.isRunning, st.batteryLow, st.emergencyStop);
}
```

### Run / stop

```c
int plc_client_set_run_stop(PlcClient* c, uint8_t run);   /* 1 = run, 0 = stop */
```

!!! danger "This changes PLC state"
    Stopping a PLC halts the user program and therefore the machine it
    controls. Only call it when the equipment is in a safe state.

### Forcing a discrete

```c
typedef enum {
    DISCRETE_DISABLE = 0x01,
    DISCRETE_ENABLE  = 0x02,
    DISCRETE_SET     = 0x03,
    DISCRETE_RESET   = 0x04
} DiscreteControlAction;

int plc_client_control_discrete(PlcClient* c, uint8_t deviceType,
                                uint16_t address, uint8_t action);
```

| Action | Effect |
|---|---|
| `DISCRETE_DISABLE` | Detach the point from the user program (force off) |
| `DISCRETE_ENABLE` | Re-attach the point to the user program |
| `DISCRETE_SET` | Force to 1 |
| `DISCRETE_RESET` | Force to 0 |

A point that stays `DISABLE`d keeps its forced value even after the program
writes to it. Re-enable it when you are done, or the PLC behaves oddly later.

## 4.8 Diagnostics

### Loopback

```c
int plc_client_loopback_test(PlcClient* c, const uint8_t* testData,
                             size_t dataLen, uint8_t* response,
                             size_t* responseLen);
```

Sends data and returns what came back. Useful to confirm the wiring and the
station ID before blaming your own logic.

```c
uint8_t  echo[64];
size_t   echoLen = sizeof(echo);
uint8_t  payload[] = { 0x01, 0x02, 0x03 };
if (plc_client_loopback_test(client, payload, sizeof(payload), echo, &echoLen) == 0)
    printf("loopback ok, %zu bytes\n", echoLen);
```

### Errors

```c
int         plc_client_get_last_error(PlcClient* c);          /* numeric */
const char* plc_client_get_last_error_string(PlcClient* c);   /* text */
```

The string is owned by the client — do not free it, and copy it if you need to
keep it across other calls.

### Protocol error codes

| Value | Constant | Meaning |
|---|---|---|
| `0x00` | `ERR_NO_ERROR` | Success |
| `0x02` | `ERR_ILLEGAL_VALUE` | Value out of range |
| `0x04` | `ERR_ILLEGAL_FORMAT` | Frame format rejected |
| `0x05` | `ERR_CHECKSUM_ERROR` | CRC mismatch |
| `0x06` | `ERR_ID_MISMATCH` | Station ID does not match |
| `0x07` | `ERR_SYNTAX_ERROR` | Command syntax rejected |
| `0x09` | `ERR_FUNCTION_NOT_SUPPORTED` | PLC does not support the command |
| `0x0A` | `ERR_ILLEGAL_ADDRESS` | Address out of range for this PLC |

```c
printf("%s\n", fatek_error_string(ERR_ILLEGAL_ADDRESS));   /* "Illegal address" */
```

## 4.9 Callbacks and tuning

```c
typedef void (*ConnectionCallback)(int connected, const char* message, void* userData);

void plc_client_set_connection_callback(PlcClient* c, ConnectionCallback cb, void* userData);
void plc_client_set_timeout            (PlcClient* c, int timeoutMs);
void plc_client_set_retry_count        (PlcClient* c, int retryCount);
```

The connection callback is invoked from the thread performing the operation;
keep it short and do not call back into the same client from inside it.

There is no error callback. Every operation returns a status code, and the
details of the most recent failure are available from
`plc_client_get_last_error()` and `plc_client_get_last_error_string()`. Check
the return value of each call — that is the authoritative error path.

## 4.10 Typed access

```c
typedef enum {
    DATA_TYPE_BIT   = 0,
    DATA_TYPE_BYTE  = 1,
    DATA_TYPE_WORD  = 2,
    DATA_TYPE_INT   = 3,
    DATA_TYPE_DWORD = 4,
    DATA_TYPE_DINT  = 5,
    DATA_TYPE_FLOAT = 6,
    DATA_TYPE_BCD   = 7,
    DATA_TYPE_AUTO  = 255
} DataType;

int plc_client_read_typed (PlcClient* c, const char* address,
                           DataType type, void* outValue);
int plc_client_write_typed(PlcClient* c, const char* address,
                           DataType type, const void* value);
```

`outValue` must point at a variable of the matching C type:

| `DataType` | Pointer type |
|---|---|
| `DATA_TYPE_BIT` | `uint8_t*` |
| `DATA_TYPE_BYTE` | `uint8_t*` |
| `DATA_TYPE_WORD` | `uint16_t*` |
| `DATA_TYPE_INT` | `int16_t*` |
| `DATA_TYPE_DWORD` | `uint32_t*` |
| `DATA_TYPE_DINT` | `int32_t*` |
| `DATA_TYPE_FLOAT` | `float*` |

`DATA_TYPE_AUTO` derives the type from the address prefix.

## 4.11 C++ wrapper: `MPlc::Client`

The wrapper is header-only in use: include `MPlcClient.hpp`, link
`cpp_wrapper.lib`. It owns the C handle and translates return codes into
exceptions.

### Construction and connection

```cpp
MPlc::Client client;                       // no copy, movable
client.connect(params);                    // throws on failure
client.connectEx(params);
client.connectEthernet("192.168.2.4", 501, 1, 3000);
client.connectSerial("COM3", 9600, 8, 1, 'N', 1, 3000);
client.disconnect();
bool up = client.isConnected();
std::string name = client.protocolName();  // "Binary (M Series)"
```

### Word / register access

| Method | Purpose |
|---|---|
| `readUInt16(addr)` / `writeUInt16(addr, v)` | 16-bit, string address or `(type, address)` |
| `readInt16` / `writeInt16` | signed 16-bit |
| `readUInt32` / `writeUInt32` | 32-bit |
| `readInt32` / `writeInt32` | signed 32-bit |
| `readFloat` / `writeFloat` | IEEE-754 float over two words |
| `readBit` / `writeBit` | one bit |
| `readWordDevice(type, addr)` / `writeWordDevice(...)` | explicit word device |
| `readRegistersEx(type, start, count, std::vector<uint16_t>&)` | batch 16-bit |
| `readRegisters32(type, start, count)` → `std::vector<uint32_t>` | batch 32-bit |

### High-level string API

```cpp
uint32_t v = client.read("D100");
client.write("D100", 1234);

std::vector<uint32_t> vals = client.readMultiple({"D100", "M0", "DD200"});
client.writeMultiple({"D100", "D101"}, {10, 20});
```

### Discrete

```cpp
bool on = client.readDiscrete(uint8_t(MPlc::ExtendedDeviceType::M), 0);
client.writeDiscrete(uint8_t(MPlc::ExtendedDeviceType::M), 0, true);
std::vector<bool> en = client.readEnableStatus(uint8_t(MPlc::ExtendedDeviceType::Y), 0, 8);
```

### PLC control

```cpp
MPlc::SystemStatus st = client.getSystemStatus();
client.setRunStop(true);
client.controlDiscrete(uint8_t(MPlc::ExtendedDeviceType::Y), 0,
                       uint8_t(MPlc::DiscreteAction::Set));
```

### Subscriptions

```cpp
auto h = client.subscribeRegister(100, [](const std::string& addr, uint32_t v) {
    std::cout << addr << " -> " << v << "\n";
}, /*intervalMs*/ 500);

// later
client.unsubscribe(h);
client.unsubscribeAll();
```

The callback runs on the client's polling thread. Do not call back into the
same client from inside it; post the value to your own queue instead.

### Type-safe values

```cpp
MPlc::PlcValue v = client.readTyped("DD100");
if (v.isFloat()) std::cout << v.asFloat();
else             std::cout << v.asDWord();
```

### Exceptions

```cpp
try {
    client.writeUInt16("D100", 10);
}
catch (const MPlc::PlcException& ex) {
    std::cerr << ex.errorCode() << ": " << ex.what() << "\n";
}
```

## 4.12 Frame-level API

For building your own transport or testing a frame in isolation:

```c
int fatek_build_query(uint8_t stationId, uint8_t command,
                      const uint8_t* data, size_t dataLen,
                      uint8_t** outFrame);          /* caller frees *outFrame */

int fatek_parse_response(const uint8_t* frame, size_t frameLen,
                         uint8_t* outStationId, uint8_t* outCommand,
                         uint8_t* outError, uint8_t** outData,
                         size_t* outDataLen);

uint16_t    fatek_calculate_crc(const uint8_t* data, size_t len);
int         fatek_verify_crc(const uint8_t* frame, size_t frameLen);
const char* fatek_error_string(uint8_t errorCode);
```

### Frame constants

| Constant | Value | Meaning |
|---|---|---|
| `FATEK_QUERY_HEADER` | `0x51` | Host → PLC |
| `FATEK_RESPONSE_HEADER` | `0x52` | PLC → host |
| `FATEK_PROTOCOL_ID` | `0x10` | Fixed |
| `FATEK_TERMINATOR_HIGH` | `0x55` | Terminator, first byte |
| `FATEK_TERMINATOR_LOW` | `0xAA` | Terminator, second byte |

### Command codes

| Code | Constant | Operation |
|---|---|---|
| `0x40` | `CMD_SYSTEM_STATUS` | Read system status |
| `0x41` | `CMD_RUN_STOP` | Run / stop |
| `0x42` | `CMD_SINGLE_DISCRETE` | Force single discrete |
| `0x43` | `CMD_READ_ENABLE` | Read enable status |
| `0x44` | `CMD_READ_DISCRETE` | Read discrete batch |
| `0x45` | `CMD_WRITE_DISCRETE` | Write discrete batch |
| `0x46` | `CMD_READ_REGISTER` | Read registers |
| `0x47` | `CMD_WRITE_REGISTER` | Write registers |
| `0x48` | `CMD_RANDOM_READ` | Random read |
| `0x49` | `CMD_RANDOM_WRITE` | Random write |
| `0x4E` | `CMD_LOOPBACK` | Loopback test |

## 4.13 Next step

[5. C# and Python](05_bindings.html) covers the managed and scripting bindings.
