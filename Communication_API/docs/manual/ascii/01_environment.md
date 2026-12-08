# 1. Library Environment

This chapter describes what the FATEK ASCII SDK (FBs Series) needs in order to
be built against and to run.

## 1.1 What this SDK is

The SDK talks to FATEK FBs-Series PLCs over the **ASCII protocol** (the
`STX ... ETX` text protocol with an LRC checksum). It is a native C library
with a thin C++ wrapper on top; the C# and Python bindings are described in
[chapter 5](05_bindings.html).

| Layer | Artifact | Language |
|---|---|---|
| Core client (transport + API) | `client_lib.dll` / `client_lib.lib` | C |
| ASCII protocol codec | `ascii_protocol.dll` / `ascii_protocol.lib` | C |
| C++ wrapper | `cpp_wrapper.lib` | C++17 |

You normally link only against the C++ wrapper or the C client — both pull in
the protocol library automatically.

## 1.2 Supported platforms

| Item | Requirement |
|---|---|
| Operating system | Windows 10 / Windows 11 (x64 and x86 builds are separate) |
| Architecture | x64 **or** x86. The bitness of your application must match the SDK build |
| Compiler | MSVC (Visual Studio 2019 16.8 or newer; VS 2022 recommended) |
| C standard | C11 or newer |
| C++ standard | C++17 or newer (C++ wrapper only) |
| Build system | CMake 3.16 or newer (only if you use the provided package config) |
| Runtime | Visual C++ Redistributable matching your toolchain (2015-2022 x64/x86) |

!!! warning "Bitness must match"
    A 64-bit application cannot load `client_lib.dll` from the x86 package and
    vice versa. If you install both, keep them in separate folders and make
    sure the DLLs next to your `.exe` are the ones matching its architecture.

The library itself has **no Qt dependency**. Qt is used only by the optional
`MPlcDebugTool.exe` in the `tools` folder; if you do not run the debug tool
you never need Qt.

## 1.3 Installed layout

The default installation root is:

```text
C:\Program Files\FATEK\PLC_SDK\ASCII\x64
```

| Folder | Contents | Needed at build time | Needed at run time |
|---|---|---|---|
| `bin\` | `client_lib.dll`, `ascii_protocol.dll` | – | yes |
| `library\` | import and static `.lib` files | yes | – |
| `include\` | public headers | yes | – |
| `lib\cmake\MPlcSDK\` | CMake package config (`find_package`) | optional | – |
| `src\` | library sources with their own `CMakeLists.txt` | see [chapter 3](03_build_from_source.html) | – |
| `examples\` | C, C++, C# and Python example sources | – | – |
| `tools\` | `mplc_interactive_test_CLI.exe`, `MPlcDebugTool.exe` | – | – |

Library files in `library\`:

| File | Use it when |
|---|---|
| `client_lib.lib` | You want the DLL (`client_lib.dll` must ship with your app) |
| `client_lib_static.lib` | You want a single self-contained `.exe` (define `PLC_STATIC_BUILD`) |
| `ascii_protocol.lib` | Normally not needed — `client_lib` links it for you |
| `ascii_protocol_static.lib` | Same, for the static build |
| `cpp_wrapper.lib` | You use the C++ `MPlc::Client` class |

## 1.4 Headers

| Header | Provides |
|---|---|
| `plc_client.h` | The protocol-neutral C API: client lifecycle, connection, register/discrete/random operations, PLC control, callbacks |
| `plc_client_ascii.h` | The ASCII (FBs series) additions: `FATEK_BUILD_NAME`, ASCII command/error codes and `PlcDetailSystemStatus` |
| `fatek_ascii_protocol.h` | Frame constants, command strings, error characters, LRC helpers |
| `fatek_ascii_address_parser.h` | ASCII address parsing and formatting |
| `fatek_lrc.h` | LRC calculation and verification |
| `MPlcClient.hpp` | The C++ `MPlc::Client` wrapper |

A C program includes the header of the protocol it builds against; that header
pulls in `plc_client.h` for you:

```c
#include "plc_client_ascii.h"
```

A C++ program includes just:

```cpp
#include "MPlcClient.hpp"
```

Including `plc_client.h` on its own is still valid and gives you the
protocol-neutral API, but you would then have to include `plc_client_ascii.h`
as well to reach the ASCII-specific declarations.

## 1.5 Protocol build modes

The SDK is compiled for one protocol at a time and there is no runtime
selection. The protocol header is the only thing that differs between the two
packages, and the CMake package config supplies the matching
`FATEK_BUILD_ASCII=1` definition through the imported target:

| Mode | Macro | Header installed |
|---|---|---|
| ASCII (this package) | `FATEK_BUILD_ASCII=1` | `plc_client.h` + `plc_client_ascii.h` |

Because the macro arrives through the imported target's
`INTERFACE_COMPILE_DEFINITIONS`, you do **not** need to add `-DFATEK_BUILD_ASCII`
yourself when you use `find_package`. If you link the libraries by hand
(no CMake), add it manually:

```text
cl /DFATEK_BUILD_ASCII=1 /I"include" myapp.c /link client_lib.lib ascii_protocol.lib ws2_32.lib
```

## 1.6 Transport

| Transport | Header value | Notes |
|---|---|---|
| Serial (RS-232) | `CONNECTION_SERIAL` | **The normal way to reach an FBs PLC.** 9600 7E1 |
| USB (USB-to-serial) | `CONNECTION_USB` | Appears as a COM port; same parameters as serial |
| Ethernet (TCP) | `CONNECTION_ETHERNET` | Only on FBs models with an Ethernet port, via a serial-to-TCP gateway |

!!! note "Serial parameters for FBs series"
    The FATEK default is **9600 baud, 7 data bits, 1 stop bit, even parity**.
    This differs from the M-Series Binary package (9600 8N1), so check the PLC
    port setting before connecting.

The library uses the Windows serial API and Winsock (`ws2_32`); it needs no
extra configuration.

## 1.7 Station numbers

FBs PLCs use a station number in the range **0 – 254** (`0xFE`). Station `0` is
broadcast in some protocols; for normal request/response use the station
number configured in the PLC (usually `1`).

A station mismatch is reported by the PLC as error character `'6'`
(`ERR_ID_MISMATCH`), not as a transport failure — see
[4. API Reference](04_api_reference.html#48-protocol-error-codes).

## 1.8 Threading model

A `PlcClient*` handle is internally locked: calls from different threads are
serialised, so you may share one client across threads. Calls on the **same**
client are not concurrent — a slow read blocks other reads. If you need
parallel polling, create one client per PLC (or per connection).

The C++ `MPlc::Client` is non-copyable; move it if you need to store it in a
container.

## 1.9 Next step

Continue with [2. Quick Start](02_quickstart.html) to connect and exchange
your first register values.
