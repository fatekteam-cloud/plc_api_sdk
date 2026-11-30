# ============================================================================
# Client Communication Library
#
# Build mode is controlled by FATEK_PROTOCOL (set by the root CMakeLists).
#   BINARY   — link against packet_maker only
#   ASCII    — link against ascii_protocol only
#   COMBINED — link against both
# ============================================================================

project(client_lib VERSION 1.2.0 LANGUAGES C)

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

# Add version resource for Windows
if(WIN32)
    list(APPEND CLIENT_SOURCES ${CMAKE_BINARY_DIR}/client_lib_version.rc)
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