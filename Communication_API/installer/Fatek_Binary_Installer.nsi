;--------------------------------
; Fatek_Binary - Installer
; FATEK M Series / Binary protocol SDK
;
; Packages exactly one build: the Binary configuration's CMake install tree
; plus its language bindings, for one architecture (x86 or x64).
; The ASCII package is a separate, independent installer
; (Fatek_ASCII_Installer.nsi) built from its own install tree.
;--------------------------------

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

;--------------------------------
; Architecture
;--------------------------------
; x86 and x64 produce four separate packages in total:
;   Fatek_Binary_x86_Setup_V<ver>.exe   Fatek_Binary_x64_Setup_V<ver>.exe
;   Fatek_ASCII_x86_Setup_V<ver>.exe    Fatek_ASCII_x64_Setup_V<ver>.exe
;
;   makensis /DARCH=x86 Fatek_Binary_Installer.nsi
!ifndef ARCH
  !define ARCH "x64"
!endif
!if "${ARCH}" == "x86"
  !define ARCH_TAG    "x86"
  !define INSTALL_ARCH_DIR "Win32"
  !define PROGRAMFILES   "$PROGRAMFILES32"
!else
  !define ARCH_TAG    "x64"
  !define INSTALL_ARCH_DIR "x64"
  !define PROGRAMFILES   "$PROGRAMFILES64"
!endif

;--------------------------------
; Product identity
;--------------------------------
!define PRODUCT_NAME        "FATEK Binary SDK (M Series)"
!define PRODUCT_SHORTNAME   "Fatek_Binary_${ARCH_TAG}"
!define PROTOCOL_NAME       "Binary (M Series)"
; Version comes from sdk_version.ini (see installer/build-installers.ps1,
; which reads it and passes /DPRODUCT_VERSION=... /DPRODUCT_VERSION_NUM=...).
; The values below are only a fallback for running makensis by hand.
!ifndef PRODUCT_VERSION
  !define PRODUCT_VERSION     "1.3.0"
!endif
!ifndef PRODUCT_VERSION_NUM
  !define PRODUCT_VERSION_NUM "1.3.0.0"
!endif

;--------------------------------
; Source trees (produced by CMake, see installer/build-installers.ps1)
;
;   SDK_DIR     <root>/install/<arch>/binary
;   BINDING_DIR <root>/install_binding/<arch>/binary
;--------------------------------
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
!define REG_ROOT         "Software\Fatek\BinarySDK\${ARCH_TAG}"
!define ENV_PREFIX       "FATEK_BINARY_SDK_${ARCH_TAG}"

; Qt runtime shipped next to the debug tool (Qt5 for the Binary package).
; Override with /DQT_PATH=... ; set NO_QT to skip it entirely.
!ifndef QT_PATH
  !define QT_PATH   "C:\Qt\Qt5.15.17\5.15.17\msvc2019\bin"
!endif
!ifndef QT_MAJOR
  !define QT_MAJOR  "5"
!endif

;--------------------------------
; General
;--------------------------------
Name "${PRODUCT_NAME} (${ARCH_TAG})"
OutFile "Fatek_Binary_${ARCH_TAG}_Setup_V${PRODUCT_VERSION}.exe"
InstallDir "${PROGRAMFILES}\FATEK\PLC_SDK\Binary\${ARCH_TAG}"
RequestExecutionLevel admin
SetCompressor /SOLID lzma

;--------------------------------
; Version Information
;--------------------------------
VIProductVersion "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "ProductName"     "FATEK Binary SDK (${ARCH_TAG})"
VIAddVersionKey "CompanyName"     "Fatek Automation"
VIAddVersionKey "FileDescription" "FATEK Binary SDK Installer (${ARCH_TAG})"
VIAddVersionKey "FileVersion"     "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "ProductVersion"  "${PRODUCT_VERSION_NUM}"
VIAddVersionKey "LegalCopyright"  "Copyright (c) 2026 Fatek Automation"

;--------------------------------
; Interface Settings
;--------------------------------
!define MUI_ABORTWARNING
; No license page: this package ships without a bundled license file.
; If a license file is added back, restore
;   !insertmacro MUI_PAGE_LICENSE "license.txt"
; right here.
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

;--------------------------------
; Sections, shortcuts, registry, uninstaller
;--------------------------------
!include "common.nsh"
