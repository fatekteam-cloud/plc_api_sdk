; ============================================================================
; common.nsh — shared installer body for the FATEK PLC SDK packages
;
; Included by both protocol installers:
;   MPlc_Binary_Installer.nsi   (M Series / Binary protocol)
;   FBsSDK_ASCII_Installer.nsi  (FBs Series / ASCII protocol)
;
; The .nsi only defines the product identity and the two source trees; all
; sections, shortcuts, registry keys and the uninstaller live here, so the two
; packages cannot drift apart.
;
; Required defines (set by the including .nsi BEFORE !include "common.nsh"):
;
;   PRODUCT_NAME          "MPLC Binary SDK (M Series)"
;   PRODUCT_SHORTNAME     "MPlc_Binary"      ; registry / uninstall key
;   PROTOCOL_NAME         "Binary (M Series)" ; for descriptions
;   PRODUCT_VERSION       "1.2.0"
;   PRODUCT_VERSION_NUM   "1.2.0.0"
;
;   SDK_DIR               "..\install\x64\binary"          ; CMake install tree
;   BINDING_DIR           "..\install_binding\x64\binary"  ; CMake binding tree
;
;   ARCH_TAG              "x86" or "x64"
;   EXAMPLES_SUBDIR       "MPLC_examples"      ; public folder name
;   TOOLS_SUBDIR          "MPLC_Debug_tools"   ; public folder name
;   REG_ROOT              "Software\Fatek\BinarySDKd"
;   ENV_PREFIX            "FATEK_BINARY_SDK_x64" ; <prefix>_ROOT / _BIN / ...
;   QT_PATH               "C:\Qt\...\bin"      ; Qt runtime for the debug tool
;   QT_MAJOR              "5" or "6"
;
; Optional:
;   BINDINGS_SUBDIR       "library_bindings"   ; where python/ + csharp/ go
;   DOCS_SUBDIR           "docs"               ; HTML user manual
; ============================================================================

!ifndef BINDINGS_SUBDIR
  !define BINDINGS_SUBDIR "library_bindings"
!endif

!ifndef DOCS_SUBDIR
  !define DOCS_SUBDIR "docs"
!endif

; ============================================================================
; Core install
; ============================================================================
Section "Core SDK (Required)" SecCore
    SectionIn RO
    SetOutPath "$INSTDIR"

    ; ------------------------------------------------------------------
    ; Directory skeleton (public, stable layout)
    ; ------------------------------------------------------------------
    CreateDirectory "$INSTDIR"
    CreateDirectory "$INSTDIR\bin"
    CreateDirectory "$INSTDIR\library"
    CreateDirectory "$INSTDIR\include"
    CreateDirectory "$INSTDIR\lib\cmake\MPlcSDK"
    CreateDirectory "$INSTDIR\${TOOLS_SUBDIR}"
    CreateDirectory "$INSTDIR\${TOOLS_SUBDIR}\platforms"
    CreateDirectory "$INSTDIR\${BINDINGS_SUBDIR}"
    CreateDirectory "$INSTDIR\${BINDINGS_SUBDIR}\python"
    CreateDirectory "$INSTDIR\${BINDINGS_SUBDIR}\csharp"
    CreateDirectory "$INSTDIR\${EXAMPLES_SUBDIR}"
    CreateDirectory "$INSTDIR\${EXAMPLES_SUBDIR}\c"
    CreateDirectory "$INSTDIR\${EXAMPLES_SUBDIR}\cpp"
    CreateDirectory "$INSTDIR\${EXAMPLES_SUBDIR}\python"
    CreateDirectory "$INSTDIR\${EXAMPLES_SUBDIR}\csharp"
    CreateDirectory "$INSTDIR\${DOCS_SUBDIR}"
    CreateDirectory "$INSTDIR\${DOCS_SUBDIR}\assets"

    ; ------------------------------------------------------------------
    ; Runtime DLLs
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\bin"
    File /r "${SDK_DIR}\bin\*.*"

    ; ------------------------------------------------------------------
    ; Static / import libraries (incl. mplc.lib when Python is built)
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\library"
    File /r "${SDK_DIR}\library\*.*"

    ; ------------------------------------------------------------------
    ; Public headers
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\include"
    File /r "${SDK_DIR}\include\*.*"

    ; ------------------------------------------------------------------
    ; CMake package configuration (find_package(MPlcSDK))
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\lib\cmake\MPlcSDK"
    File /r "${SDK_DIR}\lib\cmake\MPlcSDK\*.*"

    ; ------------------------------------------------------------------
    ; Library sources (shipped with their own CMakeLists.txt)
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\src"
    File /r /x "*.rc" /x "*.exp" "${SDK_DIR}\src\*.*"

    ; ------------------------------------------------------------------
    ; Debug tool + CLI test utility, with the Qt runtime they need
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\${TOOLS_SUBDIR}"
    File /r "${SDK_DIR}\tools\*.*"

    ; SDK DLLs must sit next to the debug tool: it loads them at runtime.
    File "${SDK_DIR}\bin\*.dll"

    ; Qt runtime is optional: it is only bundled when the Qt folder exists at
    ; packaging time (checked at compile time, so no noisy warnings).
    !ifndef NO_QT
    !if /FileExists "${QT_PATH}\Qt${QT_MAJOR}Core.dll"
        File "${QT_PATH}\Qt${QT_MAJOR}Core.dll"
        File "${QT_PATH}\Qt${QT_MAJOR}Widgets.dll"
        File "${QT_PATH}\Qt${QT_MAJOR}Gui.dll"
        File "${QT_PATH}\Qt${QT_MAJOR}Network.dll"
        File "${QT_PATH}\Qt${QT_MAJOR}SerialPort.dll"

        SetOutPath "$INSTDIR\${TOOLS_SUBDIR}\platforms"
        !if /FileExists "${QT_PATH}\..\plugins\platforms\qwindows.dll"
            File "${QT_PATH}\..\plugins\platforms\qwindows.dll"
        !endif
        SetOutPath "$INSTDIR\${TOOLS_SUBDIR}"
    !endif
    !endif

    ; ------------------------------------------------------------------
    ; Language bindings — from the SEPARATE binding prefix
    ;   <binding>/python/   mplc.pyd + the DLLs it loads
    ;   <binding>/csharp/   MPlcSDK.dll + runtimeconfig + native DLLs
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\${BINDINGS_SUBDIR}\python"
    File /nonfatal /r "${BINDING_DIR}\python\*.*"

    SetOutPath "$INSTDIR\${BINDINGS_SUBDIR}\csharp"
    File /nonfatal /r "${BINDING_DIR}\csharp\*.*"

    ; Binding sources (kept inspectable, mirroring the SDK src\ folder)
    SetOutPath "$INSTDIR\${BINDINGS_SUBDIR}\src"
    File /nonfatal /r "${BINDING_DIR}\src\*.*"

    ; ------------------------------------------------------------------
    ; Example sources — protocol set already filtered by CMake
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\${EXAMPLES_SUBDIR}\c"
    File /r "${SDK_DIR}\examples\c\*.*"

    SetOutPath "$INSTDIR\${EXAMPLES_SUBDIR}\cpp"
    File /r "${SDK_DIR}\examples\cpp\*.*"

    SetOutPath "$INSTDIR\${EXAMPLES_SUBDIR}\python"
    File /r "${SDK_DIR}\examples\python\*.*"

    SetOutPath "$INSTDIR\${EXAMPLES_SUBDIR}\csharp"
    File /r "${SDK_DIR}\examples\csharp\*.*"

    ; ------------------------------------------------------------------
    ; HTML user manual — protocol-specific, generated by CMake install
    ; ------------------------------------------------------------------
    SetOutPath "$INSTDIR\${DOCS_SUBDIR}"
    File /nonfatal /r "${SDK_DIR}\docs\*.*"

    ; ------------------------------------------------------------------
    ; Registry
    ; ------------------------------------------------------------------
    WriteRegStr HKLM "${REG_ROOT}" "Install_Dir" "$INSTDIR"
    WriteRegStr HKLM "${REG_ROOT}" "Version"     "${PRODUCT_VERSION}"

    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "DisplayName"     "${PRODUCT_NAME}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "DisplayVersion"  "${PRODUCT_VERSION}"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "Publisher"       "Fatek Automation"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "InstallLocation" "$INSTDIR"
    WriteRegStr   HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}" "NoRepair" 1

    WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

; ============================================================================
; Environment variables (optional)
; ============================================================================
Section /o "Add to System Environment Variables" SecEnvVars
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_ROOT"    "$INSTDIR"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_BIN"     "$INSTDIR\bin"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_LIB"     "$INSTDIR\library"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_INCLUDE" "$INSTDIR\include"
    WriteRegExpandStr HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_BINDINGS" "$INSTDIR\${BINDINGS_SUBDIR}"
SectionEnd

; ============================================================================
; Shortcuts
; ============================================================================
Section "Start Menu Shortcuts" SecShortcuts
    CreateDirectory "$SMPROGRAMS\${PRODUCT_SHORTNAME}"
    CreateShortcut "$SMPROGRAMS\${PRODUCT_SHORTNAME}\Documentation.lnk"    "$INSTDIR\${DOCS_SUBDIR}\index.html"
    CreateShortcut "$SMPROGRAMS\${PRODUCT_SHORTNAME}\Debug Tool.lnk"       "$INSTDIR\${TOOLS_SUBDIR}\MPlcDebugTool.exe"
    CreateShortcut "$SMPROGRAMS\${PRODUCT_SHORTNAME}\Interactive Test.lnk" "$INSTDIR\${TOOLS_SUBDIR}\mplc_interactive_test_CLI.exe"
    CreateShortcut "$SMPROGRAMS\${PRODUCT_SHORTNAME}\Examples.lnk"         "$INSTDIR\${EXAMPLES_SUBDIR}"
    CreateShortcut "$SMPROGRAMS\${PRODUCT_SHORTNAME}\Uninstall.lnk"        "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Desktop Shortcuts" SecDesktop
    CreateShortcut "$DESKTOP\${PRODUCT_SHORTNAME} Debug Tool.lnk"    "$INSTDIR\${TOOLS_SUBDIR}\MPlcDebugTool.exe"
SectionEnd

; ============================================================================
; Uninstaller
; ============================================================================
Section "Uninstall"
    RMDir /r "$INSTDIR"
    ; Non-recursive: only succeeds when the shared parent is already empty,
    ; so uninstalling one protocol never removes the other one's files.
    RMDir "$INSTDIR\.."

    RMDir /r "$SMPROGRAMS\${PRODUCT_SHORTNAME}"

    Delete "$DESKTOP\${PRODUCT_SHORTNAME} Debug Tool.lnk"

    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_SHORTNAME}"
    DeleteRegKey HKLM "${REG_ROOT}"
    DeleteRegKey /ifempty HKLM "Software\Fatek\BinarySDK"
    DeleteRegKey /ifempty HKLM "Software\Fatek\AsciiSDK"
    DeleteRegKey /ifempty HKLM "Software\Fatek"
    ; Keys left behind by installers from before 1.3.
    DeleteRegKey HKLM "Software\MPlcSDK"
    DeleteRegKey HKLM "Software\FBsSDK"

    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_ROOT"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_BIN"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_LIB"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_INCLUDE"
    DeleteRegValue HKLM "SYSTEM\CurrentControlSet\Control\Session Manager\Environment" "${ENV_PREFIX}_BINDINGS"
SectionEnd

; ============================================================================
; Descriptions
; ============================================================================
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore}      "${PRODUCT_NAME} — DLLs, LIBs, headers, bindings, examples, tools, documentation"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecEnvVars}   "Set ${ENV_PREFIX}_* system environment variables"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Start menu shortcuts"
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop}   "Desktop shortcuts"
!insertmacro MUI_FUNCTION_DESCRIPTION_END
