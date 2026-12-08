# 2. Quick Start (C / C++)

This chapter gets you from a fresh install to reading and writing PLC
registers. Every snippet below is complete enough to compile.

## 2.1 A minimal CMake project

Create a folder with two files.

`CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.16)
project(mplc_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Point this at your installation (or pass -DCMAKE_PREFIX_PATH=...)
set(MPlcSDK_DIR "C:/Program Files/FATEK/PLC_SDK/Binary/x64/lib/cmake/MPlcSDK")

find_package(MPlcSDK REQUIRED)

add_executable(mplc_demo main.cpp)
target_link_libraries(mplc_demo PRIVATE MPlcSDK::CppWrapper)

# The SDK DLLs must be next to the .exe at run time.
add_custom_command(TARGET mplc_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:MPlcSDK::Client>"
            "$<TARGET_FILE_DIR:mplc_demo>")
add_custom_command(TARGET mplc_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:MPlcSDK::Binary>"
            "$<TARGET_FILE_DIR:mplc_demo>")
```

`main.cpp`

```cpp
#include <iostream>
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;

    MPlc::ConnectionParams params;
    params.ipAddress = "192.168.2.4";   // your PLC
    params.port      = 501;
    params.stationId = 1;
    params.timeoutMs = 3000;
    params.retryCount = 3;

    client.connect(params);
    std::cout << "connected: " << client.protocolName() << "\n";

    client.writeUInt16("D100", 1234);
    std::cout << "D100 = " << client.readUInt16("D100") << "\n";

    client.disconnect();
    return 0;
}
```

Build and run:

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\mplc_demo.exe
```

!!! tip "Where does `find_package` look?"
    `MPlcSDK_DIR` must point at the folder containing `MPlcSDKConfig.cmake`,
    i.e. `<install>\lib\cmake\MPlcSDK`. Alternatively set the environment
    variable `MPlcSDK_DIR`, or pass `-DCMAKE_PREFIX_PATH=<install>`.

### Imported targets

| Target | Kind | Link it when |
|---|---|---|
| `MPlcSDK::CppWrapper` | static | C++ code using `MPlc::Client`, DLL flavour. Pulls in Client + Binary + Threads + ws2_32 |
| `MPlcSDK::CppWrapperStatic` | static | C++ code using `MPlc::Client`, self-contained `.exe`. Pulls in ClientStatic + BinaryStatic |
| `MPlcSDK::Client` | shared | C code, or C++ code calling the C API. Pulls in Binary + ws2_32 |
| `MPlcSDK::ClientStatic` | static | Single-`.exe` C build |
| `MPlcSDK::Binary` | shared | Only if you call `fatek_*` frame functions directly |
| `MPlcSDK::BinaryStatic` | static | Same, for a self-contained `.exe` |

Linking `MPlcSDK::CppWrapper` alone is enough for the C++ examples in this
chapter — it already links the client and the protocol library. For a
self-contained `.exe` use `MPlcSDK::CppWrapperStatic` instead; the `*Static`
targets supply `PLC_STATIC_BUILD` and the protocol macro themselves, so no
extra compile definition is needed. See
[3.6 Static linking](03_build_from_source.html#36-static-linking).

## 2.2 The same program in C

```c
#include <stdio.h>
#include "plc_client_binary.h"

int main(void) {
    PlcClient* client = plc_client_create();
    if (!client) return 1;

    ConnectionParams params;
    params.ipAddress  = "192.168.2.4";
    params.port       = 501;
    params.timeoutMs  = 3000;
    params.retryCount = 3;
    params.stationId  = 1;

    if (plc_client_connect(client, &params) != 0) {
        fprintf(stderr, "connect failed: %s\n",
                plc_client_get_last_error_string(client));
        plc_client_destroy(client);
        return 1;
    }

    uint16_t value = 0;
    if (plc_client_read_register_ex(client, DEVICE_TYPE_D, 100, &value) == 0)
        printf("D100 = %u\n", value);

    plc_client_write_register_ex(client, DEVICE_TYPE_D, 100, 1234);

    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}
```

Link with `MPlcSDK::Client` (CMake) or, by hand:

```text
cl /DFATEK_BUILD_BINARY=1 /I"<install>\include" demo.c ^
   /link /LIBPATH:"<install>\library" client_lib.lib packet_maker.lib ws2_32.lib
```

`plc_client_create()` / `plc_client_destroy()` bracket the client's lifetime.
Never call the API on a destroyed handle.

## 2.3 Connection settings

### Ethernet

```cpp
MPlc::ConnectionParams p;
p.ipAddress  = "192.168.2.4";
p.port       = 501;      // M-Series default
p.stationId  = 1;        // PLC station / unit ID
p.timeoutMs  = 3000;     // per request
p.retryCount = 3;        // retries before the call fails
client.connect(p);
```

Or the primitive form, which takes the fields as arguments:

```cpp
client.connectEthernet("192.168.2.4", 501, /*station*/ 1, /*timeout*/ 3000);
```

### Serial / USB

```cpp
MPlc::ExtendedConnectionParams p;
p.type       = MPlc::ConnectionType::SERIAL;   // or ::USB for a USB adapter
p.stationId  = 1;
p.timeoutMs  = 3000;
p.retryCount = 3;
p.serial.portName = "COM3";
p.serial.baudRate = 9600;    // M-Series default
p.serial.dataBits = 8;
p.serial.stopBits = 1;
p.serial.parity   = 'N';
client.connectEx(p);
```

```cpp
client.connectSerial("COM3", 9600, 8, 1, 'N', /*station*/ 1, /*timeout*/ 3000);
```

| Field | Typical M-Series value | Notes |
|---|---|---|
| `portName` | `"COM3"` | `COM10` and above are fine (the library uses the `\\.\COMxx` form) |
| `baudRate` | `9600` | Must match the PLC port setting |
| `dataBits` | `8` | |
| `stopBits` | `1` | |
| `parity` | `'N'` | |

### Timeouts and retries at run time

```cpp
client.setTimeout(5000);
client.setRetryCount(5);
```

### Error handling

The C++ wrapper throws `MPlc::PlcException` (derives from
`std::runtime_error`) and carries the numeric code:

```cpp
try {
    client.connect(params);
}
catch (const MPlc::PlcException& ex) {
    std::cerr << "PLC error " << ex.errorCode() << ": " << ex.what() << "\n";
}
```

The C API returns `0` on success and a non-zero value on failure; call
`plc_client_get_last_error_string(client)` for the human-readable reason and
`plc_client_get_last_error(client)` for the numeric code.

## 2.4 Reading and writing registers

### Single values

```cpp
// 16-bit data register
uint16_t d100 = client.readUInt16("D100");
client.writeUInt16("D100", 1234);

// 32-bit / float
uint32_t u  = client.readUInt32("DD100");   // 32-bit device
float    f  = client.readFloat("DD200");
client.writeFloat("DD200", 3.14f);

// signed 16-bit needs the explicit device-type form
int16_t  i  = client.readInt16(MPlc::ExtendedDeviceType::D, 100);

// one bit
bool on = client.readBit("M0");
client.writeBit("M0", true);
```

The string-address forms parse the prefix and pick the right width for you:
`D`/`R`/`F` are 16-bit, `DD`/`DR`/`DF` (and `DWX`, `DWM`, ...) are 32-bit,
`X`/`Y`/`M`/`S`/`T`/`C` are bits.

### Explicit device-type form

If you prefer enums over strings:

```cpp
uint16_t v = client.readUInt16(MPlc::ExtendedDeviceType::D, 100);
client.writeUInt16(MPlc::ExtendedDeviceType::D, 100, 1234);
float f = client.readFloat(MPlc::ExtendedDeviceType::DD, 200);
bool b  = client.readBit(MPlc::ExtendedDeviceType::M, 0);
```

### Batches

```cpp
// 16-bit block, one request on the wire
std::vector<uint16_t> block;
client.readRegistersEx(uint32_t(MPlc::ExtendedDeviceType::D), 100, 10, block);

// 32-bit block
std::vector<uint32_t> words = client.readRegisters32(MPlc::ExtendedDeviceType::DD, 100, 5);

// bits
std::vector<uint8_t> bits(16);
// C API:
// plc_client_read_discrete_batch(client, DEVICE_TYPE_M, 0, 16, bits.data());
```

Batch reads are dramatically faster than looping over single reads because one
request covers the whole range. Prefer them for anything above ~4 values.

### Multiple arbitrary addresses

```cpp
auto values = client.readMultiple({"D100", "D101", "M0", "DD200"});
client.writeMultiple({"D100", "D101"}, {111, 222});
```

## 2.5 A complete C example

`basic_read.c` from the `examples\c` folder, trimmed to the essentials:

```c
#include <stdio.h>
#include "plc_client_binary.h"

int main(void) {
    PlcClient* client = plc_client_create();

    ConnectionParams params;
    params.ipAddress  = "192.168.2.4";
    params.port       = 501;
    params.timeoutMs  = 3000;
    params.retryCount = 3;
    params.stationId  = 1;

    if (plc_client_connect(client, &params) != 0) {
        fprintf(stderr, "connect failed: %s\n",
                plc_client_get_last_error_string(client));
        return 1;
    }

    uint32_t value = 0;
    if (plc_client_read_string(client, "D100", &value) == 0)
        printf("D100 = %u (0x%08X)\n", value, value);
    else
        printf("read failed: %s\n", plc_client_get_last_error_string(client));

    plc_client_disconnect(client);
    plc_client_destroy(client);
    return 0;
}
```

## 2.6 Running the shipped examples

The installed `examples\c` and `examples\cpp` folders each contain a
`CMakeLists.txt` that works against the installed SDK:

```bat
cd "C:\Program Files\FATEK\PLC_SDK\Binary\x64\examples\c"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH="C:\Program Files\FATEK\PLC_SDK\Binary\x64"
cmake --build build --config Release
```

The examples prompt for the transport (Ethernet / Serial / USB) at run time, so
no rebuild is needed when you switch PLCs.

`tools\mplc_interactive_test_CLI.exe` is a ready-made CLI for poking at a live
PLC without writing any code.

## 2.7 Next step

[3. Building from Source](03_build_from_source.html) explains how to rebuild
the libraries yourself from the `src\` folder.
