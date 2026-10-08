cmake_minimum_required(VERSION 3.16)
project(MPlc_C_Examples C)

set(CMAKE_C_STANDARD 11)

# ========================================
# Detect SDK installation path
# ========================================

if(CMAKE_SOURCE_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/client_lib/include/plc_client.h")
    # Building from source - use source directories
    set(MPLC_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/client_lib/include;${CMAKE_SOURCE_DIR}/packet_maker/include")
    set(MPLC_LIB_DIR "${CMAKE_BINARY_DIR}/lib")
    message(STATUS "Building examples from source - using ${MPLC_LIB_DIR}")
else()
    # Installed SDK - use installed paths
    if(EXISTS "C:/Program Files/MPlcSDK_V1.1.0/include")
        set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK_V1.1.0")
    elseif(EXISTS "$ENV{MPLC_SDK_ROOT}/include")
        set(MPLC_SDK_DIR "$ENV{MPLC_SDK_ROOT}")
    else()
        message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
    endif()
    set(MPLC_INCLUDE_DIR "${MPLC_SDK_DIR}/include")
    set(MPLC_LIB_DIR "${MPLC_SDK_DIR}/lib")
    message(STATUS "Using installed SDK at: ${MPLC_SDK_DIR}")
endif()

# ========================================
# Helper: add an example that links client_lib plus one protocol lib.
# The target is silently skipped if its protocol library isn't being built.
# ========================================
function(add_mplc_example EXAMPLE_NAME SOURCE_FILE PROTOCOL)
    if(PROTOCOL STREQUAL "binary")
        if(NOT TARGET packet_maker)
            return()
        endif()
        set(_proto_lib packet_maker)
    elseif(PROTOCOL STREQUAL "ascii")
        if(NOT TARGET ascii_protocol)
            return()
        endif()
        set(_proto_lib ascii_protocol)
    else()
        message(FATAL_ERROR "add_mplc_example: PROTOCOL must be 'binary' or 'ascii', got '${PROTOCOL}'")
    endif()

    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    target_link_libraries(${EXAMPLE_NAME} client_lib ${_proto_lib})
endfunction()

# ========================================
# Binary-protocol C Examples
# ========================================
add_mplc_example(basic_read              basic_read.c              binary)
add_mplc_example(basic_write             basic_write.c             binary)
add_mplc_example(batch_operations        batch_operations.c        binary)
add_mplc_example(discrete_operations     discrete_operations.c     binary)
add_mplc_example(discrete_write_verify   discrete_write_verify.c   binary)
add_mplc_example(enable_disable_test     enable_disable_test.c     binary)
add_mplc_example(enable_status           enable_status.c           binary)
add_mplc_example(full_test               full_test.c               binary)
add_mplc_example(loopback_test           loopback_test.c           binary)
add_mplc_example(plc_control             plc_control.c             binary)
add_mplc_example(random_access           random_access.c           binary)
add_mplc_example(register_write_verify   register_write_verify.c   binary)
add_mplc_example(test_real_plc           test_real_plc.c           binary)
add_mplc_example(test_system_status      test_system_status.c      binary)

# ========================================
# ASCII-protocol C Examples
# ========================================
add_mplc_example(ascii_basic_read        ascii_basic_read.c        ascii)
add_mplc_example(ascii_basic_write       ascii_basic_write.c       ascii)
add_mplc_example(ascii_discrete          ascii_discrete.c          ascii)
add_mplc_example(ascii_loopback          ascii_loopback.c          ascii)

# ========================================
# Interactive CLI — protocol-agnostic.
# Links whatever protocol library is being built. In COMBINED builds it links
# ========================================
add_executable(mplc_interactive_test_CLI
    mplc_interactive_test_CLI.c
    ${CMAKE_BINARY_DIR}/interactive_test_version.rc
)
target_link_libraries(mplc_interactive_test_CLI client_lib)
if(TARGET packet_maker)
    target_link_libraries(mplc_interactive_test_CLI packet_maker)
endif()
if(TARGET ascii_protocol)
    target_link_libraries(mplc_interactive_test_CLI ascii_protocol)
endif()
target_link_libraries(mplc_interactive_test_CLI setupapi)

# ========================================
# Set output directory
# ========================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")