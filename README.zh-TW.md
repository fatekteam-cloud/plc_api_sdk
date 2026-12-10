# FATEK PLC 通訊 SDK

FATEK 自家開發並開源的 PLC 通訊 SDK。以 C 語言實作，上層提供 C++17 封裝，另含可選的
Python 與 C# 綁定；內容依據 FATEK 對外公開的通訊協定文件整理而成。SDK 涵蓋 FATEK 兩大
協定家族，並以兩個彼此獨立的產品形式發佈：

| 產品 | 目標 PLC | 線路上的協定 |
|---|---|---|
| **FATEK Binary SDK** | M 系列 | 二進位框，`0x51` 查詢 / `0x52` 回應，CRC16 |
| **FATEK ASCII SDK** | FBs 系列 | ASCII 框，`STX … ETX` 加 LRC 檢查碼 |

兩個產品包的 API 面完全一致，因此應用程式碼只在裝置類型常數上有所差別。一次建置只會產生
一種協定——不存在混合（combined）模式。

目前版本：**1.3.2**（各產品獨立版本，見 [`sdk_version.ini`](Communication_API/sdk_version.ini)）。

**其他語言版本：** [English](README.md) · [简体中文](README.zh-CN.md)

---

## 1. SDK 提供的能力

### 通訊

- **傳輸層** —— 乙太網路（TCP）與串列埠。`CONNECTION_USB` 走串列通路，這正是 FATEK USB
  轉接器對外呈現的方式。
- **連線管理** —— 連線 / 斷線、可設定的逾時與重試次數、站號，以及可選的連線狀態回呼與
  錯誤回呼。
- **執行緒安全** —— 客戶端內部對每次請求序列化，因此單一客戶端實例可被 SCADA / HMI 宿主
  中的多個執行緒共用。

### 協定涵蓋範圍

| 命令碼 | 操作 | Binary | ASCII |
|---|---|:--:|:--:|
| `40` | 系統狀態 | ✔ | ✔ |
| `41` | RUN / STOP | ✔ | ✔ |
| `42` | 單點離散控制 | ✔ | ✔ |
| `43` | 讀取啟用 / 停用狀態 | ✔ | ✔ |
| `44` | 批次讀取離散點 | ✔ | ✔ |
| `45` | 批次寫入離散點 | ✔ | ✔ |
| `46` | 讀取暫存器 | ✔ | ✔ |
| `47` | 寫入暫存器 | ✔ | ✔ |
| `48` | 隨機讀取（混合裝置） | ✔ | ✔ |
| `49` | 隨機寫入（混合裝置） | ✔ | ✔ |
| `4E` | 迴路測試 | ✔ | ✔ |
| `53` | 詳細系統狀態 | – | ✔ |

### API 分層

| 層次 | 標頭檔 | 說明 |
|---|---|---|
| C | `plc_client.h` + `plc_client_binary.h` / `plc_client_ascii.h` | 二進位介面（ABI），純 C，不拋例外 |
| C++17 | `MPlcClient.hpp` | `MPlc::Client`，RAII、`std::vector`、型別化讀寫、回呼與輪詢訂閱 |
| Python | `mplc.pyd` | pybind11 模組，`import mplc` |
| C# / .NET | `MPlcSDK.dll` | `MPlc.PlcClient`，`IDisposable`，透過 P/Invoke 呼叫 C ABI |

`plc_client.h` 與協定無關；各協定標頭檔定義裝置常數與建置名稱。安裝包中只會附上與自身
協定相符的那一個標頭檔。

### 便利功能

- **字串位址** —— `readUInt16("D100")`、`readFloat("DR100")`、`readBit("M10")`，
  並為所有支援的裝置前綴提供解析器。
- **擴充裝置類型** —— 16 位元（`D`、`R`、`F`、`WX`…`WC`、`RT`、`RC`）與 32 位元
  （`DD`、`DR`、`DF`、`DWX`…`DWC`、`DRT`、`DRC`）統一在一個 enum 中。
- **型別化存取** —— `uint16`、`int16`、`uint32`、`int32`、`float`、`bool`，字串位址與
  `(類型, 位址)` 兩種寫法都支援。
- **輪詢訂閱** —— `subscribeRegister` / `subscribeDiscrete` 帶回呼與間隔，另有
  `unsubscribe` / `unsubscribeAll`。

### 工具與範例

- **範例** —— C、C++、Python、C# 範例程式，涵蓋讀取、寫入、批次與離散操作、隨機存取、
  控制、迴路與啟用狀態。安裝後位於 `MPLC_examples\`（Binary）或
  `FBs_ASCII_examples\`（ASCII）。
- **工具** —— 互動式命令列測試工具，以及（在建置並封裝時）Qt 圖形化除錯工具。安裝後
  位於 `MPLC_Debug_tools\` 或 `FBs_ASCII_Debug_tools\`。
- **HTML 使用手冊**（`docs\index.html`），由 Markdown 產生。

---

## 2. 環境需求

### 支援的平台

| 項目 | 要求 |
|---|---|
| 作業系統 | Windows 10 / Windows 11（本 SDK 的建置、測試與封裝平台） |
| 架構 | x64 **或** x86 —— 兩者為獨立安裝包，應用程式位元數必須與 SDK 一致 |
| C 編譯器 | MSVC，C11 或更新 |
| C++ 編譯器 | MSVC，C++17 或更新（僅 C++ 封裝需要） |
| 建置系統 | CMake 3.16 或更新（僅在使用隨附的 package config 時需要） |
| 執行期程式庫 | 與架構相符的 Visual C++ Redistributable 2015-2026 |

傳輸層原始碼中含有 POSIX 分支（Linux 串列埠 `termios`、BSD socket），但只產出並支援
Windows 安裝包。Linux 請視為未經驗證：沒有安裝包、沒有 CI，也沒有任何驗證執行涵蓋它。

### 預編譯二進位所用的工具集

| 屬性 | 值 |
|---|---|
| 編譯器 | MSVC 19.52（`cl` 14.52.37025），工具集 `v145` |
| `_MSC_VER` | `1952` |
| CRT 連結方式 | 動態（`/MD`），Release 組態 |
| 原始碼字元集 | UTF-8（`/utf-8`） |

由於 DLL 以動態方式連結 CRT，目標機器需要安裝不低於上述工具集版本的 Visual C++
Redistributable。

### 你所連結的程式庫的工具集相容性

| 你連結的是 | 你的建置是否必須使用同一工具集？ |
|---|---|
| C API（`client_lib.lib` / `.dll`） | **不需要** —— 匯出符號是純 C ABI，較舊的 MSVC 也能連結並呼叫 |
| C++ 封裝（`cpp_wrapper.lib`） | **需要 `v145` 或更新** —— 封裝大量依賴標頭檔與樣板，舊工具集會在連結階段因缺少 CRT 符號而失敗 |

如果必須停留在舊工具集，可用自己的編譯器，從 `<install>\src\cpp_wrapper` 隨附的原始碼
重新建置 C++ 封裝；C 層不需要這樣處理。

### 可選元件

| 元件 | 要求 |
|---|---|
| Python 綁定 | Python 3.8+，位元數必須與安裝包一致（64 位元包 → 64 位元解譯器） |
| C# 綁定 | .NET 10 SDK —— 綁定與其範例目標框架皆為 `net10.0` |
| 圖形化除錯工具 | Qt 5（Binary 包）或 Qt 6（ASCII 包）；SDK 核心**不依賴** Qt |

### 執行期檔案

`client_lib.dll` 與協定 DLL（`packet_maker.dll` 或 `ascii_protocol.dll`）必須在 `.exe`
啟動時能被找到——放在其旁邊，或透過安裝程式可選設定的環境變數加入 `PATH`：

```text
FATEK_BINARY_SDK_x64_ROOT / _BIN / _LIB / _INCLUDE / _BINDINGS
FATEK_ASCII_SDK_x64_ROOT  / _BIN / _LIB / _INCLUDE / _BINDINGS
```

---

## 3. 安裝

每種協定各有兩份安裝包，對應兩種架構：

```text
Fatek_Binary_x64_Setup_V1.3.2.exe
Fatek_Binary_x86_Setup_V1.3.2.exe
Fatek_ASCII_x64_Setup_V1.3.2.exe
Fatek_ASCII_x86_Setup_V1.3.2.exe
```

正式發佈的安裝包集中放在 [`release/`](release/) 目錄，依版本與協定分資料夾：

```text
release\1.3.2\Binary\x64\Fatek_Binary_x64_Setup_V1.3.2.exe
release\1.3.2\Binary\x86\Fatek_Binary_x86_Setup_V1.3.2.exe
release\1.3.2\ASCII\x64\Fatek_ASCII_x64_Setup_V1.3.2.exe
release\1.3.2\ASCII\x86\Fatek_ASCII_x86_Setup_V1.3.2.exe
```

預設安裝位置：`C:\Program Files\FATEK\PLC_SDK\{Binary|ASCII}\{x64|x86}`。

### 安裝後的目錄結構

下文的 `<install>` 指 CMake 安裝樹。安裝程式原樣複製該目錄，僅對最終使用者重新命名兩個
資料夾——`examples\` 變成 `MPLC_examples\`（Binary）/ `FBs_ASCII_examples\`（ASCII），
`tools\` 變成 `MPLC_Debug_tools\` / `FBs_ASCII_Debug_tools\`。

```text
<install>\
├── bin\                 client_lib.dll + 協定 DLL
├── library\             client_lib.lib、client_lib_static.lib、協定程式庫、
│                        cpp_wrapper.lib、cpp_wrapper_static.lib、mplc.lib
├── include\             plc_client.h、協定標頭檔、MPlcClient.hpp、解析器
├── lib\cmake\MPlcSDK\   MPlcSDKConfig.cmake 與匯出的 target
├── src\                 各模組完整原始碼，每個模組自帶 CMakeLists.txt，
│                        另含 sdk_version.ini 與 cmake\Version.cmake
├── examples\{c,cpp,python,csharp}\
├── tools\               互動式命令列測試工具（若已建置則含圖形化除錯工具）
├── docs\                僅本協定的 HTML 手冊
└── library_bindings\    安裝時含 python\ 與 csharp\（及其原生 DLL）
```

`src\` 是刻意做成完整的：每個模組都能獨立設定，例如
`cmake -S <install>\src\client_lib -B build`，這也是用不同工具集重新建置 C++ 封裝的方式。

---

## 4. 在 CMake 中使用

```cmake
find_package(MPlcSDK REQUIRED)          # 或 -DCMAKE_PREFIX_PATH=<install>

add_executable(app main.cpp)
target_link_libraries(app PRIVATE MPlcSDK::CppWrapper)
```

| 匯入 target | 類型 | 適用情境 |
|---|---|---|
| `MPlcSDK::CppWrapper` | 靜態程式庫 | C++ 程式碼，部署 DLL |
| `MPlcSDK::CppWrapperStatic` | 靜態程式庫 | C++ 程式碼，產生單一自含 `.exe` |
| `MPlcSDK::Client` | 動態程式庫 | C 程式碼，或 C++ 呼叫 C API |
| `MPlcSDK::ClientStatic` | 靜態程式庫 | C 程式碼，產生單一自含 `.exe` |
| `MPlcSDK::Binary` / `MPlcSDK::ASCII` | 動態程式庫 | 僅在直接呼叫框層級函式時使用 |
| `MPlcSDK::BinaryStatic` / `MPlcSDK::ASCIIStatic` | 靜態程式庫 | 同上，自含 |

`*Static` target 透過 interface 要求自動帶上 `PLC_STATIC_BUILD` 與協定巨集，無需再手動
加入編譯定義。不要將靜態程式庫混入 `/MT` 建置——它們是以 `/MD` 編譯的。

---

## 5. 最小範例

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

C 語言等價寫法使用 `plc_client_create()` / `plc_client_connect()` /
`plc_client_read_string()`。各綁定以各自語言的慣例暴露相同操作——Python 與封裝一一對應
（`client.connect(params)`、`client.read_uint16("D100")`），C# 則提供顯式的
`ConnectEthernet(...)` / `ConnectSerial(...)` 多載與 `ReadUInt16("D100")`。完整 API
參考見安裝後的手冊。

---

## 6. 從原始碼建置

```bat
cmake -S Communication_API -B build-binary -G "Visual Studio 18 2026" -A x64 ^
      -DFATEK_PROTOCOL=BINARY
cmake --build build-binary --config Release --parallel
ctest --test-dir build-binary -C Release
```

建置另一個產品時，把 `-DFATEK_PROTOCOL=BINARY` 換成 `ASCII`（建置目錄名稱也一併更換）。
`-A Win32` 建置 x86 版本。常用選項：

| 選項 | 預設值 | 作用 |
|---|---|---|
| `FATEK_PROTOCOL` | `BINARY` | 選擇協定；同一時間只能有一種 |
| `BUILD_TESTS` | `ON` | 單元測試：Binary 定義 9 個（其中 `test_multi_thread` 已註冊但預設停用），ASCII 定義 4 個 |
| `BUILD_EXAMPLES` | `ON` | 範例程式 |
| `BUILD_CPP_WRAPPER` | `ON` | `MPlc::Client` 封裝 |
| `BUILD_PYTHON_BINDINGS` | `ON` | `mplc.pyd`，需要位元數相符的 Python |
| `BUILD_CSHARP_BINDINGS` | `ON` | `MPlcSDK.dll`，需要 .NET SDK |
| `BUILD_DEBUG_TOOL` | `OFF` | Qt 圖形化除錯工具 |
| `INSTALL_LIBRARY_SOURCES` | `ON` | 隨 SDK 安裝 `src\` |
| `INSTALL_BINDINGS` | `ON` | 將 Python/C# 安裝到獨立的綁定前綴 |
| `INSTALL_EXAMPLES` / `INSTALL_TOOLS` / `INSTALL_DOCS` | `ON` | 安裝對應目錄 |

發行版本不在任何 `CMakeLists.txt` 中修改——它從 `sdk_version.ini` 讀取，並傳遞到版本
資源、package config、安裝包檔名與 HTML 手冊。兩個語言綁定讀的是同一個檔案，因此
`MPlcSDK.dll` 與 `mplc.pyd` 回報的版本始終與它們包裝的原生庫一致（`mplc.__version__`、
組件版本與檔案版本）。詳見
[`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md)。

安裝包封裝由
[`Communication_API/installer/build-installers.ps1`](Communication_API/installer/build-installers.ps1)
驅動：它對每種協定/架構組合執行建置與安裝，然後呼叫 NSIS。隨後
[`Communication_API/installer/publish-release.ps1`](Communication_API/installer/publish-release.ps1)
把產生的安裝包複製到 [`release/`](release/) 下依版本命名的目錄中，版本號取自
`sdk_version.ini`。

---

## 7. 測試

儲存庫中有兩個層級的測試。

**單元測試**（`ctest`）—— 協定編解碼、CRC / LRC、位址解析、資料型別轉換、離散與隨機
存取框建構、控制命令、迴路與啟用狀態。不需要連接 PLC：

```bat
ctest --test-dir build-binary -C Release --output-on-failure
```

Binary 定義 9 個測試（`test_multi_thread` 已註冊但預設停用）；ASCII 定義 4 個
（`test_ascii_lrc`、`test_ascii_address_parser`、`test_ascii_protocol`、
`test_ascii_known_vectors`）。

**全位址涵蓋測試套件**（`tests_full_coverage/`）—— 針對**真實硬體**走訪所有裝置類型與
位址範圍，兩種協定各跑一遍，並將 HTML 報告寫入 `tests_full_coverage/reports/`。建置與
執行方法、涵蓋矩陣，以及略過/失敗位址的含義，見
[`tests_full_coverage/TEST_DESCRIPTION.md`](Communication_API/tests_full_coverage/TEST_DESCRIPTION.md)。

---

## 8. 文件

| 文件 | 內容 |
|---|---|
| `docs\index.html`（安裝後） | 該協定的手冊：環境、快速開始、從原始碼建置、API 參考、語言綁定 |
| [`Communication_API/docs/manual/`](Communication_API/docs/manual/) | 手冊的 Markdown 原始檔與 HTML 產生器 |
| [`Communication_API/docs/manual/README.md`](Communication_API/docs/manual/README.md) | 手冊如何建置，版本資訊如何傳入 |

手冊依協定分別產生，因此 Binary 安裝包絕不會寫入 ASCII 的裝置類型，反之亦然。

---

## 9. 協定參考

本 SDK 就是 **FATEK 自家的 API**，以開源方式發佈。它不是第三方的重新實作：它由
**FATEK AUTOMATION CORP.** 依據公司為自家控制器公布的協定文件開發與維護。

因此，命令碼、框格式、裝置範圍與錯誤碼均遵循 FATEK 為 M 系列與 FBs 系列公開的協定文件，
可從 <https://www.fatek.com/> 的技術 / 下載區取得。這些文件是線路格式的權威依據；本儲存庫
則是建立在其之上的 API 的參考實作。

若 SDK 有意收窄或補充了規格——例如位址解析器接受哪些裝置前綴，或 `53` 詳細系統狀態僅
存在於 ASCII 一側——安裝後的手冊會明確說明。

---

## 10. 狀態

- Binary（M 系列）：第 1 節列出的命令已全部實作；單元測試通過，且已在真實 M 系列硬體上
  驗證。
- ASCII（FBs 系列）：第 1 節列出的命令已全部實作，包含 `53` 詳細系統狀態；單元測試通過。

版本 **1.3.2**。正式發佈的安裝包集中放在
[`release/`](release/) 目錄，目錄結構見 [`release/README.md`](release/README.md)。
