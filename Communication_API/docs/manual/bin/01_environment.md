# 1. Library Environment

This chapter describes what the FATEK Binary SDK (M Series) needs in order to
be built against and to run.

## 1.1 What this SDK is

The SDK talks to FATEK M-Series PLCs over the **Binary protocol** (the
`0x51`/`0x52` framed protocol with CRC16). It is a native C library with a
thin C++ wrapper on top; the C# and Python bindings are described in
[chapter 5](05_bindings.html).

| Layer | Artifact | Language |
|---|---|---|
| Core client (transport + API) | `client_lib.dll` / `client_lib.lib` | C |
| Binary protocol codec | `packet_maker.dll` / `packet_maker.lib` | C |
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
C:\Program Files\FATEK\PLC_SDK\Binary\x64
```

| Folder | Contents | Needed at build time | Needed at run time |
|---|---|---|---|
| `bin\` | `client_lib.dll`, `packet_maker.dll` | – | yes |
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
| `packet_maker.lib` | Normally not needed — `client_lib` links it for you |
| `packet_maker_static.lib` | Same, for the static build |
| `cpp_wrapper.lib` | You use the C++ `MPlc::Client` class |

## 1.4 Headers

| Header | Provides |
|---|---|
| `plc_client.h` | The protocol-neutral C API: client lifecycle, connection, register/discrete/random operations, PLC control, callbacks |
| `plc_client_binary.h` | The Binary (M series) additions: `FATEK_BUILD_NAME` and the `packet_maker` command/error codes |
| `fatek_protocol.h` | Frame constants, command codes, error codes, CRC helpers |
| `address_parser.h` | Device-type constants and string-address parsing |
| `MPlcClient.hpp` | The C++ `MPlc::Client` wrapper |

A C program includes the header of the protocol it builds against; that header
pulls in `plc_client.h` for you:

```c
#include "plc_client_binary.h"
```

A C++ program includes just:

```cpp
#include "MPlcClient.hpp"
```

Including `plc_client.h` on its own is still valid and gives you the
protocol-neutral API, but you would then have to include `plc_client_binary.h`
as well to reach the Binary-specific declarations.

## 1.5 Protocol build modes

The SDK is compiled for one protocol at a time and there is no runtime
selection. The protocol header is the only thing that differs between the two
packages, and the CMake package config supplies the matching
`FATEK_BUILD_BINARY=1` definition through the imported target:

| Mode | Macro | Header installed |
|---|---|---|
| Binary (this package) | `FATEK_BUILD_BINARY=1` | `plc_client.h` + `plc_client_binary.h` |

Because the macro arrives through the imported target's
`INTERFACE_COMPILE_DEFINITIONS`, you do **not** need to add `-DFATEK_BUILD_BINARY`
yourself when you use `find_package`. If you link the libraries by hand
(no CMake), add it manually:

```text
cl /DFATEK_BUILD_BINARY=1 /I"include" myapp.c /link client_lib.lib packet_maker.lib ws2_32.lib
```

## 1.6 Networking and transport

| Transport | Header value | Notes |
|---|---|---|
| Ethernet (TCP) | `CONNECTION_ETHERNET` | FATEK M-Series default TCP port is **501** |
| Serial (RS-232) | `CONNECTION_SERIAL` | 9600 8N1 by default for M-Series |
| USB (USB-to-serial) | `CONNECTION_USB` | Appears as a COM port; same parameters as serial |

The library uses Winsock (`ws2_32`) and the Windows serial API; it needs no
extra configuration, but your firewall must allow outbound TCP to the PLC.

## 1.7 Threading model

A `PlcClient*` handle is internally locked: calls from different threads are
serialised, so you may share one client across threads. Calls on the **same**
client are not concurrent — a slow read blocks other reads. If you need
parallel polling, create one client per PLC (or per connection).

The C++ `MPlc::Client` is non-copyable; move it if you need to store it in a
container.

## 1.8 Next step

Continue with [2. Quick Start](02_quickstart.html) to connect and exchange
your first register values.
