cmake_minimum_required(VERSION 3.10)
project(MPlcFullCoverageTest VERSION 1.0.8 LANGUAGES C CXX)

# ============================================================================
# Set C++ Standard
# ============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)

# ============================================================================
# Find Required Packages
# ============================================================================
find_package(Threads REQUIRED)

# ============================================================================
# Determine paths - we are in Communication_API/tests_full_coverage/
# So API root is one level up (..)
# ============================================================================
set(API_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
message(STATUS "API Root: ${API_ROOT}")

# ============================================================================
# Verify paths exist
# ============================================================================
if(NOT EXISTS ${API_ROOT})
    message(FATAL_ERROR "Communication_API directory not found at: ${API_ROOT}")
endif()

# ============================================================================
# Include Directories
# ============================================================================
include_directories(
    ${API_ROOT}/packet_maker/include
    ${API_ROOT}/packet_maker/src
    ${API_ROOT}/client_lib/include
    ${API_ROOT}/client_lib/src
    ${API_ROOT}/cpp_wrapper/include
    ${API_ROOT}/cpp_wrapper/src
    ${API_ROOT}/ascii_protocol/include
)

# ============================================================================
# Source Files with absolute paths (INCLUDING fatek_crc.c)
# ============================================================================
set(PACKET_MAKER_SOURCES
    ${API_ROOT}/packet_maker/src/fatek_protocol.c
    ${API_ROOT}/packet_maker/src/address_parser.c
    ${API_ROOT}/packet_maker/src/fatek_crc.c      
)

# Only add if exists
if(EXISTS ${API_ROOT}/packet_maker/src/packet_maker.c)
    list(APPEND PACKET_MAKER_SOURCES ${API_ROOT}/packet_maker/src/packet_maker.c)
endif()

set(ASCII_PROTOCOL_SOURCES
    ${API_ROOT}/ascii_protocol/src/fatek_lrc.c
    ${API_ROOT}/ascii_protocol/src/fatek_ascii_protocol.c
    ${API_ROOT}/ascii_protocol/src/fatek_ascii_address_parser.c
)

set(CLIENT_LIB_SOURCES
    ${API_ROOT}/client_lib/src/plc_client.c
    ${API_ROOT}/client_lib/src/serial_transport.c
    ${API_ROOT}/client_lib/src/tcp_transport.c
)

set(CPP_WRAPPER_SOURCES
    ${API_ROOT}/cpp_wrapper/src/MPlcClient.cpp
)

# ============================================================================
# Create Full Coverage Test Executable
# ============================================================================
add_executable(full_coverage_test
    ${CMAKE_CURRENT_SOURCE_DIR}/full_coverage_test.cpp
    ${PACKET_MAKER_SOURCES}
    ${ASCII_PROTOCOL_SOURCES}
    ${CLIENT_LIB_SOURCES}
    ${CPP_WRAPPER_SOURCES}
)

# ============================================================================
# Link Libraries
# ============================================================================
target_link_libraries(full_coverage_test
    PRIVATE Threads::Threads
)

# Windows-specific libraries
if(WIN32)
    target_link_libraries(full_coverage_test
        PRIVATE ws2_32 winmm
    )
endif()

# ============================================================================
# Compiler Flags - Disable MSVC security warnings
# ============================================================================
if(MSVC)
    target_compile_options(full_coverage_test PRIVATE 
        /W4 
        /D_CRT_SECURE_NO_WARNINGS
        /D_WINSOCK_DEPRECATED_NO_WARNINGS
    )
else()
    target_compile_options(full_coverage_test PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Output Directory
# ============================================================================
set_target_properties(full_coverage_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
)


# ============================================================================
# ASCII Protocol Full Coverage Test  (NEW)
# ============================================================================
add_executable(ascii_full_coverage_test
    ${CMAKE_CURRENT_SOURCE_DIR}/ascii_full_coverage_test.cpp
    ${PACKET_MAKER_SOURCES}
    ${ASCII_PROTOCOL_SOURCES}
    ${CLIENT_LIB_SOURCES}
    ${CPP_WRAPPER_SOURCES}
)

target_link_libraries(ascii_full_coverage_test PRIVATE Threads::Threads)

if(WIN32)
    target_link_libraries(ascii_full_coverage_test PRIVATE ws2_32 winmm)
endif()

if(MSVC)
    target_compile_options(ascii_full_coverage_test PRIVATE
        /W4
        /D_CRT_SECURE_NO_WARNINGS
        /D_WINSOCK_DEPRECATED_NO_WARNINGS
    )
else()
    target_compile_options(ascii_full_coverage_test PRIVATE -Wall -Wextra)
endif()

set_target_properties(ascii_full_coverage_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
)

# ============================================================================
# Custom Target for Running Tests
# ============================================================================
add_custom_target(run_tests
    COMMAND full_coverage_test
    DEPENDS full_coverage_test
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    COMMENT "Running Full Coverage Test Suite..."
)

add_custom_target(run_ascii_tests
    COMMAND ascii_full_coverage_test
    DEPENDS ascii_full_coverage_test
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    COMMENT "Running ASCII Protocol Full Coverage Test..."
)

# ============================================================================
# Print Build Info
# ============================================================================
message(STATUS "")
message(STATUS "M-PLC Full Coverage Test Configuration:")
message(STATUS "  API Root: ${API_ROOT}")
message(STATUS "  C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Binary test output: ${CMAKE_CURRENT_BINARY_DIR}/bin/full_coverage_test")
message(STATUS "  ASCII test output:  ${CMAKE_CURRENT_BINARY_DIR}/bin/ascii_full_coverage_test")
message(STATUS "")