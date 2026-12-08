# Packet Maker Library
#
# This directory is normally added via add_subdirectory() from the top-level
# Communication_API project. It also supports being configured standalone:
#   cmake -S packet_maker -B build
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # Standalone build: we are the top-level project.
    # Version: read from sdk_version.ini at the repository root (also shipped as
# <prefix>/src/sdk_version.ini), so a module built standalone from an installed
# SDK tree reports exactly the same version as the root project.
set(_MPLC_VER 1.3.0)
get_filename_component(_mplc_ver_root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
if(EXISTS "${_mplc_ver_root}/sdk_version.ini" AND
   EXISTS "${_mplc_ver_root}/cmake/Version.cmake")
    include("${_mplc_ver_root}/cmake/Version.cmake")
    mplc_read_version("${_mplc_ver_root}" "BINARY" _MPLC_VER)
endif()

project(packet_maker VERSION ${_MPLC_VER} LANGUAGES C)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    # Sources are UTF-8; MSVC would otherwise decode them as the ANSI code page (C4819).
    if(MSVC)
        add_compile_options(/utf-8)
    endif()
else()
    # Subdirectory build: inherit version from the parent project when the
    # module is not given its own, so there is a single source of truth.
    if(NOT DEFINED PROJECT_VERSION_MAJOR OR PROJECT_VERSION_MAJOR STREQUAL "")
        set(PROJECT_VERSION_MAJOR 1)
        set(PROJECT_VERSION_MINOR 2)
        set(PROJECT_VERSION_PATCH 0)
    endif()
endif()

set(SOURCES 
    src/fatek_protocol.c 
    src/fatek_crc.c
    src/address_parser.c
)
set(HEADERS 
    include/fatek_protocol.h 
    include/address_parser.h
    src/fatek_crc.h
)

# ==================== Version Resource (Windows) ====================
# Generate the .rc here, in this module's own binary dir, so that this
# library owns its version resource and can be built standalone.
if(WIN32)
    # Fallback: when built standalone, PRODUCT_VERSION_* is not defined
    # by the top-level project, so derive it from PROJECT_VERSION.
    if(NOT DEFINED PRODUCT_VERSION_MAJOR)
        set(PRODUCT_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
        set(PRODUCT_VERSION_MINOR ${PROJECT_VERSION_MINOR})
        set(PRODUCT_VERSION_PATCH ${PROJECT_VERSION_PATCH})
        set(PRODUCT_VERSION_TWEAK ${PROJECT_VERSION_TWEAK})
    endif()
    if(NOT DEFINED PRODUCT_VERSION_BUILD)
        set(PRODUCT_VERSION_BUILD 0)
    endif()
    if(NOT DEFINED PRODUCT_VERSION_STRING)
        set(PRODUCT_VERSION_STRING
            "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")
    endif()

    set(PACKET_MAKER_RC ${CMAKE_CURRENT_BINARY_DIR}/packet_maker_version.rc)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/packet_maker_version.rc.in
        ${PACKET_MAKER_RC}
        @ONLY
    )
    list(APPEND SOURCES ${PACKET_MAKER_RC})
endif()

# Create both static and shared libraries
add_library(packet_maker_static STATIC ${SOURCES} ${HEADERS})
add_library(packet_maker SHARED ${SOURCES} ${HEADERS})

target_include_directories(packet_maker PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(packet_maker_static PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Alias for easy linking
add_library(packet_maker::packet_maker ALIAS packet_maker)

if(WIN32)
    set_target_properties(packet_maker PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()