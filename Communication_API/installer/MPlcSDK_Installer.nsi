;--------------------------------
; M-PLC SDK Complete Installer - Client-Centric Structure
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; General
Name "M-PLC SDK"
OutFile "MPlcSDK_Setup_V1.0.11.exe"
InstallDir "$PROGRAMFILES64\MPlcSDK_V1.0.11"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
VIProductVersion "1.0.11.0"
VIAddVersionKey "ProductName" "M-PLC Communication SDK"
VIAddVersionKey "CompanyName" "Fatek Automation"
VIAddVersionKey "FileDescription" "M-PLC SDK Installer"
VIAddVersionKey "FileVersion" "1.0.11.0"
VIAddVersionKey "ProductVersion" "1.0.11.0"
VIAddVersionKey "LegalCopyright" "Copyright (c) 2026 Fatek Automation"

;--------------------------------
; Interface Settings
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_LICENSE "license.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\docs\index.html"
!define MUI_FINISHPAGE_RUN_TEXT "Open Documentation"
!define MUI_FINISHPAGE_RUN_FUNCTION "LaunchDoc"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

;--------------------------------
; Installer Sections

Section "Core SDK (Required)" SecCore
    SectionIn RO
    SetOutPath "$INSTDIR"
    
    ; ========================================
    ; Create Main Directories
    ; ========================================
    CreateDirectory "$INSTDIR"
    CreateDirectory "$INSTDIR\bin"
    CreateDirectory "$INSTDIR\library"
    CreateDirectory "$INSTDIR\include"
    CreateDirectory "$INSTDIR\MPLC_Debug_tools"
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
    ; Copy Binaries (bin folder - ALL DLLs)
    ; ========================================
    SetOutPath "$INSTDIR\bin"
    File "..\build\bin\client_lib.dll"
    File "..\build\bin\packet_maker.dll"
    
    ; ========================================
    ; Copy Static LIB files (lib folder)
    ; ========================================
    SetOutPath "$INSTDIR\library"
    File "..\build\lib\client_lib.lib"
    File "..\build\lib\client_lib_static.lib"
    File "..\build\lib\cpp_wrapper.lib"
    File "..\build\lib\packet_maker.lib"
    File "..\build\lib\packet_maker_static.lib"
    File "..\build\lib\mplc.lib"
    
    ; ========================================
    ; Copy Header files (include folder)
    ; ========================================
    SetOutPath "$INSTDIR\include"
    File "..\client_lib\include\plc_client.h"
    File "..\packet_maker\include\fatek_protocol.h"
    File "..\packet_maker\include\address_parser.h"
    File "..\cpp_wrapper\include\MPlcClient.hpp"
    
    ; ========================================
    ; Copy Tools (tools folder - EXEs only)
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_Debug_tools"
    File "..\build\bin\mplc_interactive_test_CLI.exe"
    File "..\tools\MPlcDebugTool\bin\MPlcDebugTool.exe"

    ; Qt DLLs - Adjust path based on your Qt installation
    !define QT_PATH "C:\Qt\6.8.3\msvc2022_64\bin"
    
    File "${QT_PATH}\Qt6Core.dll"
    File "${QT_PATH}\Qt6Widgets.dll"
    File "${QT_PATH}\Qt6Gui.dll"
    File "${QT_PATH}\Qt6Network.dll"
    File "${QT_PATH}\Qt6SerialPort.dll"
    
    ; Qt platform plugin
    SetOutPath "$INSTDIR\MPLC_Debug_tools\platforms"
    File "${QT_PATH}\..\plugins\platforms\qwindows.dll"
        
    ; ========================================
    ; Copy Python Bindings (bindings/python)
    ; ========================================
    SetOutPath "$INSTDIR\library_bindings\python"
    File "..\build\python\mplc.pyd"
    
    ; ========================================
    ; Copy C# Bindings (bindings/csharp)
    ; ========================================
    SetOutPath "$INSTDIR\library_bindings\csharp"
    File "..\csharp_bindings\MPlcClient.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\bin\Release\net10.0\MPlcSDK.dll"
    File "..\csharp_bindings\bin\Release\net10.0\MPlcSDK.exe"
    
    ; ========================================
    ; Copy C Examples (examples/c)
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
    ; Copy C++ Examples (examples/cpp)
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\cpp"
    File "..\examples\cpp\cpp_example.cpp"
    File "..\examples\cpp\cpp_callbacks_example.cpp"
    File "..\examples\cpp\CMakeLists.txt"
    
    ; ========================================
    ; Copy Python Examples (examples/python)
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\python"
    File "..\examples\python\python_example.py"
    File "..\examples\python\CMakeLists.txt"
    
    ; ========================================
    ; Copy C# Examples (examples/csharp)
    ; ========================================
    SetOutPath "$INSTDIR\MPLC_examples\csharp"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\examples\csharp\CMakeLists.txt"
    
    ; ========================================
    ; Copy Documentation (docs folder)
    ; ========================================
    SetOutPath "$INSTDIR\docs"
    File "..\docs\build\html\*.html"
    File "..\docs\build\html\*.js"
    File /r "..\docs\build\html\_static"

    ; Copy ALL sub-folders recursively
    File /r "..\docs\build\html\packet_maker"
    File /r "..\docs\build\html\client_lib"
    File /r "..\docs\build\html\cpp_wrapper"
    File /r "..\docs\build\html\python_binding"
    File /r "..\docs\build\html\csharp_binding"
    File /r "..\docs\build\html\user_manual"
    
    
    ; ========================================
    ; Registry & Environment
    ; ========================================
    WriteRegStr HKLM "Software\MPlcSDK" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "DisplayName" "M-PLC Communication SDK"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoRepair" 1
    
    ; Environment variables - Clean naming
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT" "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN" "$INSTDIR\bin"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_LIB" "$INSTDIR\library"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_INCLUDE" "$INSTDIR\include"
    
    ; Update PATH with bin folder
    ReadRegStr $0 HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "PATH"
    StrCpy $1 "$INSTDIR\bin"
    StrCpy $0 "$0;$1"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "PATH" $0
    
    ; ========================================
    ; Create Uninstaller
    ; ========================================
    WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

;--------------------------------
; Shortcuts Section
Section "Start Menu Shortcuts" SecShortcuts
    CreateDirectory "$SMPROGRAMS\M-PLC SDK"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Quick Start.lnk" "$INSTDIR\README.md"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Debug Tool.lnk" "$INSTDIR\MPLC_Debug_tools\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Interactive Test.lnk" "$INSTDIR\MPLC_Debug_tools\mplc_interactive_test_CLI.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Examples.lnk" "$INSTDIR\MPLC_examples"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\M-PLC SDK Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$DESKTOP\M-PLC SDK Debug Tool.lnk" "$INSTDIR\MPLC_Debug_tools\MPlcDebugTool.exe"
SectionEnd

;--------------------------------
Function LaunchDoc
    IfFileExists "$INSTDIR\docs\index.html" 0 no_doc
        ExecShell "open" "$INSTDIR\docs\index.html"
        Goto done
    no_doc:
    done:
FunctionEnd

;--------------------------------
; Uninstaller
Section "Uninstall"
    RMDir /r "$INSTDIR"
    Delete "$SMPROGRAMS\M-PLC SDK\*.*"
    RMDir "$SMPROGRAMS\M-PLC SDK"
    Delete "$DESKTOP\M-PLC SDK Documentation.lnk"
    Delete "$DESKTOP\M-PLC SDK Debug Tool.lnk"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK"
    DeleteRegKey HKLM "Software\MPlcSDK"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_LIB"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_INCLUDE"
SectionEnd

;--------------------------------
; Descriptions
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} "Core SDK files (DLLs, LIBs, Headers, Bindings, Examples, Tools, Documentation)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END