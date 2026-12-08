# FATEK PLC Communication SDK

FATEK's own open-source communication SDK for FATEK programmable logic
controllers. It is written in C with a C++17 wrapper on top and optional Python
and C# bindings, and it is derived from the open protocol specifications FATEK
publishes for its controllers. It covers the two FATEK protocol families and is
shipped as two independent products:

| Product | Target PLCs | Protocol on the wire |
|---|---|---|
| **FATEK Binary SDK** | M Series | Binary frames, `0x51` query / `0x52` response, CRC16 |
| **FATEK ASCII SDK** | FBs Series | ASCII frames, `STX … ETX` with an LRC checksum |

Both packages expose the same API surface, so application code stays the same
apart from the device-type constants of the protocol it talks to. A build
produces exactly one protocol — there is no combined mode.

Current release: **1.3.1** (per product, see [`sdk_version.ini`](Communication_API/sdk_version.ini)).

**Other languages:** [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md)

---

## 1. What the SDK provides

### Communication

- **Transports** — Ethernet (TCP) and serial. `CONNECTION_USB` is handled by the
  serial path, which is what FATEK USB adapters present.
- **Connection management** — connect / disconnect, configurable timeout and
  retry count, station ID, optional connection-status and error callbacks.
- **Thread safety** — the client serialises each request internally, so a single
  client instance can be shared by several threads in a SCADA or HMI host.

### Protocol coverage

| Code | Operation | Binary | ASCII |
|---|---|:--:|:--:|
| `40` | System status | ✔ | ✔ |
| `41` | RUN / STOP | ✔ | ✔ |
| `42` | Single discrete control | ✔ | ✔ |
| `43` | Read enable / disable status | ✔ | ✔ |
| `44` | Read discrete (batch) | ✔ | ✔ |
| `45` | Write discrete (batch) | ✔ | ✔ |
| `46` | Read register | ✔ | ✔ |
| `47` | Write register | ✔ | ✔ |
| `48` | Random read (mixed devices) | ✔ | ✔ |
| `49` | Random write (mixed devices) | ✔ | ✔ |
| `4E` | Loopback test | ✔ | ✔ |
| `53` | Detail system status | – | ✔ |

### API layers

| Layer | Header | Notes |
|---|---|---|
| C | `plc_client.h` + `plc_client_binary.h` / `plc_client_ascii.h` | The ABI. Pure C, no exceptions |
| C++17 | `MPlcClient.hpp` | `MPlc::Client`, RAII, `std::vector`, typed reads, callbacks and polling subscriptions |
| Python | `mplc.pyd` | pybind11 module, `import mplc` |
| C# / .NET | `MPlcSDK.dll` | `MPlc.PlcClient`, `IDisposable`, P/Invoke over the C ABI |

`plc_client.h` is protocol-neutral; the per-protocol header defines the device
constants and build name. Only the header matching the installed package ships.

### Convenience features

- **String addresses** — `readUInt16("D100")`, `readFloat("DR100")`,
  `readBit("M10")`, with a parser for every supported device prefix.
- **Extended device types** — 16-bit (`D`, `R`, `F`, `WX`…`WC`, `RT`, `RC`) and
  32-bit (`DD`, `DR`, `DF`, `DWX`…`DWC`, `DRT`, `DRC`) in one enum.
- **Typed access** — `uint16`, `int16`, `uint32`, `int32`, `float`, `bool`, on
  both string addresses and `(type, address)` pairs.
- **Polling subscriptions** — `subscribeRegister` / `subscribeDiscrete` with a
  callback and an interval, plus `unsubscribe` / `unsubscribeAll`.

### Tools and samples

- **Examples** — C, C++, Python and C# sample programs covering reads, writes,
  batch and discrete operations, random access, control, loopback and
  enable-status. Installed as `MPLC_examples\` (Binary) or
  `FBs_ASCII_examples\` (ASCII).
- **Tools** — the interactive CLI test utility, plus the Qt GUI debug tool when
  it was built and packaged. Installed as `MPLC_Debug_tools\` or
  `FBs_ASCII_Debug_tools\`.
- **HTML user manual** (`docs\index.html`), generated from Markdown.

---

## 2. Environment requirements

### Supported platform

| Item | Requirement |
|---|---|
| Operating system | Windows 10 / Windows 11 (the platform this SDK is built, tested and packaged for) |
| Architecture | x64 **or** x86 — separate packages, and the bitness of your application must match |
| C compiler | MSVC, C11 or newer |
| C++ compiler | MSVC, C++17 or newer (C++ wrapper only) |
| Build system | CMake 3.16 or newer, if you use the shipped package config |
| Runtime | Visual C++ Redistributable 2015-2026 matching your architecture |

The transport sources contain POSIX branches (Linux serial `termios`, BSD
sockets), but only the Windows packages are produced and supported. Treat Linux
as untested: no installer, no CI and no validation run covers it.

### Toolset used for the prebuilt binaries

| Property | Value |
|---|---|
| Compiler | MSVC 19.52 (`cl` 14.52.37025), toolset `v145` |
| `_MSC_VER` | `1952` |
| CRT linkage | dynamic (`/MD`), Release configuration |
| Source charset | UTF-8 (`/utf-8`) |

Because the DLLs link the dynamic CRT, the target machine needs a Visual C++
Redistributable at least as new as the toolset above.

### Toolset compatibility of the libraries you link

| You link | Must your build use the same toolset? |
|---|---|
| C API (`client_lib.lib` / `.dll`) | **No** — the exported symbols are a plain C ABI; an older MSVC can link and call them |
| C++ wrapper (`cpp_wrapper.lib`) | **Yes, `v145` or newer** — the wrapper is header + template heavy, so an older toolset fails at link time on CRT symbols it does not provide |

If you must stay on an older toolset, rebuild the C++ wrapper from the sources
shipped in `<install>\src\cpp_wrapper` with your own compiler; the C layer does
not need that treatment.

### Optional components

| Component | Requirement |
|---|---|
| Python bindings | Python 3.8+ whose bitness matches the package (64-bit package → 64-bit interpreter) |
| C# bindings | .NET 10 SDK — the binding and its example target `net10.0` |
| GUI debug tool | Qt 5 (Binary package) or Qt 6 (ASCII package); the SDK core has **no** Qt dependency |

### Runtime files

`client_lib.dll` and the protocol DLL (`packet_maker.dll` or
`ascii_protocol.dll`) must be resolvable when your `.exe` starts — either next to
it, or on `PATH` via the optional environment variables the installer can set:

```text
FATEK_BINARY_SDK_x64_ROOT / _BIN / _LIB / _INCLUDE / _BINDINGS
FATEK_ASCII_SDK_x64_ROOT  / _BIN / _LIB / _INCLUDE / _BINDINGS
```

---

## 3. Installation

Two installers exist per protocol, one per architecture:

```text
Fatek_Binary_x64_Setup_V1.3.1.exe
Fatek_Binary_x86_Setup_V1.3.1.exe
Fatek_ASCII_x64_Setup_V1.3.1.exe
Fatek_ASCII_x86_Setup_V1.3.1.exe
```

Released packages are collected in [`release/`](release/), one folder per version
and protocol:

```text
release\1.3.1\Binary\x64\Fatek_Binary_x64_Setup_V1.3.1.exe
release\1.3.1\Binary\x86\Fatek_Binary_x86_Setup_V1.3.1.exe
release\1.3.1\ASCII\x64\Fatek_ASCII_x64_Setup_V1.3.1.exe
release\1.3.1\ASCII\x86\Fatek_ASCII_x86_Setup_V1.3.1.exe
```

Default destination: `C:\Program Files\FATEK\PLC_SDK\{Binary|ASCII}\{x64|x86}`.

### Installed layout

`<install>` below is the CMake install tree. The installer copies it verbatim
and only renames two folders for the end user — `examples\` becomes
`MPLC_examples\` (Binary) / `FBs_ASCII_examples\` (ASCII), and `tools\` becomes
`MPLC_Debug_tools\` / `FBs_ASCII_Debug_tools\`.

```text
<install>\
├── bin\                 client_lib.dll + protocol DLL
├── library\             client_lib.lib, client_lib_static.lib, protocol libs,
│                        cpp_wrapper.lib, cpp_wrapper_static.lib, mplc.lib
├── include\             plc_client.h, protocol header, MPlcClient.hpp, parsers
├── lib\cmake\MPlcSDK\   MPlcSDKConfig.cmake and exported targets
├── src\                 full sources of every module, each with its own
│                        CMakeLists.txt, plus sdk_version.ini and cmake\Version.cmake
├── examples\{c,cpp,python,csharp}\
├── tools\               interactive CLI test utility (+ GUI debug tool if built)
├── docs\                HTML manual for this protocol only
└── library_bindings\    python\ and csharp\ (+ their native DLLs), when installed
```

`src\` is deliberately complete: every module can be configured standalone with
`cmake -S <install>\src\client_lib -B build`, which is also how you rebuild the
C++ wrapper with a different toolset.

---

## 4. Using the SDK from CMake

```cmake
find_package(MPlcSDK REQUIRED)          # or -DCMAKE_PREFIX_PATH=<install>

add_executable(app main.cpp)
target_link_libraries(app PRIVATE MPlcSDK::CppWrapper)
```

| Imported target | Kind | Use it for |
|---|---|---|
| `MPlcSDK::CppWrapper` | static lib | C++ code, DLL deployment |
| `MPlcSDK::CppWrapperStatic` | static lib | C++ code, single self-contained `.exe` |
| `MPlcSDK::Client` | shared | C code, or C++ calling the C API |
| `MPlcSDK::ClientStatic` | static lib | C code, single self-contained `.exe` |
| `MPlcSDK::Binary` / `MPlcSDK::ASCII` | shared | Only when calling frame-level functions directly |
| `MPlcSDK::BinaryStatic` / `MPlcSDK::ASCIIStatic` | static lib | Same, self-contained |

The `*Static` targets carry `PLC_STATIC_BUILD` and the protocol define as
interface requirements, so no extra compile definitions are needed. Do not mix
the static libraries into a `/MT` build — they are compiled with `/MD`.

---

## 5. Minimal example

```cpp
#include <iostream>
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;

    MPlc::ConnectionParams params;
    params.ipAddress  = "192.168.2.4";   // your PLC
    params.port       = 501;
    params.stationId  = 1;
    params.timeoutMs  = 3000;
    params.retryCount = 3;

    client.connect(params);
    std::cout << "connected: " << client.protocolName() << "\n";

    client.writeUInt16("D100", 1234);
    std::cout << "D100 = " << client.readUInt16("D100") << "\n";

    client.disconnect();
    return 0;
}
```

The C equivalent uses `plc_client_create()` / `plc_client_connect()` /
`plc_client_read_string()`. The bindings expose the same operations with their
language's conventions — Python mirrors the wrapper (`client.connect(params)`,
`client.read_uint16("D100")`), while C# offers explicit
`ConnectEthernet(...)` / `ConnectSerial(...)` overloads and
`ReadUInt16("D100")`. See the installed manual for the full API reference.

---

## 6. Building from source

```bat
cmake -S Communication_API -B build-binary -G "Visual Studio 18 2026" -A x64 ^
      -DFATEK_PROTOCOL=BINARY
cmake --build build-binary --config Release --parallel
ctest --test-dir build-binary -C Release
```

Replace `-DFATEK_PROTOCOL=BINARY` with `ASCII` (and the build directory name)
for the other product. `-A Win32` builds the x86 variant. Useful options:

| Option | Default | Effect |
|---|---|---|
| `FATEK_PROTOCOL` | `BINARY` | Selects the protocol; exactly one at a time |
| `BUILD_TESTS` | `ON` | Unit tests: 9 defined for Binary (one, `test_multi_thread`, registered but disabled) and 4 for ASCII |
| `BUILD_EXAMPLES` | `ON` | Sample programs |
| `BUILD_CPP_WRAPPER` | `ON` | `MPlc::Client` wrapper |
| `BUILD_PYTHON_BINDINGS` | `ON` | `mplc.pyd`, needs a matching-bitness Python |
| `BUILD_CSHARP_BINDINGS` | `ON` | `MPlcSDK.dll`, needs the .NET SDK |
| `BUILD_DEBUG_TOOL` | `OFF` | Qt GUI debug tool |
| `INSTALL_LIBRARY_SOURCES` | `ON` | Ship `src\` with the SDK |
| `INSTALL_BINDINGS` | `ON` | Install Python/C# into the separate binding prefix |
| `INSTALL_EXAMPLES` / `INSTALL_TOOLS` / `INSTALL_DOCS` | `ON` | Install the corresponding folder |

The release version is not edited in any `CMakeLists.txt` — it is read from
`sdk_version.ini` and flows into the version resources, the package config, the
installer file name and the HTML manual. The two bindings read the same file, so
`MPlcSDK.dll` and `mplc.pyd` report the version of the native libraries they
wrap (`mplc.__version__`, the assembly and file version). See
[`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md).

Installer packaging is driven by
[`Communication_API/installer/build-installers.ps1`](Communication_API/installer/build-installers.ps1),
which builds and installs each protocol/architecture combination and then calls
NSIS. [`Communication_API/installer/publish-release.ps1`](Communication_API/installer/publish-release.ps1)
then copies the resulting installers into the versioned tree under
[`release/`](release/), naming the folder from `sdk_version.ini`.

---

## 7. Testing

Two levels of testing exist in the repository.

**Unit tests** (`ctest`) — protocol codec, CRC / LRC, address parsers, data-type
conversion, discrete and random-access frame building, control commands, loopback
and enable status. They need no PLC:

```bat
ctest --test-dir build-binary -C Release --output-on-failure
```

Binary defines 9 tests (`test_multi_thread` is registered but disabled by
default); ASCII defines 4 (`test_ascii_lrc`, `test_ascii_address_parser`,
`test_ascii_protocol`, `test_ascii_known_vectors`).

**Full-coverage suite** (`tests_full_coverage/`) — walks every device type and
address range against **real hardware**, in both protocols, and writes an HTML
report into `tests_full_coverage/reports/`. Build and run instructions, the
coverage matrix and the interpretation of skipped/failed addresses are in
[`tests_full_coverage/TEST_DESCRIPTION.md`](Communication_API/tests_full_coverage/TEST_DESCRIPTION.md).

---

## 8. Documentation

| Document | Content |
|---|---|
| `docs\index.html` (installed) | The manual for that protocol: environment, quick start, build from source, API reference, bindings |
| [`Communication_API/docs/manual/`](Communication_API/docs/manual/) | Markdown source of the manual + the HTML generator |
| [`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md) | How the manual is built and how the version reaches it |

The manual is generated per protocol, so a Binary installer never documents ASCII
device types and vice versa.

---

## 9. Protocol reference

This SDK is **FATEK's own API**, released as open source. It is not a third-party
reimplementation: it is developed and maintained by **FATEK AUTOMATION CORP.**
from the protocol specifications the company publishes for its controllers.

Command codes, frame layouts, device ranges and error codes therefore follow the
open FATEK protocol documents for the M Series and FBs Series, available from the
technical / download section of <https://www.fatek.com/>. Those documents are the
authoritative reference for the wire format; this repository is the reference for
the API built on top of it.

Where the SDK intentionally narrows or annotates the specification — for example
which device prefixes the address parser accepts, or that `53` detail system
status exists only on the ASCII side — the installed manual states it explicitly.

---

## 10. Status

- Binary (M Series): all commands listed in section 1 implemented; unit tests
  pass, and the implementation has been exercised against real M-Series hardware.
- ASCII (FBs Series): all commands listed in section 1 implemented, including
  `53` detail system status; unit tests pass.

Release **1.3.1**. Published packages are collected under
[`release/`](release/) — see [`release/README.md`](release/README.md) for the
folder layout.
