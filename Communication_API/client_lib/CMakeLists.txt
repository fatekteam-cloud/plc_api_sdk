# ============================================================================
# Client Communication Library
#
# Build mode is controlled by FATEK_PROTOCOL (set by the root CMakeLists).
#   BINARY   — link against packet_maker only
#   ASCII    — link against ascii_protocol only
#   COMBINED — link against both
# ============================================================================

cmake_minimum_required(VERSION 3.16)

project(client_lib VERSION 1.2.0 LANGUAGES C)

# ============================================================================
# Protocol selection
# ============================================================================
# Normally set by the root CMakeLists (CACHE STRING, BINARY/ASCII/COMBINED).
# When this directory is configured standalone, default it to BINARY so the
# module can be built on its own.
if(NOT DEFINED FATEK_PROTOCOL OR FATEK_PROTOCOL STREQUAL "")
    set(FATEK_PROTOCOL "BINARY" CACHE STRING
        "Which protocol to build: BINARY, ASCII, or COMBINED")
    set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII COMBINED)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        message(STATUS "client_lib standalone build: defaulting FATEK_PROTOCOL to BINARY")
    endif()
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
    elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
        add_compile_definitions(FATEK_BUILD_BINARY=1 FATEK_BUILD_ASCII=1 FATEK_BUILD_COMBINED=1)
    endif()
    if(FATEK_PROTOCOL STREQUAL "BINARY" OR FATEK_PROTOCOL STREQUAL "COMBINED")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker
                         ${CMAKE_CURRENT_BINARY_DIR}/packet_maker)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol
                         ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol)
    endif()
endif()

find_package(Threads REQUIRED)

# ============================================================================
# Source files (same in every build mode)
# ============================================================================
set(CLIENT_SOURCES
    src/plc_client.c
    src/tcp_transport.c
    src/serial_transport.c
)

set(CLIENT_HEADERS
    include/plc_client.h
    src/tcp_transport.h
    src/serial_transport.h
)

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
if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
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
elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
    set(PROTOCOL_LIB_SHARED  packet_maker ascii_protocol)
    set(PROTOCOL_LIB_STATIC  packet_maker_static ascii_protocol_static)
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