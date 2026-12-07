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
| `COMBINED` | client_lib + both | One library speaking either protocol |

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

For a static build, also define `PLC_STATIC_BUILD` so `plc_client.h` does not
apply `__declspec(dllimport)`:

```cmake
target_compile_definitions(myapp PRIVATE PLC_STATIC_BUILD)
```

| Build | Compile definitions |
|---|---|
| Dynamic (DLL) | `FATEK_BUILD_ASCII=1` |
| Static | `FATEK_BUILD_ASCII=1` **and** `PLC_STATIC_BUILD` |

## 3.6 Version resources

Each module generates its own `.rc` file in **its own** binary directory from
the template in `src\resources\`. This is deliberate: it keeps every module
independently buildable, with no dependency on the root build directory.

| Template | Used by | Selected when |
|---|---|---|
| `client_lib_version.rc.in` | client_lib | always |
| `ascii_protocol_version.rc.in` | ascii_protocol | `FATEK_PROTOCOL` is ASCII or COMBINED |

If you add a module, follow the same pattern rather than referencing the
top-level build directory.

## 3.7 Compiler settings worth knowing

| Setting | Why |
|---|---|
| `/utf-8` | The sources contain non-ASCII characters in comments; without this MSVC emits C4819 and may mis-decode string literals |
| C11 / C++17 | Required by the public headers |
| `ws2_32` | Winsock, needed by the TCP transport |
| `setupapi` | Needed by the serial/USB port enumeration |
| `Threads::Threads` | The C++ wrapper uses `std::thread` for subscriptions |

## 3.8 Verifying your build

```bat
cd build-client
cmake --build . --config Release --parallel
```

A clean build prints no `C4819` warnings and produces both a `.dll` and a
`.lib` for each shared module.

A useful smoke test without a PLC: the loopback example sends a frame and shows
the raw response, so you can confirm the port opens even when the station ID is
wrong.

## 3.9 Next step

[4. API Reference](04_api_reference.html) documents every function in detail.
