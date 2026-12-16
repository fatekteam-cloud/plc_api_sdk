# 4. API Reference

Everything in this chapter is declared in `plc_client_ascii.h` (C) and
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

!!! important "No `DEVICE_TYPE_*` macros in the ASCII package"
    Unlike the Binary package, `plc_client_ascii.h` here does **not** define
    `DEVICE_TYPE_X`, `DEVICE_TYPE_D`, and friends. The ASCII build exposes the
    device type only as a numeric value. In practice you use the
    **string-address API** (`plc_client_read_string`, `read_uint16("D100")`, ...),
    which resolves the prefix for you, or pass the raw value from the table
    below to the `_ex` functions.


### Bit devices

| Prefix | Raw value | Description | Range |
|---|---|---|---|
| `X` | `0x58` | Digital input | 0 – 255 |
| `Y` | `0x59` | Digital output | 0 – 255 |
| `M` | `0x4D` | Internal relay | 0 – 1911 |
| `S` | `0x53` | Step relay | 0 – 999 |
| `T` | `0x54` | Timer contact | 0 – 255 |
| `C` | `0x43` | Counter contact | 0 – 255 |

!!! note "Ranges follow the CPU allocation"
    The tables list the allocation of the bench FBs-40MAT2 (MA CPU) from
    WinProladder "裝置及暫存器之配置", which is the memory that actually exists
    on the target. The protocol's own maximum ("FATEK PLC largest boundary",
    `ASCII_Protocol.pdf` p3: X/Y/M/S/T/C 9999, WX..WC 9984, DW* 9968, RT/RC
    9999, DRT/DRC 9998, R/D/F 65535, DR/DD/DF 65534) is larger than this CPU
    has, so the string-address API rejects an address outside the allocation.
    To reach an address beyond the allocation, use the numeric API
    (`plc_client_read_register_ex`, `plc_client_write_register_ex`,
    `plc_client_read_registers_ex`, ...): it takes the device type and offset
    directly and performs no range check.

### 16-bit register devices

| Prefix | Raw value | Description | Range | Digits |
|---|---|---|---|---|
| `D` | `0x44` | Data register | 0 – 4095 | 5 |
| `R` | `0x52` | Register | 0 – 8071 | 5 |
| `F` | `0x46` | File register | 0 – 8071 | 5 |
| `WX` | `0x5758` | Word input | 0 – 248 | 4 |
| `WY` | `0x5759` | Word output | 0 – 248 | 4 |
| `WM` | `0x574D` | Word internal relay | 0 – 1904 | 4 |
| `WS` | `0x5753` | Word step | 0 – 992 | 4 |
| `WT` | `0x5754` | Word timer | 0 – 248 | 4 |
| `WC` | `0x5743` | Word counter | 0 – 248 | 4 |
| `RT` | `0x5254` | Retentive timer | 0 – 9999 | 4 |
| `RC` | `0x5243` | Retentive counter | 0 – 9999 | 4 |

### 32-bit (double word) devices

| Prefix | Raw value | Range | Digits |
|---|---|---|---|
| `DD` | `0x4444` | 0 – 4094 | 5 |
| `DR` | `0x4452` | 0 – 8070 | 5 |
| `DF` | `0x4446` | 0 – 8070 | 5 |
| `DWX` | `0x445758` | 0 – 240 | 4 |
| `DWY` | `0x445759` | 0 – 240 | 4 |
| `DWM` | `0x44574D` | 0 – 1888 | 4 |
| `DWS` | `0x445753` | 0 – 976 | 4 |
| `DWT` | `0x445754` | 0 – 240 | 4 |
| `DWC` | `0x445743` | 0 – 240 | 4 |
| `DRT` | `0x445254` | 0 – 9998 | 4 |
| `DRC` | `0x445243` | 0 – 9998 | 4 |

The "Digits" column is what `fatek_ascii_format_address()` pads to, matching how
the PLC's own documentation and HMI screens display the address.

!!! warning "Word / double-word overlay alignment"
    A word view (`WX`, `WY`, `WM`, `WS`, `WT`, `WC`) of discrete devices packs
    8 bits per address, so its address must be a **multiple of 8**; a
    double-word view (`DWX` ... `DWC`) packs 16 bits per address and must be a
    **multiple of 16** (`ASCII_Protocol.pdf` p4). The PLC itself accepts an
    unaligned address and silently returns the containing group, so the parser
    rejects it before anything is sent. `DD`/`DR`/`DF` are word-addressed
    (`DDn` = `Dn` low word + `D(n+1)` high word); an odd address is a valid
    read of the two words starting there, so they carry no alignment rule.

### Parsing and formatting addresses in C

```c
#include "fatek_ascii_address_parser.h"

uint32_t deviceType;
uint16_t address;
int      isBit;

if (fatek_ascii_parse_address("D00000", &deviceType, &address, &isBit) == 0)
    printf("type=0x%X addr=%u bit=%d\n", deviceType, address, isBit);
```

| Function | Purpose |
|---|---|
| `fatek_ascii_parse_address(str, &type, &addr, &isBit)` | Split `"DD00100"` into device type, address, bit/word flag; validates range and alignment |
| `fatek_ascii_parse_address_ex(str, &type, &addr, &isBit, err, errSize)` | Same, and writes the reason for a rejection into `err` |
| `fatek_ascii_format_address(buf, size, type, addr, isBit)` | Reverse: `(0x4444, 100, 0)` → `"DD00100"` |
| `fatek_ascii_get_prefix(type, isBit)` | `0x4444` → `"DD"` |
| `fatek_ascii_get_address_width(type, isBit)` | Number of digits used by `format_address` |
| `fatek_ascii_get_device_alignment(type, isBit)` | Required address multiple: `1` (none), `8` (word view) or `16` (double-word view) |

Both parsing and formatting use the same device table, so a round trip is
always stable. Longest prefixes are matched first, which is why `DWX100` is not
read as `D` + `WX100`.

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
| `ipAddress` | `char*` | PLC / gateway IP address |
| `port` | `int` | TCP port (typically 500) |
| `timeoutMs` | `int` | Per-request timeout |
| `retryCount` | `int` | Retries before giving up |
| `stationId` | `uint8_t` | PLC station number (0 – 254) |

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
| `connection.serial.dataBits` | `int` | 7 (FBs default) or 8 |
| `connection.serial.stopBits` | `int` | 1 or 2 |
| `connection.serial.parity` | `char` | `'E'` (FBs default), `'N'`, `'O'` |
| `timeoutMs` | `int` | Per-request timeout |
| `retryCount` | `int` | Retries |
| `stationId` | `uint8_t` | PLC station number (0 – 254) |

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

`deviceType` is the raw value from the table in 4.1 (`0x44` for `D`, `0x4444`
for `DD`, `0x4D` for `M`), or the numeric value of
`MPlc::ExtendedDeviceType` in C++.

```c
uint16_t d100;
plc_client_read_register_ex(client, 0x44, 100, &d100);      /* 0x44 = D */

uint16_t block[8];
plc_client_read_registers_ex(client, 0x44, 100, 8, block);  /* 0x44 = D */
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
plc_client_read_registers_32(client, 0x4444, 100, 4, dd);   /* 0x4444 = DD */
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
plc_client_read_string(client, "DD00100", &v);   /* reads 32 bits */
plc_client_read_string(client, "M0000",   &v);   /* v = 0 or 1 */
```

### Multiple arbitrary addresses

```c
int plc_client_read_multiple_string (PlcClient* c, const char** addresses,
                                     int count, uint32_t* values);
int plc_client_write_multiple_string(PlcClient* c, const char** addresses,
                                     const uint32_t* values, int count);
```

`count` must be between 1 and 64. Each address is read with its own request, so
this is a convenience wrapper rather than a single frame — on a 9600-baud
serial link, prefer a contiguous batch when the addresses allow it.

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
plc_client_read_discrete_batch(client, 0x4D, 0, 16, m);     /* 0x4D = M */

plc_client_write_discrete_single(client, 0x4D, 0, 1);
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
address does not fail the whole batch. `errorCode` then carries the PLC's
ASCII error character (`'2'`, `'A'`, ...) for that item.

```c
RandomReadItem items[3] = {
    { 0x44,   100, 0 },   /* D  */
    { 0x4D,   0,   1 },   /* M  */
    { 0x4444, 200, 0 },   /* DD */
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

### Detailed system status (command `"53"`)

Command `"53"` returns a **64-byte** status block that describes the PLC model,
firmware and memory layout — information command `"40"` does not carry. This
command exists **only in the ASCII protocol**; the Binary (M series) command set
stops at `0x4E`.

```c
typedef struct {
    uint8_t  raw[64];            /* STATUS 1..STATUS 64 as received        */

    uint8_t  isRunning;          /* STATUS 1, B0: 1 = RUN, 0 = STOP         */
    uint8_t  batteryLow;         /* STATUS 1, B1                            */
    uint8_t  checksumError;      /* STATUS 1, B2: ladder checksum error     */
    uint8_t  memoryCardPresent;  /* STATUS 1, B3: memory pack present       */
    uint8_t  watchdogTimeout;    /* STATUS 1, B4: WDT timeout               */
    uint8_t  idSet;              /* STATUS 1, B5: ID is set                 */
    uint8_t  emergencyStop;      /* STATUS 1, B6: emergency stop            */

    uint8_t  plcType;            /* STATUS 2: 0x00 = MA, 0x01 = MC          */
    uint8_t  ioPointCode;        /* STATUS 3: 0x00 = 10, 0x01 = 14, 0x02 = 20 ... */
    uint8_t  osVersion;          /* STATUS 4: 0x40 = V4.0x, 0x41 = V4.1x ... */

    uint16_t ladderSize;         /* STATUS 5-6   (Hi byte first)            */
    uint16_t discreteInput;      /* STATUS 7-8                              */
    uint16_t discreteOutput;     /* STATUS 9-10                             */
    uint16_t registerInput;      /* STATUS 11-12                            */
    uint16_t registerOutput;     /* STATUS 13-14                            */
    uint16_t mRelay;             /* STATUS 15-16                            */
    uint16_t sRelay;             /* STATUS 17-18                            */
    uint16_t lRelay;             /* STATUS 19-20                            */
    uint16_t rRegister;          /* STATUS 21-22                            */
    uint16_t dRegister;          /* STATUS 23-24                            */
    uint16_t timer;              /* STATUS 25-26                            */
    uint16_t counter;            /* STATUS 27-28                            */
} PlcDetailSystemStatus;

int plc_client_get_detail_system_status(PlcClient* c,
                                        PlcDetailSystemStatus* status);
```

```c
PlcDetailSystemStatus d;
if (plc_client_get_detail_system_status(client, &d) == 0) {
    printf("type=0x%02X io=0x%02X os=0x%02X ladder=%u words\n",
           d.plcType, d.ioPointCode, d.osVersion, d.ladderSize);
    printf("DI=%u DO=%u AI=%u AO=%u\n",
           d.discreteInput, d.discreteOutput,
           d.registerInput, d.registerOutput);
    printf("M=%u S=%u L=%u R=%u D=%u T=%u C=%u\n",
           d.mRelay, d.sRelay, d.lRelay, d.rRegister,
           d.dRegister, d.timer, d.counter);
}
```

The frame layout for station 1 is:

```
Query : 02 30 31 35 33 43 42 03
        STX "01" "53"  LRC   ETX
Reply : STX STN "53" ERR STATUS1 .. STATUS64 LRC ETX
```

Each `STATUS` is two hex characters, so the reply DATA field is 128 characters
long. Bytes beyond `STATUS 28` are reserved by FATEK; they are still available
through `raw[]` in case a future firmware revision uses them.

!!! note "Why a separate struct instead of `PlcSystemStatus`?"
    `PlcSystemStatus` mirrors command `"40"`, which both protocols implement.
    `PlcDetailSystemStatus` is declared only in ASCII builds, so a Binary
    consumer never sees a type it cannot fill.

If you need the raw frame instead of the parsed struct, the frame builder is
also exported by the protocol library:

```c
#include "fatek_ascii_protocol.h"

uint8_t* frame = NULL;
size_t   len   = 0;
if (fatek_ascii_build_detail_status_query(1, &frame, &len) == 0) {
    /* send frame[0..len-1], then free(frame) */
}
```

## 4.8 Protocol error codes

The ASCII protocol reports errors as a single **character**, not a number. The
header exposes them as character constants:

| Character | Constant | Meaning |
|---|---|---|
| `'0'` | `FATEK_ASCII_ERR_NO_ERROR` | Success |
| `'2'` | `FATEK_ASCII_ERR_ILLEGAL_VALUE` | Value out of range |
| `'4'` | `FATEK_ASCII_ERR_ILLEGAL_FORMAT` | Frame format rejected |
| `'5'` | `FATEK_ASCII_ERR_CHECKSUM_ERROR` | LRC mismatch |
| `'6'` | `FATEK_ASCII_ERR_ID_MISMATCH` | Station ID does not match |
| `'7'` | `FATEK_ASCII_ERR_SYNTAX_ERROR` | Command syntax rejected |
| `'9'` | `FATEK_ASCII_ERR_FUNC_NOT_SUPP` | PLC does not support the command |
| `'A'` | `FATEK_ASCII_ERR_ILLEGAL_ADDR` | Address out of range for this PLC |

```c
printf("%s\n", fatek_ascii_error_string('A'));   /* "Illegal address" */
```

`plc_client_ascii.h` also defines numeric `ERR_*` values (and
`fatek_error_string()`) for the ASCII build, so code shared with the Binary
package can keep using `ERR_ILLEGAL_ADDRESS` etc.

## 4.9 Diagnostics

### Loopback

```c
int plc_client_loopback_test(PlcClient* c, const uint8_t* testData,
                             size_t dataLen, uint8_t* response,
                             size_t* responseLen);
```

Sends data and returns what came back. On a serial link this is the quickest
way to confirm the wiring, baud rate and station ID before blaming your own
logic.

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

## 4.10 Callbacks and tuning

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

## 4.11 Typed access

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

## 4.12 C++ wrapper: `MPlc::Client`

The wrapper is header-only in use: include `MPlcClient.hpp`, link
`cpp_wrapper.lib`. It owns the C handle and translates return codes into
exceptions.

### Construction and connection

```cpp
MPlc::Client client;                       // no copy, movable
client.connect(params);                    // throws on failure
client.connectEx(params);
client.connectSerial("COM3", 9600, 7, 1, 'E', 1, 3000);   // FBs defaults
client.connectEthernet("192.168.1.100", 500, 1, 3000);
client.disconnect();
bool up = client.isConnected();
std::string name = client.protocolName();  // "ASCII (FBs Series)"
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

### Detailed system status (command `"53"`, ASCII only)

`MPlc::DetailSystemStatus` and `Client::getDetailSystemStatus()` exist only in
ASCII builds. The struct mirrors `PlcDetailSystemStatus` and adds a `toString()`
that renders every decoded field:

```cpp
MPlc::DetailSystemStatus d = client.getDetailSystemStatus();

std::cout << d.toString();                 // full human-readable dump
std::cout << d.ladderSize << " words
";   // individual fields
std::cout << unsigned(d.plcType) << "
";  // 0x00 = MA, 0x01 = MC
std::cout << d.raw[28] << "
";            // raw STATUS 29 if you need it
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

!!! note "Polling interval on serial links"
    Each subscription poll is a full request/response exchange. At 9600 baud a
    single read takes tens of milliseconds, so an interval below ~100 ms just
    queues work. Keep intervals realistic for the baud rate.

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

## 4.13 Frame-level API

For building your own transport, or for testing a frame in isolation.

```c
int fatek_ascii_build_query(uint8_t stationId, const char* command,
                            const char* data,
                            uint8_t** outFrame, size_t* outLen);
                             /* caller frees *outFrame */

int fatek_ascii_parse_response(const uint8_t* frame, size_t frameLen,
                               uint8_t* stationId, char* command,
                               char* error, char** outData,
                               size_t* outDataLen);

int         fatek_ascii_verify_frame(const uint8_t* frame, size_t frameLen);
const char* fatek_ascii_error_string(char errorCode);
int         fatek_ascii_format_station(uint8_t stationId, char* buffer);
int         fatek_ascii_parse_station(const char* buffer, uint8_t* stationId);
```

### LRC helpers

```c
int     fatek_lrc_calculate(const uint8_t* data, size_t len, char* outLrc);
uint8_t fatek_lrc_calculate_raw(const uint8_t* data, size_t len);
int     fatek_lrc_verify(const uint8_t* frame, size_t frameLen);
```

`fatek_lrc_calculate` writes the two-character hex representation the frame
needs; `fatek_lrc_calculate_raw` returns the numeric value.

### Frame layout

```text
STX  STN(2)  CMD(2)  DATA(n)  LRC(2)  ETX
0x02  "01"   "46"    ...      "XX"    0x03
```

| Constant | Value | Meaning |
|---|---|---|
| `FATEK_ASCII_STX` | `0x02` | Start of frame |
| `FATEK_ASCII_ETX` | `0x03` | End of frame |
| `FATEK_ASCII_MAX_DATA` | `500` | Maximum data characters |
| `FATEK_ASCII_STATION_LEN` | `2` | Station field width |
| `FATEK_ASCII_CMD_LEN` | `2` | Command field width |
| `FATEK_ASCII_LRC_LEN` | `2` | LRC field width |
| `FATEK_ASCII_MIN_FRAME_LEN` | `7` | Smallest valid frame |
| `FATEK_ASCII_STATION_MAX` | `254` | Highest valid station number |

### Command codes

Commands are **two-character strings**, not bytes. Each command has two
constants in `fatek_ascii_protocol.h`: a string constant (`FATEK_ASCII_CMD_*`)
that goes into the frame, and the numeric value of the same code in the
`FatekAsciiCommand` enum (`FATEK_ASCII_CMD_NUM_*`), for callers that dispatch on
a byte instead of a string. Both forms always agree.

| Code | String constant | Numeric constant | Operation |
|---|---|---|---|
| `"40"` | `FATEK_ASCII_CMD_SYSTEM_STATUS` | `FATEK_ASCII_CMD_NUM_SYSTEM_STATUS` (`0x40`) | Read system status |
| `"41"` | `FATEK_ASCII_CMD_RUN_STOP` | `FATEK_ASCII_CMD_NUM_RUN_STOP` (`0x41`) | Run / stop |
| `"42"` | `FATEK_ASCII_CMD_SINGLE_DISCRETE` | `FATEK_ASCII_CMD_NUM_SINGLE_DISCRETE` (`0x42`) | Force single discrete |
| `"43"` | `FATEK_ASCII_CMD_READ_ENABLE` | `FATEK_ASCII_CMD_NUM_READ_ENABLE` (`0x43`) | Read enable status |
| `"44"` | `FATEK_ASCII_CMD_READ_DISCRETE` | `FATEK_ASCII_CMD_NUM_READ_DISCRETE` (`0x44`) | Read discrete batch |
| `"45"` | `FATEK_ASCII_CMD_WRITE_DISCRETE` | `FATEK_ASCII_CMD_NUM_WRITE_DISCRETE` (`0x45`) | Write discrete batch |
| `"46"` | `FATEK_ASCII_CMD_READ_REGISTER` | `FATEK_ASCII_CMD_NUM_READ_REGISTER` (`0x46`) | Read registers |
| `"47"` | `FATEK_ASCII_CMD_WRITE_REGISTER` | `FATEK_ASCII_CMD_NUM_WRITE_REGISTER` (`0x47`) | Write registers |
| `"48"` | `FATEK_ASCII_CMD_RANDOM_READ` | `FATEK_ASCII_CMD_NUM_RANDOM_READ` (`0x48`) | Random read |
| `"49"` | `FATEK_ASCII_CMD_RANDOM_WRITE` | `FATEK_ASCII_CMD_NUM_RANDOM_WRITE` (`0x49`) | Random write |
| `"4E"` | `FATEK_ASCII_CMD_LOOPBACK` | `FATEK_ASCII_CMD_NUM_LOOPBACK` (`0x4E`) | Loopback test |
| `"53"` | `FATEK_ASCII_CMD_DETAIL_STATUS` | `FATEK_ASCII_CMD_NUM_DETAIL_STATUS` (`0x53`) | Detailed system status (64 status bytes) |

`"53"` is an ASCII-protocol-only command: the Binary (M-series) command set ends
at `0x4E`, so `0x53` has no Binary counterpart and a Binary-only dispatcher never
sees it.

## 4.14 Next step

[5. C# and Python](05_bindings.html) covers the managed and scripting bindings.
