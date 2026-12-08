cmake_minimum_required(VERSION 3.16)

# Version: read from sdk_version.ini at the repository root (also shipped as
# <prefix>/src/sdk_version.ini), so a module built standalone from an installed
# SDK tree reports exactly the same version as the root project.
set(_MPLC_VER 1.3.0)
get_filename_component(_mplc_ver_root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
if(EXISTS "${_mplc_ver_root}/sdk_version.ini" AND
   EXISTS "${_mplc_ver_root}/cmake/Version.cmake")
    include("${_mplc_ver_root}/cmake/Version.cmake")
    mplc_read_version("${_mplc_ver_root}" "ASCII" _MPLC_VER)
endif()

project(ascii_protocol VERSION ${_MPLC_VER} LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Sources are UTF-8; MSVC would otherwise decode them as the ANSI code page
# (C4819) on a Traditional Chinese Windows. The root project sets this too.
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Source files
set(SOURCES
    src/fatek_lrc.c
    src/fatek_ascii_address_parser.c
    src/fatek_ascii_protocol.c
)

# Header files
set(HEADERS
    include/fatek_lrc.h
    include/fatek_ascii_address_parser.h
    include/fatek_ascii_protocol.h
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

    set(ASCII_PROTOCOL_RC ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol_version.rc)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/ascii_protocol_version.rc.in
        ${ASCII_PROTOCOL_RC}
        @ONLY
    )
    list(APPEND SOURCES ${ASCII_PROTOCOL_RC})
endif()

# Create both static and shared libraries
add_library(ascii_protocol_static STATIC ${SOURCES} ${HEADERS})
add_library(ascii_protocol SHARED ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(ascii_protocol_static 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_include_directories(ascii_protocol 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Compile definitions
target_compile_definitions(ascii_protocol
    PRIVATE
        FATEK_ASCII_PROTOCOL_BUILD
)

target_compile_definitions(ascii_protocol_static
    PRIVATE
        FATEK_ASCII_PROTOCOL_BUILD
)

# Windows specific
if(WIN32)
    set_target_properties(ascii_protocol PROPERTIES 
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

# Alias
add_library(ascii_protocol::ascii_protocol ALIAS ascii_protocol)

# ============================================================================
# Install
# ============================================================================
# Only when configured standalone. As part of the root Communication_API
# project the root CMakeLists owns the install rules (single MPlcSDK package,
# one library/ folder); installing here too would duplicate the .lib files and
# ship a second, conflicting ascii_protocolConfig.cmake.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    install(TARGETS ascii_protocol ascii_protocol_static
        EXPORT ascii_protocolTargets
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin
    )

    install(FILES ${HEADERS}
        DESTINATION include
    )

    install(EXPORT ascii_protocolTargets
        DESTINATION lib/cmake/ascii_protocol
        FILE ascii_protocolConfig.cmake
        NAMESPACE ascii_protocol::
    )
endif()
