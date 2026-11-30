;--------------------------------
; FBsSDK_ASCII — Installer
;   FATEK FBs Series / ASCII protocol SDK
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; Product identity
;--------------------------------
!define PRODUCT_NAME        "FBs ASCII SDK (FBs Series)"
!define PRODUCT_SHORTNAME   "FBsSDK_ASCII"
!define PROTOCOL_NAME       "ASCII (FBs Series)"
!define PRODUCT_VERSION     "1.2.0"
!define PRODUCT_VERSION_NUM "1.2.0.0"

; Where this build's CMake output lives, relative to this .nsi
!define BUILD_DIR           "..\build-ascii"
!define CSHARP_BUILD_DIR    "..\csharp_bindings\bin\Release\net10.0"

;--------------------------------
; General
Name "${PRODUCT_NAME}"
OutFile "FBsSDK_ASCII_Setup_V${PRODUCT_VERSION}.exe"
InstallDir "$PROGRAMFILES64\FATEK\PLC_SDK\ASCII"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
VIProductVersion "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "ProductName"     "FBs ASCII SDK"
VIAddVersionKey "CompanyName"     "Fatek Automation"
VIAddVersionKey "FileDescription" "FBs ASCII SDK Installer"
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
    CreateDirectory "$INSTDIR\FBs_ASCII_Debug_tools"
    CreateDirectory "$INSTDIR\FBs_ASCII_Debug_tools\platforms"
    CreateDirectory "$INSTDIR\library_bindings"
    CreateDirectory "$INSTDIR\library_bindings\python"
    CreateDirectory "$INSTDIR\library_bindings\csharp"
    CreateDirectory "$INSTDIR\FBs_ASCII_examples"
    CreateDirectory "$INSTDIR\FBs_ASCII_examples\c"
    CreateDirectory "$INSTDIR\FBs_ASCII_examples\cpp"
    CreateDirectory "$INSTDIR\FBs_ASCII_examples\python"
    CreateDirectory "$INSTDIR\FBs_ASCII_examples\csharp"
    CreateDirectory "$INSTDIR\docs"

    ; ========================================
    ; Binaries — ASCII protocol only
    ; ========================================
    SetOutPath "$INSTDIR\bin"
    File "${BUILD_DIR}\bin\client_lib.dll"
    File "${BUILD_DIR}\bin\ascii_protocol.dll"

    ; ========================================
    ; Static libraries
    ; ========================================
    SetOutPath "$INSTDIR\library"
    File "${BUILD_DIR}\lib\client_lib.lib"
    File "${BUILD_DIR}\lib\client_lib_static.lib"
    File "${BUILD_DIR}\lib\cpp_wrapper.lib"
    File "${BUILD_DIR}\lib\ascii_protocol.lib"
    File "${BUILD_DIR}\lib\ascii_protocol_static.lib"
    File "${BUILD_DIR}\lib\mplc.lib"

    ; ========================================
    ; Headers — ASCII protocol set
    ; ========================================
    SetOutPath "$INSTDIR\include"
    File "..\client_lib\include\plc_client.h"
    File "..\ascii_protocol\include\fatek_ascii_protocol.h"
    File "..\ascii_protocol\include\fatek_ascii_address_parser.h"
    File "..\ascii_protocol\include\fatek_lrc.h"
    File "..\cpp_wrapper\include\MPlcClient.hpp"

        ; ========================================
    ; CMake Package Configuration Files
    ; ========================================
    SetOutPath "$INSTDIR\lib\cmake\MPlcSDK"
    File "${BUILD_DIR}\MPlcSDKConfig.cmake"
    File "${BUILD_DIR}\MPlcSDKConfigVersion.cmake"
    
    ; Targets files from the CMAKE SUBFOLDER
    File "${BUILD_DIR}\lib\cmake\MPlcSDK\MPlcSDKTargets.cmake"
    
    ; ========================================
    ; Debug tools — the folder name matches CreateDirectory above
    ; ========================================
    SetOutPath "$INSTDIR\FBs_ASCII_Debug_tools"

    ; SDK DLLs — the debug tool loads these at runtime
    File "${BUILD_DIR}\bin\client_lib.dll"
    File "${BUILD_DIR}\bin\ascii_protocol.dll"

    ; Interactive CLI (protocol-agnostic)
    File /nonfatal "${BUILD_DIR}\bin\mplc_interactive_test_CLI.exe"

    ; The Qt GUI debug tool
    File "..\tools\MPlcDebugTool\bin\MPlcDebugTool.exe"

    ; Qt runtime
    !define QT_PATH "C:\Qt\6.8.3\msvc2022_64\bin"
    File "${QT_PATH}\Qt6Core.dll"
    File "${QT_PATH}\Qt6Widgets.dll"
    File "${QT_PATH}\Qt6Gui.dll"
    File "${QT_PATH}\Qt6Network.dll"
    File "${QT_PATH}\Qt6SerialPort.dll"

    SetOutPath "$INSTDIR\FBs_ASCII_Debug_tools\platforms"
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
    ; C examples — ASCII set
    ; ========================================
    SetOutPath "$INSTDIR\FBs_ASCII_examples\c"
    File "..\examples\c\ascii_basic_read.c"
    File "..\examples\c\ascii_basic_write.c"
    File "..\examples\c\ascii_discrete.c"
    File "..\examples\c\ascii_loopback.c"
    File "..\examples\c\mplc_interactive_test_CLI.c"
    File "..\examples\c\CMakeLists.txt"

    ; ========================================
    ; C++ examples — ASCII set
    ; ========================================
    SetOutPath "$INSTDIR\FBs_ASCII_examples\cpp"
    File "..\examples\cpp\ascii_cpp_example.cpp"
    File "..\examples\cpp\CMakeLists.txt"

    ; ========================================
    ; Python examples
    ; ========================================
    SetOutPath "$INSTDIR\FBs_ASCII_examples\python"
    File "..\examples\python\python_example.py"
    File "..\examples\python\CMakeLists.txt"

    ; ========================================
    ; C# examples
    ; ========================================
    SetOutPath "$INSTDIR\FBs_ASCII_examples\csharp"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\examples\csharp\CMakeLists.txt"

    ; ========================================
    ; Documentation
    ; ========================================
    SetOutPath "$INSTDIR\docs"
    File "..\docs\build\html\*.html"
    File "..\docs\build\html\*.js"
    File /r "..\docs\build\html\_static"
    File /r "..\docs\build\html\packet_maker"
    File /r "..\docs\build\html\client_lib"
    File /r "..\docs\build\html\cpp_wrapper"
    File /r "..\docs\build\html\python_binding"
    File /r "..\docs\build\html\csharp_binding"
    File /r "..\docs\build\html\user_manual"
    File /r "..\docs\build\html\ascii_protocol"

    ; ========================================
    ; Registry
    ; ========================================
    WriteRegStr HKLM "Software\FBsSDK\ASCII" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "Software\FBsSDK\ASCII" "Version"     "${PRODUCT_VERSION}"

    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "DisplayName"     "${PRODUCT_NAME}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "DisplayVersion"  "${PRODUCT_VERSION}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "Publisher"       "Fatek Automation"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "InstallLocation" "$INSTDIR"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII" "NoRepair" 1

    
    WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

;--------------------------------
; Environment Variables (Optional)
;--------------------------------
Section /o "Add to System Environment Variables" SecEnvVars
    ; For ASCII Installer
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_ROOT"    "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_BIN"     "$INSTDIR\bin"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_LIB"     "$INSTDIR\library"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_INCLUDE" "$INSTDIR\include"

SectionEnd

;--------------------------------
; Shortcuts
;--------------------------------

Section "Start Menu Shortcuts" SecShortcuts
    CreateDirectory "$SMPROGRAMS\FBs ASCII SDK"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Documentation.lnk"     "$INSTDIR\docs\index.html"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Quick Start.lnk"       "$INSTDIR\README.md"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Debug Tool.lnk"        "$INSTDIR\FBs_ASCII_Debug_tools\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Interactive Test.lnk"  "$INSTDIR\FBs_ASCII_Debug_tools\mplc_interactive_test_CLI.exe"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Examples.lnk"          "$INSTDIR\FBs_ASCII_examples"
    CreateShortcut "$SMPROGRAMS\FBs ASCII SDK\Uninstall.lnk"         "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\FBs ASCII SDK Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$DESKTOP\FBs ASCII SDK Debug Tool.lnk"    "$INSTDIR\FBs_ASCII_Debug_tools\MPlcDebugTool.exe"
SectionEnd

;--------------------------------
; Uninstaller
;--------------------------------

Section "Uninstall"
    RMDir /r "$INSTDIR"
    RMDir "$INSTDIR\.."   ; non-recursive — only succeeds when parent is empty

    RMDir /r "$SMPROGRAMS\FBs ASCII SDK"

    Delete "$DESKTOP\FBs ASCII SDK Documentation.lnk"
    Delete "$DESKTOP\FBs ASCII SDK Debug Tool.lnk"

    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\FBsSDK_ASCII"
    DeleteRegKey HKLM "Software\FBsSDK\ASCII"
    DeleteRegKey /ifempty HKLM "Software\FBsSDK"

    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_BIN"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_LIB"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "FBs_ASCII_SDK_INCLUDE"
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
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore}      "FBs ASCII SDK — DLLs, LIBs, headers, bindings, examples, tools, documentation"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop}   "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END