# ============================================================================
# C++ Wrapper Library
#
# Normally added via add_subdirectory() from the top-level Communication_API
# project. This file is also shipped under <prefix>/src/cpp_wrapper, so it must
# carry its own cmake_minimum_required() and be able to configure standalone:
#   cmake -S <prefix>/src/cpp_wrapper -B build -DFATEK_PROTOCOL=BINARY
# In that case the sibling modules (client_lib, packet_maker/ascii_protocol)
# are added from the same installed source tree.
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

project(cpp_wrapper VERSION ${_MPLC_VER} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==================== Standalone build support ====================
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(CMAKE_C_STANDARD 11)
    # Sources are UTF-8; MSVC would otherwise decode them as the ANSI code page
    # (C4819) on a Traditional Chinese Windows. The root project sets this too.
    if(MSVC)
        add_compile_options(/utf-8)
    endif()
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

    if(NOT DEFINED FATEK_PROTOCOL OR FATEK_PROTOCOL STREQUAL "")
        set(FATEK_PROTOCOL "BINARY" CACHE STRING
            "Which protocol to build: BINARY or ASCII")
        set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII)
        message(STATUS "cpp_wrapper standalone build: defaulting FATEK_PROTOCOL to BINARY")
    endif()
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)

    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_compile_definitions(FATEK_BUILD_BINARY=1)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        add_compile_definitions(FATEK_BUILD_ASCII=1)
    endif()

    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker
                         ${CMAKE_CURRENT_BINARY_DIR}/packet_maker)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol
                         ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol)
    endif()
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../client_lib
                     ${CMAKE_CURRENT_BINARY_DIR}/client_lib)
else()
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)
endif()

find_package(Threads REQUIRED)

set(SOURCES
    src/MPlcClient.cpp
)
set(HEADERS
    include/MPlcClient.hpp
)

add_library(cpp_wrapper STATIC ${SOURCES} ${HEADERS})

target_include_directories(cpp_wrapper PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(cpp_wrapper PRIVATE src)

# Ensure Windows exports symbols properly for the DLL
target_compile_definitions(cpp_wrapper PRIVATE CPP_WRAPPER_BUILDING)
if(WIN32)
    set_target_properties(cpp_wrapper PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# Only add the ASCII include path if ASCII is being built
if(FATEK_PROTOCOL STREQUAL "ASCII")
    target_include_directories(cpp_wrapper
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include)
endif()

# Decide which protocol libraries to link based on FATEK_PROTOCOL
if(FATEK_PROTOCOL STREQUAL "BINARY")
    target_link_libraries(cpp_wrapper
        client_lib
        packet_maker
        Threads::Threads)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    target_link_libraries(cpp_wrapper
        client_lib
        ascii_protocol
        Threads::Threads)
else()
    message(FATAL_ERROR "Unknown FATEK_PROTOCOL: ${FATEK_PROTOCOL}")
endif()

if(WIN32)
    target_link_libraries(cpp_wrapper ws2_32)
endif()

# ============================================================================
# Static flavour
#
# cpp_wrapper is already a STATIC library, but it is compiled against the
# SHARED client_lib, so its objects reference plc_client_* through
# __declspec(dllimport) (i.e. __imp_plc_client_*). Linking such a .lib into an
# application that uses client_lib_static fails with 32 unresolved externals.
#
# cpp_wrapper_static is the same code compiled with PLC_STATIC_BUILD and linked
# against the static client/protocol libraries. Use it (target
# MPlcSDK::CppWrapperStatic) when you want a self-contained .exe.
# ============================================================================
add_library(cpp_wrapper_static STATIC ${SOURCES} ${HEADERS})

target_include_directories(cpp_wrapper_static PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(cpp_wrapper_static PRIVATE src)

# Same macro the consumer would need: makes plc_client.h emit plain (non
# dllimport) declarations, so the wrapper's calls resolve against the static
# client library.
target_compile_definitions(cpp_wrapper_static
    PRIVATE  CPP_WRAPPER_BUILDING
    PUBLIC   PLC_STATIC_BUILD)

if(FATEK_PROTOCOL STREQUAL "ASCII")
    target_include_directories(cpp_wrapper_static
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include)
endif()

if(FATEK_PROTOCOL STREQUAL "BINARY")
    target_link_libraries(cpp_wrapper_static
        client_lib_static
        packet_maker_static
        Threads::Threads)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    target_link_libraries(cpp_wrapper_static
        client_lib_static
        ascii_protocol_static
        Threads::Threads)
endif()

if(WIN32)
    target_link_libraries(cpp_wrapper_static ws2_32)
endif()