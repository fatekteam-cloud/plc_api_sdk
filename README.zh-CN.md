# FATEK PLC 通信 SDK

FATEK 自家开发并开源的 PLC 通信 SDK。以 C 语言实现，上层提供 C++17 封装，另含可选的
Python 与 C# 绑定；内容依据 FATEK 对外公开的通信协议文件整理而成。SDK 覆盖 FATEK 两大
协议族，并以两个彼此独立的产品形式发布：

| 产品 | 目标 PLC | 线路上的协议 |
|---|---|---|
| **FATEK Binary SDK** | M 系列 | 二进制帧，`0x51` 查询 / `0x52` 响应，CRC16 |
| **FATEK ASCII SDK** | FBs 系列 | ASCII 帧，`STX … ETX` 加 LRC 校验 |

两个产品包的 API 面完全一致，因此应用代码只在设备类型常量上有所差别。一次构建只会产生
一种协议——不存在混合（combined）模式。

当前版本：**1.3.2**（各产品独立版本，见 [`sdk_version.ini`](Communication_API/sdk_version.ini)）。

**其他语言版本：** [English](README.md) · [繁體中文](README.zh-TW.md)

---

## 1. SDK 提供的能力

### 通信

- **传输层** —— 以太网（TCP）与串口。`CONNECTION_USB` 走串口通路，这正是 FATEK USB
  适配器对外呈现的方式。
- **连接管理** —— 连接 / 断开、可配置的超时与重试次数、站号，以及可选的连接状态回调
  与错误回调。
- **线程安全** —— 客户端内部对每次请求串行化，因此单个客户端实例可被 SCADA / HMI 宿主
  中的多个线程共享。

### 协议覆盖

| 命令码 | 操作 | Binary | ASCII |
|---|---|:--:|:--:|
| `40` | 系统状态 | ✔ | ✔ |
| `41` | RUN / STOP | ✔ | ✔ |
| `42` | 单点离散控制 | ✔ | ✔ |
| `43` | 读取启用 / 禁用状态 | ✔ | ✔ |
| `44` | 批量读取离散点 | ✔ | ✔ |
| `45` | 批量写入离散点 | ✔ | ✔ |
| `46` | 读取寄存器 | ✔ | ✔ |
| `47` | 写入寄存器 | ✔ | ✔ |
| `48` | 随机读取（混合设备） | ✔ | ✔ |
| `49` | 随机写入（混合设备） | ✔ | ✔ |
| `4E` | 回环测试 | ✔ | ✔ |
| `53` | 详细系统状态 | – | ✔ |

### API 分层

| 层次 | 头文件 | 说明 |
|---|---|---|
| C | `plc_client.h` + `plc_client_binary.h` / `plc_client_ascii.h` | 二进制接口（ABI），纯 C，不抛异常 |
| C++17 | `MPlcClient.hpp` | `MPlc::Client`，RAII、`std::vector`、类型化读写、回调与轮询订阅 |
| Python | `mplc.pyd` | pybind11 模块，`import mplc` |
| C# / .NET | `MPlcSDK.dll` | `MPlc.PlcClient`，`IDisposable`，通过 P/Invoke 调用 C ABI |

`plc_client.h` 与协议无关；各协议头文件定义设备常量与构建名称。安装包中只会附带与自身
协议相符的那一个头文件。

### 便利功能

- **字符串地址** —— `readUInt16("D100")`、`readFloat("DR100")`、`readBit("M10")`，
  并为所有受支持的设备前缀提供解析器。
- **扩展设备类型** —— 16 位（`D`、`R`、`F`、`WX`…`WC`、`RT`、`RC`）与 32 位
  （`DD`、`DR`、`DF`、`DWX`…`DWC`、`DRT`、`DRC`）统一在一个枚举中。
- **类型化访问** —— `uint16`、`int16`、`uint32`、`int32`、`float`、`bool`，字符串地址与
  `(类型, 地址)` 两种写法都支持。
- **轮询订阅** —— `subscribeRegister` / `subscribeDiscrete` 带回调与间隔，另有
  `unsubscribe` / `unsubscribeAll`。

### 工具与示例

- **示例** —— C、C++、Python、C# 示例程序，涵盖读取、写入、批量与离散操作、随机访问、
  控制、回环与启用状态。安装后位于 `MPLC_examples\`（Binary）或
  `FBs_ASCII_examples\`（ASCII）。
- **工具** —— 交互式命令行测试工具，以及（在构建并打包时）Qt 图形化调试工具。安装后
  位于 `MPLC_Debug_tools\` 或 `FBs_ASCII_Debug_tools\`。
- **HTML 使用手册**（`docs\index.html`），由 Markdown 生成。

---

## 2. 环境需求

### 支持的平台

| 项目 | 要求 |
|---|---|
| 操作系统 | Windows 10 / Windows 11（本 SDK 的构建、测试与打包平台） |
| 架构 | x64 **或** x86 —— 两者为独立安装包，应用程序位数必须与 SDK 一致 |
| C 编译器 | MSVC，C11 或更新 |
| C++ 编译器 | MSVC，C++17 或更新（仅 C++ 封装需要） |
| 构建系统 | CMake 3.16 或更新（仅在使用随附的 package config 时需要） |
| 运行库 | 与架构匹配的 Visual C++ Redistributable 2015-2026 |

传输层源码中含有 POSIX 分支（Linux 串口 `termios`、BSD socket），但只产出并支持 Windows
安装包。Linux 请视为未经验证：没有安装包、没有 CI，也没有任何验证运行覆盖它。

### 预编译二进制所用的工具集

| 属性 | 值 |
|---|---|
| 编译器 | MSVC 19.52（`cl` 14.52.37025），工具集 `v145` |
| `_MSC_VER` | `1952` |
| CRT 链接方式 | 动态（`/MD`），Release 配置 |
| 源码字符集 | UTF-8（`/utf-8`） |

由于 DLL 以动态方式链接 CRT，目标机器需要安装不低于上述工具集版本的 Visual C++
Redistributable。

### 你所链接的库的工具集兼容性

| 你链接的是 | 你的构建是否必须使用同一工具集？ |
|---|---|
| C API（`client_lib.lib` / `.dll`） | **不需要** —— 导出符号是纯 C ABI，较旧的 MSVC 也能链接并调用 |
| C++ 封装（`cpp_wrapper.lib`） | **需要 `v145` 或更新** —— 封装大量依赖头文件与模板，旧工具集会在链接阶段因缺少 CRT 符号而失败 |

如果必须停留在旧工具集，可用自己的编译器，从 `<install>\src\cpp_wrapper` 随附的源码重新
构建 C++ 封装；C 层不需要这样处理。

### 可选组件

| 组件 | 要求 |
|---|---|
| Python 绑定 | Python 3.8+，位数必须与安装包一致（64 位包 → 64 位解释器） |
| C# 绑定 | .NET 10 SDK —— 绑定与其示例目标框架均为 `net10.0` |
| 图形化调试工具 | Qt 5（Binary 包）或 Qt 6（ASCII 包）；SDK 核心**不依赖** Qt |

### 运行时文件

`client_lib.dll` 与协议 DLL（`packet_maker.dll` 或 `ascii_protocol.dll`）必须在 `.exe`
启动时能被找到——放在其旁边，或通过安装程序可选设置的环境变量加入 `PATH`：

```text
FATEK_BINARY_SDK_x64_ROOT / _BIN / _LIB / _INCLUDE / _BINDINGS
FATEK_ASCII_SDK_x64_ROOT  / _BIN / _LIB / _INCLUDE / _BINDINGS
```

---

## 3. 安装

每种协议各有两份安装包，对应两种架构：

```text
Fatek_Binary_x64_Setup_V1.3.2.exe
Fatek_Binary_x86_Setup_V1.3.2.exe
Fatek_ASCII_x64_Setup_V1.3.2.exe
Fatek_ASCII_x86_Setup_V1.3.2.exe
```

正式发布的安装包集中放在 [`release/`](release/) 目录，按版本与协议分文件夹：

```text
release\1.3.2\Binary\x64\Fatek_Binary_x64_Setup_V1.3.2.exe
release\1.3.2\Binary\x86\Fatek_Binary_x86_Setup_V1.3.2.exe
release\1.3.2\ASCII\x64\Fatek_ASCII_x64_Setup_V1.3.2.exe
release\1.3.2\ASCII\x86\Fatek_ASCII_x86_Setup_V1.3.2.exe
```

默认安装位置：`C:\Program Files\FATEK\PLC_SDK\{Binary|ASCII}\{x64|x86}`。

### 安装后的目录结构

下文的 `<install>` 指 CMake 安装树。安装程序原样复制该目录，仅对最终用户重命名两个
文件夹——`examples\` 变为 `MPLC_examples\`（Binary）/ `FBs_ASCII_examples\`（ASCII），
`tools\` 变为 `MPLC_Debug_tools\` / `FBs_ASCII_Debug_tools\`。

```text
<install>\
├── bin\                 client_lib.dll + 协议 DLL
├── library\             client_lib.lib、client_lib_static.lib、协议库、
│                        cpp_wrapper.lib、cpp_wrapper_static.lib、mplc.lib
├── include\             plc_client.h、协议头文件、MPlcClient.hpp、解析器
├── lib\cmake\MPlcSDK\   MPlcSDKConfig.cmake 与导出的 target
├── src\                 各模块完整源码，每个模块自带 CMakeLists.txt，
│                        另含 sdk_version.ini 与 cmake\Version.cmake
├── examples\{c,cpp,python,csharp}\
├── tools\               交互式命令行测试工具（若已构建则含图形化调试工具）
├── docs\                仅本协议的 HTML 手册
└── library_bindings\    安装时含 python\ 与 csharp\（及其原生 DLL）
```

`src\` 是刻意做成完整的：每个模块都能独立配置，例如
`cmake -S <install>\src\client_lib -B build`，这也是用不同工具集重新构建 C++ 封装的方式。

---

## 4. 在 CMake 中使用

```cmake
find_package(MPlcSDK REQUIRED)          # 或 -DCMAKE_PREFIX_PATH=<install>

add_executable(app main.cpp)
target_link_libraries(app PRIVATE MPlcSDK::CppWrapper)
```

| 导入 target | 类型 | 适用场景 |
|---|---|---|
| `MPlcSDK::CppWrapper` | 静态库 | C++ 代码，部署 DLL |
| `MPlcSDK::CppWrapperStatic` | 静态库 | C++ 代码，生成单个自包含 `.exe` |
| `MPlcSDK::Client` | 动态库 | C 代码，或 C++ 调用 C API |
| `MPlcSDK::ClientStatic` | 静态库 | C 代码，生成单个自包含 `.exe` |
| `MPlcSDK::Binary` / `MPlcSDK::ASCII` | 动态库 | 仅在直接调用帧级函数时使用 |
| `MPlcSDK::BinaryStatic` / `MPlcSDK::ASCIIStatic` | 静态库 | 同上，自包含 |

`*Static` target 通过 interface 要求自动带上 `PLC_STATIC_BUILD` 与协议宏，无需再手动添加
编译定义。不要把静态库混入 `/MT` 构建——它们是以 `/MD` 编译的。

---

## 5. 最小示例

```cpp
#include <iostream>
#include "MPlcClient.hpp"

int main() {
    MPlc::Client client;

    MPlc::ConnectionParams params;
    params.ipAddress  = "192.168.2.4";   // 你的 PLC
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

C 语言等价写法使用 `plc_client_create()` / `plc_client_connect()` /
`plc_client_read_string()`。各绑定以各自语言的惯例暴露相同操作——Python 与封装一一对应
（`client.connect(params)`、`client.read_uint16("D100")`），C# 则提供显式的
`ConnectEthernet(...)` / `ConnectSerial(...)` 重载与 `ReadUInt16("D100")`。完整 API
参考见安装后的手册。

---

## 6. 从源码构建

```bat
cmake -S Communication_API -B build-binary -G "Visual Studio 18 2026" -A x64 ^
      -DFATEK_PROTOCOL=BINARY
cmake --build build-binary --config Release --parallel
ctest --test-dir build-binary -C Release
```

构建另一个产品时，把 `-DFATEK_PROTOCOL=BINARY` 换成 `ASCII`（构建目录名也一并更换）。
`-A Win32` 构建 x86 版本。常用选项：

| 选项 | 默认值 | 作用 |
|---|---|---|
| `FATEK_PROTOCOL` | `BINARY` | 选择协议；同一时间只能有一种 |
| `BUILD_TESTS` | `ON` | 单元测试：Binary 定义 9 个（其中 `test_multi_thread` 已注册但默认禁用），ASCII 定义 4 个 |
| `BUILD_EXAMPLES` | `ON` | 示例程序 |
| `BUILD_CPP_WRAPPER` | `ON` | `MPlc::Client` 封装 |
| `BUILD_PYTHON_BINDINGS` | `ON` | `mplc.pyd`，需要位数匹配的 Python |
| `BUILD_CSHARP_BINDINGS` | `ON` | `MPlcSDK.dll`，需要 .NET SDK |
| `BUILD_DEBUG_TOOL` | `OFF` | Qt 图形化调试工具 |
| `INSTALL_LIBRARY_SOURCES` | `ON` | 随 SDK 安装 `src\` |
| `INSTALL_BINDINGS` | `ON` | 将 Python/C# 安装到独立的绑定前缀 |
| `INSTALL_EXAMPLES` / `INSTALL_TOOLS` / `INSTALL_DOCS` | `ON` | 安装对应目录 |

发布版本不在任何 `CMakeLists.txt` 中修改——它从 `sdk_version.ini` 读取，并传递到版本
资源、package config、安装包文件名与 HTML 手册。两个语言绑定读的是同一个文件，因此
`MPlcSDK.dll` 与 `mplc.pyd` 报告的版本始终与它们包装的原生库一致（`mplc.__version__`、
程序集版本与文件版本）。详见
[`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md)。

安装包打包由
[`Communication_API/installer/build-installers.ps1`](Communication_API/installer/build-installers.ps1)
驱动：它对每种协议/架构组合执行构建与安装，然后调用 NSIS。随后
[`Communication_API/installer/publish-release.ps1`](Communication_API/installer/publish-release.ps1)
把生成的安装包复制到 [`release/`](release/) 下按版本命名的目录中，版本号取自
`sdk_version.ini`。

---

## 7. 测试

仓库中有两个层级的测试。

**单元测试**（`ctest`）—— 协议编解码、CRC / LRC、地址解析、数据类型转换、离散与随机
访问帧构造、控制命令、回环与启用状态。不需要连接 PLC：

```bat
ctest --test-dir build-binary -C Release --output-on-failure
```

Binary 定义 9 个测试（`test_multi_thread` 已注册但默认禁用）；ASCII 定义 4 个
（`test_ascii_lrc`、`test_ascii_address_parser`、`test_ascii_protocol`、
`test_ascii_known_vectors`）。

**全地址覆盖测试套件**（`tests_full_coverage/`）—— 针对**真实硬件**遍历所有设备类型与
地址范围，两种协议各跑一遍，并将 HTML 报告写入 `tests_full_coverage/reports/`。构建与
运行方法、覆盖矩阵，以及跳过/失败地址的含义，见
[`tests_full_coverage/TEST_DESCRIPTION.md`](Communication_API/tests_full_coverage/TEST_DESCRIPTION.md)。

---

## 8. 文档

| 文档 | 内容 |
|---|---|
| `docs\index.html`（安装后） | 该协议的手册：环境、快速开始、从源码构建、API 参考、语言绑定 |
| [`Communication_API/docs/manual/`](Communication_API/docs/manual/) | 手册的 Markdown 源文件与 HTML 生成器 |
| [`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md) | 手册如何构建，版本信息如何传入 |

手册按协议分别生成，因此 Binary 安装包绝不会写入 ASCII 的设备类型，反之亦然。

---

## 9. 协议参考

本 SDK 就是 **FATEK 自家的 API**，以开源方式发布。它不是第三方的重新实现：它由
**FATEK AUTOMATION CORP.** 依据公司为自家控制器公布的协议文件开发与维护。

因此，命令码、帧格式、设备范围与错误码均遵循 FATEK 为 M 系列与 FBs 系列公开的协议文件，
可从 <https://www.fatek.com/> 的技术 / 下载区取得。这些文件是线路格式的权威依据；本仓库
则是建立在其之上的 API 的参考实现。

若 SDK 有意收窄或补充了规范——例如地址解析器接受哪些设备前缀，或 `53` 详细系统状态仅
存在于 ASCII 一侧——安装后的手册会明确说明。

---

## 10. 状态

- Binary（M 系列）：第 1 节列出的命令已全部实现；单元测试通过，且已在真实 M 系列硬件上
  验证。
- ASCII（FBs 系列）：第 1 节列出的命令已全部实现，包含 `53` 详细系统状态；单元测试通过。

版本 **1.3.2**。正式发布的安装包集中放在
[`release/`](release/) 目录，目录结构见 [`release/README.md`](release/README.md)。
