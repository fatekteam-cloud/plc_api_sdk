# ============================================================================
# Client Communication Library
#
# Build mode is controlled by FATEK_PROTOCOL (set by the root CMakeLists).
#   BINARY   — link against packet_maker only
#   ASCII    — link against ascii_protocol only
#
# Each mode compiles exactly one protocol back end (src/plc_client_binary.c or
# src/plc_client_ascii.c) next to the protocol-independent src/plc_client.c.
# ============================================================================

cmake_minimum_required(VERSION 3.16)

# Version: read from sdk_version.ini at the repository root (also shipped as
# <prefix>/src/sdk_version.ini), so a module built standalone from an installed
# SDK tree reports exactly the same version as the root project.
set(_MPLC_VER 1.3.0)
get_filename_component(_mplc_ver_root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
if(EXISTS "${_mplc_ver_root}/sdk_version.ini" AND
   EXISTS "${_mplc_ver_root}/cmake/Version.cmake")
    include("${_mplc_ver_root}/cmake/Version.cmake")
    mplc_read_version("${_mplc_ver_root}" "${FATEK_PROTOCOL}" _MPLC_VER)
endif()

project(client_lib VERSION ${_MPLC_VER} LANGUAGES C)

# ============================================================================
# Protocol selection
# ============================================================================
# Normally set by the root CMakeLists (CACHE STRING, BINARY/ASCII).
# When this directory is configured standalone we have to guess. The installed
# SDK ships only ONE protocol module next to this directory (src/packet_maker
# or src/ascii_protocol), so detect that first: guessing "BINARY" blindly would
# make an ASCII SDK source drop fail with "packet_maker is not an existing
# directory".
if(NOT DEFINED FATEK_PROTOCOL OR FATEK_PROTOCOL STREQUAL "")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/CMakeLists.txt" AND
       NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker/CMakeLists.txt")
        set(_mplc_default_protocol "ASCII")
    else()
        set(_mplc_default_protocol "BINARY")
    endif()
    set(FATEK_PROTOCOL "${_mplc_default_protocol}" CACHE STRING
        "Which protocol to build: BINARY or ASCII")
    set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        message(STATUS "client_lib standalone build: defaulting FATEK_PROTOCOL to ${FATEK_PROTOCOL}")
    endif()
    unset(_mplc_default_protocol)
endif()
string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)

# Standalone builds must locate the protocol library themselves.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_C_STANDARD 11)
    # Sources are UTF-8; MSVC would otherwise decode them as the ANSI code page
    # (C4819) on a Traditional Chinese Windows. The root project sets this too.
    if(MSVC)
        add_compile_options(/utf-8)
    endif()
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    # Keep .dll in bin/ and .lib in lib/, matching the root project's layout.
    # Without an explicit ARCHIVE_OUTPUT_DIRECTORY the Visual Studio generator
    # places the import library inconsistently with what consumers look for.
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/lib)
    # plc_client.h hard-errors unless one of the FATEK_BUILD_* macros is set.
    # The root project supplies these globally; standalone builds must do it
    # themselves. The INTERFACE definitions further down only reach consumers,
    # not client_lib's own compilation.
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_compile_definitions(FATEK_BUILD_BINARY=1)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        add_compile_definitions(FATEK_BUILD_ASCII=1)
    endif()
    # Human-readable presence of each protocol module, for the error messages
    # below ("present" / "missing").
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker/CMakeLists.txt")
        set(_mplc_binary_state "present")
    else()
        set(_mplc_binary_state "missing")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/CMakeLists.txt")
        set(_mplc_ascii_state "present")
    else()
        set(_mplc_ascii_state "missing")
    endif()

    # Verify the requested protocol module is actually present before adding it.
    # In an installed SDK tree only ONE of the two exists, so a mismatched
    # -DFATEK_PROTOCOL would otherwise surface as the cryptic
    # "add_subdirectory given source ... which is not an existing directory".
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker/CMakeLists.txt")
            message(FATAL_ERROR
                "FATEK_PROTOCOL=BINARY but packet_maker was not found at "
                "'${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker'.\n"
                "This source tree looks like an ASCII SDK "
                "(../ascii_protocol ${_mplc_ascii_state}).\n"
                "Configure with -DFATEK_PROTOCOL=ASCII, or use the Binary SDK tree.")
        endif()
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker
                         ${CMAKE_CURRENT_BINARY_DIR}/packet_maker)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/CMakeLists.txt")
            message(FATAL_ERROR
                "FATEK_PROTOCOL=ASCII but ascii_protocol was not found at "
                "'${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol'.\n"
                "This source tree looks like a Binary SDK "
                "(../packet_maker ${_mplc_binary_state}).\n"
                "Configure with -DFATEK_PROTOCOL=BINARY, or use the ASCII SDK tree.")
        endif()
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol
                         ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol)
    endif()
endif()

find_package(Threads REQUIRED)

# ============================================================================
# Source files
#
# plc_client.c is the protocol-independent layer. The back end is picked by
# FATEK_PROTOCOL so that a Binary build never compiles a line of ASCII code
# (and vice versa) — the two implementations share no symbols.
# ============================================================================
set(CLIENT_SOURCES
    src/plc_client.c
    src/tcp_transport.c
    src/serial_transport.c
)

if(FATEK_PROTOCOL STREQUAL "BINARY")
    list(APPEND CLIENT_SOURCES src/plc_client_binary.c)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    list(APPEND CLIENT_SOURCES src/plc_client_ascii.c)
else()
    message(FATAL_ERROR "client_lib: FATEK_PROTOCOL must be BINARY or ASCII, got '${FATEK_PROTOCOL}'")
endif()

# Only the header of the protocol being built is listed: the installed source
# tree ships exactly one of them, and the file list must not reference the
# other (it would not exist there).
set(CLIENT_HEADERS
    include/plc_client.h
    src/plc_client_internal.h
    src/tcp_transport.h
    src/serial_transport.h
)
if(FATEK_PROTOCOL STREQUAL "BINARY")
    list(APPEND CLIENT_HEADERS include/plc_client_binary.h)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    list(APPEND CLIENT_HEADERS include/plc_client_ascii.h)
endif()

# ==================== Version Resource (Windows) ====================
# Generate the .rc here, in this module's own binary dir, so that this
# library owns its version resource and can be built standalone.
# (Do NOT reference ${CMAKE_BINARY_DIR} here: that is the TOP-LEVEL build
#  directory and the file would only exist when built from the root project.)
if(WIN32)
    # Fallback: when built standalone, PRODUCT_VERSION_* is not defined by the
    # top-level project, so derive it from this project's own version.
    if(NOT DEFINED PRODUCT_VERSION_MAJOR)
        set(PRODUCT_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
        set(PRODUCT_VERSION_MINOR ${PROJECT_VERSION_MINOR})
        set(PRODUCT_VERSION_PATCH ${PROJECT_VERSION_PATCH})
    endif()
    if(NOT DEFINED PRODUCT_VERSION_BUILD)
        set(PRODUCT_VERSION_BUILD 0)
    endif()
    if(NOT DEFINED PRODUCT_VERSION_STRING)
        set(PRODUCT_VERSION_STRING
            "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")
    endif()

    set(CLIENT_LIB_RC ${CMAKE_CURRENT_BINARY_DIR}/client_lib_version.rc)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/client_lib_version.rc.in
        ${CLIENT_LIB_RC}
        @ONLY
    )
    list(APPEND CLIENT_SOURCES ${CLIENT_LIB_RC})
endif()

# ============================================================================
# Static and shared libraries
# ============================================================================
add_library(client_lib_static STATIC ${CLIENT_SOURCES} ${CLIENT_HEADERS})
add_library(client_lib        SHARED ${CLIENT_SOURCES} ${CLIENT_HEADERS})

# ============================================================================
# DLL Export Definitions
# ============================================================================
target_compile_definitions(client_lib PRIVATE PLC_CLIENT_BUILDING)
target_compile_definitions(client_lib_static PRIVATE PLC_STATIC_BUILD)

# Consumers of the static library need the same macro. Without it plc_client.h
# expands PLC_CLIENT_API to __declspec(dllimport) and every call fails at link
# time with "unresolved external symbol __imp_plc_client_*". Exposing it as an
# INTERFACE definition means linking the static target is enough on its own.
target_compile_definitions(client_lib_static INTERFACE PLC_STATIC_BUILD)

# ============================================================================
# Include directories
# ============================================================================
target_include_directories(client_lib_static PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(client_lib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(client_lib        PRIVATE src)
target_include_directories(client_lib_static PRIVATE src)

# Pull in ASCII protocol headers only when the ASCII code is actually compiled
if(FATEK_PROTOCOL STREQUAL "ASCII")
    target_include_directories(client_lib
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include)
    target_include_directories(client_lib_static
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include)
endif()

# ============================================================================
# Link against the protocol library(ies) selected by FATEK_PROTOCOL
# ============================================================================
if(FATEK_PROTOCOL STREQUAL "BINARY")
    set(PROTOCOL_LIB_SHARED  packet_maker)
    set(PROTOCOL_LIB_STATIC  packet_maker_static)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    set(PROTOCOL_LIB_SHARED  ascii_protocol)
    set(PROTOCOL_LIB_STATIC  ascii_protocol_static)
else()
    message(FATAL_ERROR "Unknown FATEK_PROTOCOL: ${FATEK_PROTOCOL}")
endif()

target_link_libraries(client_lib        ${PROTOCOL_LIB_SHARED} ${CMAKE_THREAD_LIBS_INIT})
target_link_libraries(client_lib_static ${PROTOCOL_LIB_STATIC} ${CMAKE_THREAD_LIBS_INIT})

# ============================================================================
# Windows-specific
# ============================================================================
if(WIN32)
    target_link_libraries(client_lib        ws2_32)
    target_link_libraries(client_lib_static ws2_32)
    # NOTE: WINDOWS_EXPORT_ALL_SYMBOLS has been removed in favor of explicit PLC_CLIENT_API macros
endif()

# ============================================================================
# Alias
# ============================================================================
add_library(client_lib::client_lib ALIAS client_lib)