;--------------------------------
; M-PLC SDK Complete Installer
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; General
Name "M-PLC SDK"
OutFile "MPlcSDK_Setup_V1.0.3.exe"
InstallDir "$PROGRAMFILES64\MPlcSDK_V1.0.3"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
VIProductVersion "1.0.3.0"
VIAddVersionKey "ProductName" "M-PLC Communication SDK"
VIAddVersionKey "CompanyName" "Fatek Automation"
VIAddVersionKey "FileDescription" "M-PLC SDK Installer"
VIAddVersionKey "FileVersion" "1.0.3.0"
VIAddVersionKey "ProductVersion" "1.0.3.0"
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
    
    ; Create directories
    CreateDirectory "$INSTDIR\bin"
    CreateDirectory "$INSTDIR\lib"
    CreateDirectory "$INSTDIR\include"
    CreateDirectory "$INSTDIR\python"
    CreateDirectory "$INSTDIR\csharp"
    CreateDirectory "$INSTDIR\docs"
    CreateDirectory "$INSTDIR\tools\"
    
    ; Create example subdirectories
    CreateDirectory "$INSTDIR\examples\c\basic_read"
    CreateDirectory "$INSTDIR\examples\c\basic_write"
    CreateDirectory "$INSTDIR\examples\c\batch_operations"
    CreateDirectory "$INSTDIR\examples\c\discrete_operations"
    CreateDirectory "$INSTDIR\examples\c\discrete_write_verify"
    CreateDirectory "$INSTDIR\examples\c\enable_disable_test"
    CreateDirectory "$INSTDIR\examples\c\enable_status"
    CreateDirectory "$INSTDIR\examples\c\full_test"
    CreateDirectory "$INSTDIR\examples\c\loopback_test"
    CreateDirectory "$INSTDIR\examples\c\plc_control"
    CreateDirectory "$INSTDIR\examples\c\random_access"
    CreateDirectory "$INSTDIR\examples\c\register_write_verify"
    CreateDirectory "$INSTDIR\examples\c\test_real_plc"
    CreateDirectory "$INSTDIR\examples\c\test_system_status"
    CreateDirectory "$INSTDIR\examples\c\interactive_test"
    CreateDirectory "$INSTDIR\examples\cpp\basic_example"
    CreateDirectory "$INSTDIR\examples\cpp\subscription_example"
    CreateDirectory "$INSTDIR\examples\python"
    CreateDirectory "$INSTDIR\examples\csharp"
    
    ; Copy SDK DLL files
    SetOutPath "$INSTDIR\bin"
    File "..\build\bin\*.dll"
    
    ; Copy executables
    SetOutPath "$INSTDIR\bin"
    File "..\build\bin\mplc_interactive_test.exe"
    
    ; Copy LIB files
    SetOutPath "$INSTDIR\lib"
    File "..\build\lib\*.lib"
    
    ; Copy Header files
    SetOutPath "$INSTDIR\include"
    File "..\client_lib\include\*.h"
    File "..\packet_maker\include\*.h"
    File "..\cpp_wrapper\include\*.hpp"
    
    ; Copy Python module
    SetOutPath "$INSTDIR\python"
    File "..\build\python\*.pyd"
    File "..\build\python\*.dll"
    
    ; Copy C# bindings
    SetOutPath "$INSTDIR\csharp"
    File "..\csharp_bindings\*.cs"
    File "..\csharp_bindings\*.csproj"
    File "..\csharp_bindings\bin\Release\net10.0\*.exe"
    File "..\csharp_bindings\bin\Release\net10.0\*.dll"
    
    ; ========================================
    ; Copy C Examples (with CMakeLists.txt)
    ; ========================================
    SetOutPath "$INSTDIR\examples\c\basic_read"
    File "..\examples\basic_read.c"
    File "..\examples\installer_files\c\basic_read\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\basic_write"
    File "..\examples\basic_write.c"
    File "..\examples\installer_files\c\basic_write\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\batch_operations"
    File "..\examples\batch_operations.c"
    File "..\examples\installer_files\c\batch_operations\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\discrete_operations"
    File "..\examples\discrete_operations.c"
    File "..\examples\installer_files\c\discrete_operations\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\discrete_write_verify"
    File "..\examples\discrete_write_verify.c"
    File "..\examples\installer_files\c\discrete_write_verify\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\enable_disable_test"
    File "..\examples\enable_disable_test.c"
    File "..\examples\installer_files\c\enable_disable_test\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\enable_status"
    File "..\examples\enable_status.c"
    File "..\examples\installer_files\c\enable_status\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\full_test"
    File "..\examples\full_test.c"
    File "..\examples\installer_files\c\full_test\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\loopback_test"
    File "..\examples\loopback_test.c"
    File "..\examples\installer_files\c\loopback_test\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\plc_control"
    File "..\examples\plc_control.c"
    File "..\examples\installer_files\c\plc_control\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\random_access"
    File "..\examples\random_access.c"
    File "..\examples\installer_files\c\random_access\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\register_write_verify"
    File "..\examples\register_write_verify.c"
    File "..\examples\installer_files\c\register_write_verify\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\test_real_plc"
    File "..\examples\test_real_plc.c"
    File "..\examples\installer_files\c\test_real_plc\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\test_system_status"
    File "..\examples\test_system_status.c"
    File "..\examples\installer_files\c\test_system_status\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\c\interactive_test"
    File "..\examples\mplc_interactive_test.c"
    File "..\examples\installer_files\c\interactive_test\CMakeLists.txt"
    
    ; ========================================
    ; Copy C++ Examples (with CMakeLists.txt)
    ; ========================================
    SetOutPath "$INSTDIR\examples\cpp\basic_example"
    File "..\examples\cpp_example.cpp"
    File "..\examples\installer_files\cpp\basic_example\CMakeLists.txt"
    
    SetOutPath "$INSTDIR\examples\cpp\subscription_example"
    File "..\examples\cpp_callbacks_example.cpp"
    File "..\examples\installer_files\cpp\subscription_example\CMakeLists.txt"
    
    ; ========================================
    ; Copy Python Examples (with CMakeLists.txt)
    ; ========================================
    SetOutPath "$INSTDIR\examples\python"
    File "..\examples\python_example.py"
    File "..\examples\installer_files\python\CMakeLists.txt"
    
    ; ========================================
    ; Copy C# Examples (with CMakeLists.txt)
    ; ========================================
    SetOutPath "$INSTDIR\examples\csharp"
    File "..\csharp_bindings\Program.cs"
    File "..\csharp_bindings\MPlcSDK.csproj"
    File "..\examples\installer_files\csharp\CMakeLists.txt"

    ; ========================================
    ; Copy Example Helper Files
    ; ========================================
    SetOutPath "$INSTDIR\examples"
    File "..\examples\CMakeLists.txt"
    
    ; ========================================
    ; Copy Debug Tool and its dependencies
    ; ========================================
    
    ; Copy Debug Tool executable
    SetOutPath "$INSTDIR\tools\"
    File "..\tools\MPlcDebugTool\bin\MPlcDebugTool.exe"
    
    ; Copy Qt DLLs (required for debug tool)
    ; These should be copied from your Qt installation
    ; Adjust the path based on your Qt installation
    !define QT_PATH "C:\Qt\6.8.3\msvc2022_64\bin"
    
    SetOutPath "$INSTDIR\tools\"
    File "${QT_PATH}\Qt6Core.dll"
    File "${QT_PATH}\Qt6Widgets.dll"
    File "${QT_PATH}\Qt6Gui.dll"
    File "${QT_PATH}\Qt6Network.dll"
    File "${QT_PATH}\Qt6SerialPort.dll"
    
    ; Optional: Copy Qt platform plugin (required for GUI)
    SetOutPath "$INSTDIR\tools\platforms"
    File "${QT_PATH}\..\plugins\platforms\qwindows.dll"
    
    ; Copy Documentation (entire Sphinx HTML output)
    SetOutPath "$INSTDIR\docs"
    File "..\docs\build\html\*.html"
    File "..\docs\build\html\*.js"
    File /r "..\docs\build\html\_static"

    ; Registry entries
    WriteRegStr HKLM "Software\MPlcSDK" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "DisplayName" "M-PLC Communication SDK"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK" "NoRepair" 1
    
    ; Environment variables
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT" "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN" "$INSTDIR\bin"
    
    ReadRegStr $0 HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "PATH"
    StrCpy $1 "$INSTDIR\bin"
    StrCpy $0 "$0;$1"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "PATH" $0
    
    ; Create Uninstaller
    WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

;--------------------------------
; Shortcuts Section
Section "Start Menu Shortcuts" SecShortcuts
    CreateDirectory "$SMPROGRAMS\M-PLC SDK"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Interactive Test.lnk" "$INSTDIR\bin\mplc_interactive_test.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Debug Tool.lnk" "$INSTDIR\tools\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C Examples.lnk" "$INSTDIR\examples\c"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C++ Examples.lnk" "$INSTDIR\examples\cpp"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Python Examples.lnk" "$INSTDIR\examples\python"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\C# Examples.lnk" "$INSTDIR\examples\csharp"
    CreateShortcut "$SMPROGRAMS\M-PLC SDK\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\M-PLC SDK Documentation.lnk" "$INSTDIR\docs\index.html"
    CreateShortcut "$DESKTOP\M-PLC SDK Interactive Test.lnk" "$INSTDIR\bin\mplc_interactive_test.exe"
SectionEnd

;-------------------------------
Function LaunchDoc
    ; Check if documentation exists and open it
    IfFileExists "$INSTDIR\docs\index.html" 0 no_doc
        ExecShell "open" "$INSTDIR\docs\index.html"
        Goto done
    no_doc:
        ; If documentation doesn't exist, show a message box (optional)
        ; MessageBox MB_OK|MB_ICONINFORMATION "Documentation not found. Please check the docs folder."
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
    Delete "$DESKTOP\M-PLC SDK Debug Tool.lnk"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MPlcSDK"
    DeleteRegKey HKLM "Software\MPlcSDK"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "MPLC_SDK_BIN"
SectionEnd

;--------------------------------
; Descriptions
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} "Core SDK files (DLLs, LIBs, Headers, Examples, Debug Tool)"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END
