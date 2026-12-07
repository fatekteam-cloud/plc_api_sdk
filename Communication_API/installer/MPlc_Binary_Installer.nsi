;--------------------------------
; MPlc_Binary — Installer
; FATEK M Series / Binary protocol SDK
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; Product identity
;--------------------------------
!define PRODUCT_NAME        "MPLC Binary SDK (M Series)"
!define PRODUCT_SHORTNAME   "MPlc_Binary"
!define PROTOCOL_NAME       "Binary (M Series)"
!define PRODUCT_VERSION     "1.2.0"
!define PRODUCT_VERSION_NUM "1.2.0.0"

!define BUILD_DIR           "..\build-binary"
!define CSHARP_BUILD_DIR    "..\csharp_bindings\bin\Release\net10.0"

;--------------------------------
; General
Name "${PRODUCT_NAME}"
OutFile "MPlc_Binary_Setup_V${PRODUCT_VERSION}.exe"
InstallDir "$PROGRAMFILES64\FATEK\PLC_SDK\Binary"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
VIProductVersion "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "ProductName"     "MPLC Binary SDK"
VIAddVersionKey "CompanyName"     "Fatek Automation"
VIAddVersionKey "FileDescription" "MPLC Binary SDK Installer"
VIAddVersionKey "FileVersion"     "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "ProductVersion"  "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "LegalCopyright"  "Copyright (c) 2026 Fatek Automation"

;--------------------------------
; Interface Settings
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_LICENSE "license.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\docs\index.html"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Open Documentation in Browser"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION ShowReadme
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

;--------------------------------
; Core install
;--------------------------------

Section "Core SDK (Required)" SecCore
    SectionIn RO
    SetOutPath "$INSTDIR"

    ; ========================================
    ; Create directories
    ; ========================================
    CreateDirectory "$INSTDIR"
    CreateDirectory "$INSTDIR\bin"
    CreateDirectory "$INSTDIR\library"
    CreateDirectory "$INSTDIR\include"
    CreateDirectory "$INSTDIR\MPLC_Debug_tools"
    CreateDirectory "$INSTDIR\MPLC_Debug_tools\platforms"
    CreateDirectory "$INSTDIR\library_bindings"
    CreateDirectory "$INSTDIR\library_bindings\python"
    CreateDirectory "$INSTDIR\library_bindings\csharp"
    CreateDirectory "$INSTDIR\MPLC_examples"
    CreateDirectory "$INSTDIR\MPLC_examples\c"
    CreateDirectory "$INSTDIR\MPLC_examples\cpp"
    CreateDirectory "$INSTDIR\MPLC_examples\python"
    CreateDirectory "$INSTDIR\MPLC_examples\csharp"
    CreateDirectory "$INSTDIR\docs"

    ; ========================================
    ; Binaries — Binary protocol only
    ; ========================================
    SetOutPath "$INSTDIR\bin"
    File "${BUILD_DIR}\bin\client_lib.dll"
    File "${BUILD_DIR}\bin\packet_maker.dll"

    ; ========================================
    ; Static libraries
    ; ========================================
    SetOutPath "$INSTDIR\library"
    File "${BUILD_DIR}\lib\client_lib.lib"
    File "${BUILD_DIR}\lib\client_lib_static.lib"
    File "${BUILD_DIR}\lib\cpp_wrapper.lib"
    File "${BUILD_DIR}\lib\packet_maker.lib"
    File "${BUILD_DIR}\lib\packet_maker_static.lib"
    File "${BUILD_DIR}\lib\mplc.lib"

    ; ========================================
    ; Headers — Binary protocol set
    ; ========================================
    SetOutPath "$INSTDIR\include"
    File "..\client_lib\include\plc_client.h"
    File "..\packet_maker\include\fatek_protocol.h"
    File "..\packet_maker\include\address_parser.h"
    File "..\cpp_wrapper\include\MPlcClient.hpp"

    ; ========================================
    ; CMake Package Configuration Files
    ; ========================================
    SetOutPath "$INSTDIR\lib\cmake\MPlcSDK"
    File "${BUILD_DIR}\MPlcSDKConfig.cmake"
    File "${BUILD_DIR}\MPlcSDKConfigVersion.cmake"
    File "${BUILD_DIR}\lib\cmake\MPlcSDK\MPlcSDKTargets.cmake"

    ; ========================================
    ; Debug tools
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_Debug_tools"

    File "${BUILD_DIR}\bin\client_lib.dll"
    File "${BUILD_DIR}\bin\packet_maker.dll"

    File /nonfatal "${BUILD_DIR}\bin\mplc_interactive_test_CLI.exe"
    File "..\tools\MPlcDebugTool\bin\MPlcDebugTool.exe"

    !define QT_PATH "C:\Qt\Qt5.15.17\5.15.17\msvc2019\bin"
    File "${QT_PATH}\Qt5Core.dll"
    File "${QT_PATH}\Qt5Widgets.dll"
    File "${QT_PATH}\Qt5Gui.dll"
    File "${QT_PATH}\Qt5Network.dll"
    File "${QT_PATH}\Qt5SerialPort.dll"

    SetOutPath "$INSTDIR\MPLC_Debug_tools\platforms"
    File "${QT_PATH}\..\plugins\platforms\qwindows.dll"

    ; ========================================
    ; Python bindings
    ; ========================================
    SetOutPath "$INSTDIR\library_bindings\python"
    File "${BUILD_DIR}\python\mplc.pyd"

    ; ========================================
    ; C# bindings
    ; ========================================
    SetOutPath "$INSTDIR\library_bindings\csharp"
    File "..\csharp_bindings\MPlcClient.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\csharp_bindings\Program.cs"
    File /nonfatal "${CSHARP_BUILD_DIR}\MPlcSDK.dll"
    File /nonfatal "${CSHARP_BUILD_DIR}\MPlcSDK.exe"

    ; ========================================
    ; C examples — Binary set
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\c"
    File "..\examples\c\basic_read.c"
    File "..\examples\c\basic_write.c"
    File "..\examples\c\batch_operations.c"
    File "..\examples\c\discrete_operations.c"
    File "..\examples\c\discrete_write_verify.c"
    File "..\examples\c\enable_disable_test.c"
    File "..\examples\c\enable_status.c"
    File "..\examples\c\full_test.c"
    File "..\examples\c\loopback_test.c"
    File "..\examples\c\plc_control.c"
    File "..\examples\c\random_access.c"
    File "..\examples\c\register_write_verify.c"
    File "..\examples\c\test_real_plc.c"
    File "..\examples\c\test_system_status.c"
    File "..\examples\c\mplc_interactive_test_CLI.c"
    File "..\examples\c\CMakeLists.txt"

    ; ========================================
    ; C++ examples — Binary set
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\cpp"
    File "..\examples\cpp\cpp_example.cpp"
    File "..\examples\cpp\cpp_callbacks_example.cpp"
    File "..\examples\cpp\CMakeLists.txt"

    ; ========================================
    ; Python examples
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\python"
    File "..\examples\python\python_example.py"
    File "..\examples\python\CMakeLists.txt"

    ; ========================================
    ; C# examples
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\csharp"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\examples\csharp\CMakeLists.txt"

    ; ========================================
    ; Documentation
    ; ========================================
    ; SetOutPath "$INSTDIR\docs"
    ; File "..\docs\build\html\*.html"
    ; File "..\docs\build\html\*.js"
    ; File /r "..\docs\build\html\_static"
    ; File /r "..\docs\build\html\packet_maker"
    ; File /r "..\docs\build\html\client_lib"
    ; File /r "..\docs\build\html\cpp_wrapper"
    ; File /r "..\docs\build\html\python_binding"
    ; File /r "..\docs\build\html\csharp_binding"
    ; File /r "..\docs\build\html\user_manual"
    ; File /r "..\docs\build\html\ascii_protocol"

    ; ========================================
    ; Registry
    ; ========================================
    WriteRegStr HKLM "Software\MPlcSDK\Binary" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "Software\MPlcSDK\Binary" "Version"     "${PRODUCT_VERSION}"

    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "DisplayName"     "${PRODUCT_NAME}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "DisplayVersion"  "${PRODUCT_VERSION}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "Publisher"       "Fatek Automation"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "InstallLocation" "$INSTDIR"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary" "NoRepair" 1

    WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

;--------------------------------
; Environment Variables (Optional)
;--------------------------------
Section /o "Add to System Environment Variables" SecEnvVars
    ; For Binary Installer:
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_ROOT"    "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_BIN"     "$INSTDIR\bin"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_LIB"     "$INSTDIR\library"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_INCLUDE" "$INSTDIR\include"
SectionEnd

;--------------------------------
; Shortcuts
;--------------------------------

Section "Start Menu Shortcuts" SecShortcuts
    CreateDirectory "$SMPROGRAMS\MPLC Binary SDK"
    CreateShortcut "$SMPROGRAMS\MPLC Binary SDK\Documentation.lnk"     "$INSTDIR\docs\index.html"
    CreateShortcut "$SMPROGRAMS\MPLC Binary SDK\Debug Tool.lnk"        "$INSTDIR\MPLC_Debug_tools\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\MPLC Binary SDK\Interactive Test.lnk"  "$INSTDIR\MPLC_Debug_tools\mplc_interactive_test_CLI.exe"
    CreateShortcut "$SMPROGRAMS\MPLC Binary SDK\Examples.lnk"          "$INSTDIR\MPLC_examples"
    CreateShortcut "$SMPROGRAMS\MPLC Binary SDK\Uninstall.lnk"         "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\MPLC Binary SDK Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$DESKTOP\MPLC Binary SDK Debug Tool.lnk"    "$INSTDIR\MPLC_Debug_tools\MPlcDebugTool.exe"
SectionEnd

;--------------------------------
; Uninstaller
;--------------------------------

Section "Uninstall"
    RMDir /r "$INSTDIR"
    RMDir "$INSTDIR\.."

    RMDir /r "$SMPROGRAMS\MPLC Binary SDK"

    Delete "$DESKTOP\MPLC Binary SDK Documentation.lnk"
    Delete "$DESKTOP\MPLC Binary SDK Debug Tool.lnk"

    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlc_Binary"
    DeleteRegKey HKLM "Software\MPlcSDK\Binary"
    DeleteRegKey /ifempty HKLM "Software\MPlcSDK"

    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_BIN"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_LIB"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_BINARY_SDK_INCLUDE"
SectionEnd


; ========================================
; Finish page action: Force open in browser
; ========================================
Function ShowReadme
    ; Use the default browser to open the HTML file
    ExecShell "open" "$INSTDIR\docs\index.html"
FunctionEnd

;--------------------------------
; Descriptions
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore}      "MPLC Binary SDK — DLLs, LIBs, headers, bindings, examples, tools, documentation"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop}   "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END