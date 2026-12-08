# 3. Building from Source

The SDK ships its own sources under `src\`, each module with a complete
`CMakeLists.txt`. You can rebuild any module on its own — useful for debugging
into the library, for applying a patch, or for building with a different
toolchain or architecture than the prebuilt binaries.

## 3.1 What is in `src\`

| Folder | Produces | Notes |
|---|---|---|
| `src\client_lib\` | `client_lib.dll` + `client_lib_static.lib` | Transport (TCP/serial) and the whole public API |
| `src\ascii_protocol\` | `ascii_protocol.dll` + `ascii_protocol_static.lib` | ASCII framing, LRC, address parsing |
| `src\cpp_wrapper\` | `cpp_wrapper.lib` (static) | The C++ `MPlc::Client` wrapper |
| `src\resources\` | – | `*.rc.in` version-resource templates |

`src\` has no top-level `CMakeLists.txt` on purpose: each module is a
standalone project. `client_lib` is the entry point, because it is the one that
pulls the protocol module in for you.

## 3.2 Building the client library (recommended entry point)

`client_lib`'s `CMakeLists.txt` detects that it is being configured standalone
and adds the protocol module itself, so one command is enough:

```bat
cd "C:\Program Files\FATEK\PLC_SDK\ASCII\x64\src"
cmake -S client_lib -B build-client -G "Visual Studio 17 2022" -A x64 ^
      -DFATEK_PROTOCOL=ASCII
cmake --build build-client --config Release --parallel
```

Result:

```text
build-client\bin\client_lib.dll
build-client\bin\ascii_protocol.dll
build-client\lib\client_lib.lib
build-client\lib\client_lib_static.lib
build-client\lib\ascii_protocol.lib
build-client\lib\ascii_protocol_static.lib
```

### The `FATEK_PROTOCOL` option

| Value | Builds | Use for |
|---|---|---|
| `ASCII` | client_lib + ascii_protocol | This package |
| `BINARY` | client_lib + packet_maker | The M-Series package |

!!! warning "Pass `-DFATEK_PROTOCOL=ASCII` explicitly"
    When the module is configured standalone and the option is not given, it
    defaults to `BINARY` and prints a notice in the configure output. That
    default is wrong for this package — it would look for `packet_maker`, which
    is not shipped here.

### Architecture

Use `-A x64` or `-A Win32`. The bitness of the libraries you build must match
the bitness of the application that links them, and the bitness of any Python
installation if you also build the Python bindings.

## 3.3 Building the C++ wrapper

```bat
cd "...\src"
cmake -S cpp_wrapper -B build-cpp -G "Visual Studio 17 2022" -A x64 ^
      -DFATEK_PROTOCOL=ASCII
cmake --build build-cpp --config Release --parallel
```

The wrapper is a **static** library. It needs the client library and the
protocol library at link time; when built standalone it adds them itself, and
the output lands in `build-cpp\lib\Release\cpp_wrapper.lib`.

## 3.4 Building the protocol module alone

Normally you do not need this — `client_lib` already builds it. It is useful
when you only want the frame-level API (`fatek_ascii_build_query`,
`fatek_ascii_parse_response`, `fatek_lrc_calculate`):

```bat
cmake -S ascii_protocol -B build-ap -G "Visual Studio 17 2022" -A x64 ^
      -DFATEK_PROTOCOL=ASCII
cmake --build build-ap --config Release --parallel
```

Outputs go to `build-ap\Release\` (`ascii_protocol.dll`,
`ascii_protocol.lib`, `ascii_protocol_static.lib`) because this module sets no
output directory of its own.

## 3.5 Using your own build instead of the prebuilt DLLs

Point your application at the folder you built:

```cmake
# Use the libraries you just built, not the ones in <install>\library
include_directories("C:/build/client_lib/include"
                    "C:/build/ascii_protocol/include")

add_executable(myapp main.c)
target_compile_definitions(myapp PRIVATE FATEK_BUILD_ASCII=1)
target_link_libraries(myapp PRIVATE
    "C:/build/client_lib/lib/client_lib_static.lib"
    "C:/build/ascii_protocol/lib/ascii_protocol_static.lib"
    ws2_32)
```

For a static build, also define `PLC_STATIC_BUILD` so the headers do not
apply `__declspec(dllimport)`:

```cmake
target_compile_definitions(myapp PRIVATE PLC_STATIC_BUILD)
```

| Build | Compile definitions |
|---|---|
| Dynamic (DLL) | `FATEK_BUILD_ASCII=1` |
| Static | `FATEK_BUILD_ASCII=1` **and** `PLC_STATIC_BUILD` |

## 3.6 Static linking

Linking statically gives you a single `.exe` with no `client_lib.dll` or
`ascii_protocol.dll` next to it. Both flavours are shipped and both are
exported by the package config, so switching is a one-line change.

### With `find_package` (recommended)

| Dynamic | Static |
|---|---|
| `MPlcSDK::Client` | `MPlcSDK::ClientStatic` |
| `MPlcSDK::ASCII` | `MPlcSDK::ASCIIStatic` |
| `MPlcSDK::CppWrapper` | `MPlcSDK::CppWrapperStatic` |

C:

```cmake
find_package(MPlcSDK REQUIRED)

add_executable(myapp main.c)
target_link_libraries(myapp PRIVATE MPlcSDK::ClientStatic)
```

C++:

```cmake
find_package(MPlcSDK REQUIRED)

add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE MPlcSDK::CppWrapperStatic)
```

Nothing else is required: the `*Static` targets export `PLC_STATIC_BUILD` (and
`FATEK_BUILD_ASCII=1`) as `INTERFACE_COMPILE_DEFINITIONS`, and they already
pull in the matching static protocol library, `Threads::Threads` and `ws2_32`.

!!! warning "Do not mix the two C++ wrappers"
    `cpp_wrapper.lib` is compiled against the **shared** client library, so its
    objects import `plc_client_*` from the DLL. Pairing it with
    `MPlcSDK::ClientStatic` fails at link time with unresolved
    `__imp_plc_client_*` symbols. Use `MPlcSDK::CppWrapperStatic` whenever you
    link the static client library.

### Verifying the result

```bat
dumpbin /DEPENDENTS myapp.exe | findstr /I "client_lib ascii_protocol"
```

No output means the executable carries the SDK code itself. The only
remaining dependencies are `WS2_32.dll`, `KERNEL32.dll` and the Visual C++
runtime (`VCRUNTIME140.dll`, `MSVCP140.dll`), which your application needs in
either mode.

### Building the examples in static mode

The example projects accept `-DMPLC_EXAMPLES_STATIC=ON` and then link the
static targets and skip the DLL copy step:

```bat
cmake -S <install>\examples\c -B build-c -A x64 ^
      -DCMAKE_PREFIX_PATH=<install> -DMPLC_EXAMPLES_STATIC=ON
cmake --build build-c --config Release
```

## 3.7 Version resources

Each module generates its own `.rc` file in **its own** binary directory from
the template in `src\resources\`. This is deliberate: it keeps every module
independently buildable, with no dependency on the root build directory.

| Template | Used by | Selected when |
|---|---|---|
| `client_lib_version.rc.in` | client_lib | always |
| `ascii_protocol_version.rc.in` | ascii_protocol | `FATEK_PROTOCOL` is ASCII |

If you add a module, follow the same pattern rather than referencing the
top-level build directory.

### Where the version number comes from

The version is **not** written into any `CMakeLists.txt`. It lives in
`sdk_version.ini` at the repository root (installed as
`<prefix>\src\sdk_version.ini`), one set of keys per protocol package:

```ini
ascii_major = 1
ascii_minor = 3
ascii_patch = 0
ascii_build = 0
```

`cmake/Version.cmake` reads that file and produces `PRODUCT_VERSION_*`, which
feeds the `project()` version, the `.rc` templates above, the package config
(`MPlcSDKConfigVersion.cmake`) and the installer file name. Because every module
`CMakeLists.txt` resolves the version through the same file, a module you build
standalone from `src\` reports exactly the version it was shipped with.

To bump the release, edit `sdk_version.ini` once and re-configure. Do not edit
the version inside a module.


## 3.8 Compiler settings worth knowing

| Setting | Why |
|---|---|
| `/utf-8` | The sources contain non-ASCII characters in comments; without this MSVC emits C4819 and may mis-decode string literals |
| C11 / C++17 | Required by the public headers |
| `ws2_32` | Winsock, needed by the TCP transport |
| `setupapi` | Needed by the serial/USB port enumeration |
| `Threads::Threads` | The C++ wrapper uses `std::thread` for subscriptions |

## 3.9 Verifying your build

```bat
cd build-client
cmake --build . --config Release --parallel
```

A clean build prints no `C4819` warnings and produces both a `.dll` and a
`.lib` for each shared module.

A useful smoke test without a PLC: the loopback example sends a frame and shows
the raw response, so you can confirm the port opens even when the station ID is
wrong.

## 3.10 Next step

[4. API Reference](04_api_reference.html) documents every function in detail.
