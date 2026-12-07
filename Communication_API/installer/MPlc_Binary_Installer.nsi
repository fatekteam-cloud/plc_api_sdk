;--------------------------------
; MPlc_Binary - Installer
; FATEK M Series / Binary protocol SDK
;
; Packages exactly one build: the Binary configuration's CMake install tree
; plus its language bindings. The ASCII package is a separate, independent
; installer (FBsSDK_ASCII_Installer.nsi) built from its own install tree.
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

;--------------------------------
; Source trees (produced by CMake, see installer/build-installers.ps1)
;
;   SDK_DIR     <root>/install/<arch>/binary
;   BINDING_DIR <root>/install_binding/<arch>/binary
;
; Override on the command line when packaging a different configuration:
;   makensis /DARCH=x86 MPlc_Binary_Installer.nsi
;--------------------------------
!ifndef ARCH
  !define ARCH "x64"
!endif
!ifndef SDK_ROOT
  !define SDK_ROOT "..\install"
!endif
!ifndef BINDING_ROOT
  !define BINDING_ROOT "..\install_binding"
!endif

!define SDK_DIR     "${SDK_ROOT}\${ARCH}\binary"
!define BINDING_DIR "${BINDING_ROOT}\${ARCH}\binary"

;--------------------------------
; Public layout / naming for this protocol
;--------------------------------
!define EXAMPLES_SUBDIR  "MPLC_examples"
!define TOOLS_SUBDIR     "MPLC_Debug_tools"
!define REG_ROOT         "Software\MPlcSDK\Binary"
!define ENV_PREFIX       "MPLC_BINARY_SDK"

; Qt runtime shipped next to the debug tool (Qt5 for the Binary package).
!ifndef QT_PATH
  !define QT_PATH   "C:\Qt\Qt5.15.17\5.15.17\msvc2019\bin"
!endif
!ifndef QT_MAJOR
  !define QT_MAJOR  "5"
!endif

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
; Sections, shortcuts, registry, uninstaller
;--------------------------------
!include "common.nsh"
