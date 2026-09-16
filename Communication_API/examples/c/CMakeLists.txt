cmake_minimum_required(VERSION 3.16)
project(MPlc_C_Examples C)

set(CMAKE_C_STANDARD 11)

# ========================================
# Detect SDK installation path
# ========================================

# Check if we are building as part of the main project
if(CMAKE_SOURCE_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/client_lib/include/plc_client.h")
    # Building from source - use source directories
    set(MPLC_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/client_lib/include;${CMAKE_SOURCE_DIR}/packet_maker/include")
    set(MPLC_LIB_DIR "${CMAKE_BINARY_DIR}/lib")
    set(MPLC_LIBS client_lib packet_maker)
    message(STATUS "Building examples from source - using ${MPLC_LIB_DIR}")
else()
    # Installed SDK - use installed paths
    if(EXISTS "C:/Program Files/MPlcSDK_V1.0.11/include")
        set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK_V1.0.11")
    elseif(EXISTS "$ENV{MPLC_SDK_ROOT}/include")
        set(MPLC_SDK_DIR "$ENV{MPLC_SDK_ROOT}")
    else()
        message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
    endif()
    set(MPLC_INCLUDE_DIR "${MPLC_SDK_DIR}/include")
    set(MPLC_LIB_DIR "${MPLC_SDK_DIR}/lib")
    set(MPLC_LIBS client_lib packet_maker)
    message(STATUS "Using installed SDK at: ${MPLC_SDK_DIR}")
endif()

message(STATUS "Using M-PLC SDK at: ${MPLC_SDK_DIR}")

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

# ========================================
# All C Examples
# ========================================

add_executable(basic_read basic_read.c)
target_link_libraries(basic_read client_lib packet_maker)

add_executable(basic_write basic_write.c)
target_link_libraries(basic_write client_lib packet_maker)

add_executable(batch_operations batch_operations.c)
target_link_libraries(batch_operations client_lib packet_maker)

add_executable(discrete_operations discrete_operations.c)
target_link_libraries(discrete_operations client_lib packet_maker)

add_executable(discrete_write_verify discrete_write_verify.c)
target_link_libraries(discrete_write_verify client_lib packet_maker)

add_executable(enable_disable_test enable_disable_test.c)
target_link_libraries(enable_disable_test client_lib packet_maker)

add_executable(enable_status enable_status.c)
target_link_libraries(enable_status client_lib packet_maker)

add_executable(full_test full_test.c)
target_link_libraries(full_test client_lib packet_maker)

add_executable(loopback_test loopback_test.c)
target_link_libraries(loopback_test client_lib packet_maker)

add_executable(plc_control plc_control.c)
target_link_libraries(plc_control client_lib packet_maker)

add_executable(random_access random_access.c)
target_link_libraries(random_access client_lib packet_maker)

add_executable(register_write_verify register_write_verify.c)
target_link_libraries(register_write_verify client_lib packet_maker)

add_executable(test_real_plc test_real_plc.c)
target_link_libraries(test_real_plc client_lib packet_maker)

add_executable(test_system_status test_system_status.c)
target_link_libraries(test_system_status client_lib packet_maker)

add_executable(mplc_interactive_test_CLI 
    mplc_interactive_test_CLI.c
    ${CMAKE_BINARY_DIR}/interactive_test_version.rc
)
target_link_libraries(mplc_interactive_test_CLI client_lib packet_maker setupapi)

# ========================================
# ASCII Protocol Examples (NEW)
# ========================================

add_executable(ascii_basic_read ascii_basic_read.c)
target_link_libraries(ascii_basic_read client_lib packet_maker ascii_protocol)

add_executable(ascii_basic_write ascii_basic_write.c)
target_link_libraries(ascii_basic_write client_lib packet_maker ascii_protocol)

add_executable(ascii_discrete ascii_discrete.c)
target_link_libraries(ascii_discrete client_lib packet_maker ascii_protocol)

add_executable(ascii_loopback ascii_loopback.c)
target_link_libraries(ascii_loopback client_lib packet_maker ascii_protocol)

# ========================================
# Optional: Set output directory
# ========================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")