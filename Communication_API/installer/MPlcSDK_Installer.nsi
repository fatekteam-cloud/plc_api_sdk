;--------------------------------
; M-PLC SDK Complete Installer - Updated Structure
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; General
Name "M-PLC SDK"
OutFile "MPlcSDK_Setup_V1.0.4.exe"
InstallDir "$PROGRAMFILES64\MPlcSDK_V1.0.4"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
VIProductVersion "1.0.4.0"
VIAddVersionKey "ProductName" "M-PLC Communication SDK"
VIAddVersionKey "CompanyName" "Fatek Automation"
VIAddVersionKey "FileDescription" "M-PLC SDK Installer"
VIAddVersionKey "FileVersion" "1.0.4.0"
VIAddVersionKey "ProductVersion" "1.0.4.0"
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
    CreateDirectory "$INSTDIR\bin"
    CreateDirectory "$INSTDIR\lib"
    CreateDirectory "$INSTDIR\include"
    CreateDirectory "$INSTDIR\tools"
    CreateDirectory "$INSTDIR\tools\platforms"
    CreateDirectory "$INSTDIR\bindings\python"
    CreateDirectory "$INSTDIR\bindings\csharp"
    CreateDirectory "$INSTDIR\examples\c"
    CreateDirectory "$INSTDIR\examples\cpp"
    CreateDirectory "$INSTDIR\examples\python"
    CreateDirectory "$INSTDIR\examples\csharp"
    CreateDirectory "$INSTDIR\docs"

    ; ========================================
    ; Copy SDK DLL files (bin folder - DLLs only)
    ; ========================================
    SetOutPath "$INSTDIR\bin"
    File "..\build\bin\client_lib.dll"
    File "..\build\bin\packet_maker.dll"
    
    ; ========================================
    ; Copy LIB files (lib folder)
    ; ========================================
    SetOutPath "$INSTDIR\lib"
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
    ; Copy Tools (tools folder - all EXEs)
    ; ========================================
    
    ; Interactive Test
    SetOutPath "$INSTDIR\tools"
    File "..\build\bin\mplc_interactive_test.exe"
    
    ; Debug Tool and Qt DLLs
    File "..\tools\MPlcDebugTool\bin\MPlcDebugTool.exe"
    
    ; Qt DLLs - Adjust path based on your Qt installation
    !define QT_PATH "C:\Qt\6.8.3\msvc2022_64\bin"
    
    File "${QT_PATH}\Qt6Core.dll"
    File "${QT_PATH}\Qt6Widgets.dll"
    File "${QT_PATH}\Qt6Gui.dll"
    File "${QT_PATH}\Qt6Network.dll"
    File "${QT_PATH}\Qt6SerialPort.dll"
    
    ; Qt platform plugin
    SetOutPath "$INSTDIR\tools\platforms"
    File "${QT_PATH}\..\plugins\platforms\qwindows.dll"
    
    ; ========================================
    ; Copy Python Bindings (bindings/python)
    ; ========================================
    SetOutPath "$INSTDIR\bindings\python"
    File "..\build\python\mplc.pyd"
    File "..\build\bin\client_lib.dll"
    File "..\build\bin\packet_maker.dll"
    
    ; ========================================
    ; Copy C# Bindings (bindings/csharp)
    ; ========================================
    SetOutPath "$INSTDIR\bindings\csharp"
    File "..\csharp_bindings\MPlcClient.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\bin\Release\net10.0\MPlcSDK.dll"
    File "..\csharp_bindings\bin\Release\net10.0\MPlcSDK.exe"
    File "..\build\bin\client_lib.dll"
    File "..\build\bin\packet_maker.dll"
    
    ; ========================================
    ; Copy C Examples (flat structure in examples/c)
    ; ========================================
    SetOutPath "$INSTDIR\examples\c"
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
    File "..\examples\c\mplc_interactive_test.c"
    File "..\examples\c\CMakeLists.txt"
    
    ; ========================================
    ; Copy C++ Examples (examples/cpp)
    ; ========================================
    SetOutPath "$INSTDIR\examples\cpp"
    File "..\examples\cpp\cpp_example.cpp"
    File "..\examples\cpp\cpp_callbacks_example.cpp"
    File "..\examples\cpp\CMakeLists.txt"
    
    ; ========================================
    ; Copy Python Examples (examples/python)
    ; ========================================
    SetOutPath "$INSTDIR\examples\python"
    File "..\examples\python\python_example.py"
    File "..\examples\python\CMakeLists.txt"
    
    ; ========================================
    ; Copy C# Examples (examples/csharp)
    ; ========================================
    SetOutPath "$INSTDIR\examples\csharp"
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
    
    ; ========================================
    ; Registry & Environment
    ; ========================================
    WriteRegStr HKLM "Software\MPlcSDK" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "DisplayName" "M-PLC Communication SDK"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoRepair" 1
    
    ; Environment variables
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT" "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN" "$INSTDIR\bin"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_TOOLS" "$INSTDIR\tools"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BINDINGS" "$INSTDIR\bindings"
    
    ; Update PATH
    ReadRegStr $0 HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "PATH"
    StrCpy $1 "$INSTDIR\bin;$INSTDIR\tools"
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
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Interactive Test.lnk" "$INSTDIR\tools\mplc_interactive_test.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Debug Tool.lnk" "$INSTDIR\tools\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C Examples.lnk" "$INSTDIR\examples\c"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C++ Examples.lnk" "$INSTDIR\examples\cpp"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Python Examples.lnk" "$INSTDIR\examples\python"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C# Examples.lnk" "$INSTDIR\examples\csharp"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\M-PLC SDK Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$DESKTOP\M-PLC SDK Interactive Test.lnk" "$INSTDIR\tools\mplc_interactive_test.exe"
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
    Delete "$DESKTOP\M-PLC SDK Interactive Test.lnk"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK"
    DeleteRegKey HKLM "Software\MPlcSDK"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_TOOLS"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BINDINGS"
SectionEnd

;--------------------------------
; Descriptions
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} "Core SDK files (DLLs, LIBs, Headers, Bindings, Examples, Tools, Documentation)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END