cmake_minimum_required(VERSION 3.16)
project(MPlc_C_Examples C)

set(CMAKE_C_STANDARD 11)

# ============================================================================
# 1. Setup Include & Lib Paths
# ============================================================================
# If configuring from the INSTALLED SDK, provide -DMPLC_SDK_ROOT="C:/Path"
# If configuring from SOURCE, use the source tree directories.
if(DEFINED MPLC_SDK_ROOT)
    set(INCLUDE_DIR "${MPLC_SDK_ROOT}/include")
    set(LIB_DIR "${MPLC_SDK_ROOT}/library")
else()
    # Fallback for source tree
    set(INCLUDE_DIR "${CMAKE_SOURCE_DIR}/client_lib/include;${CMAKE_SOURCE_DIR}/packet_maker/include;${CMAKE_SOURCE_DIR}/ascii_protocol/include")
    set(LIB_DIR "${CMAKE_BINARY_DIR}/lib")
endif()

include_directories(${INCLUDE_DIR})
link_directories(${LIB_DIR})

# ============================================================================
# 2. Setup Output Path
# ============================================================================
# Enforce all compiled executables to output directly to D:/PLC_Examples
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "D:/PLC_Examples")

# ============================================================================
# 3. Define Executables
# ============================================================================
# Simple macro to link all libs explicitly
macro(add_example NAME SOURCE)
    add_executable(${NAME} ${SOURCE})
    target_link_libraries(${NAME} client_lib)
    
    # Only link the specific protocol that exists in this build
    if(TARGET packet_maker)
        target_link_libraries(${NAME} packet_maker)
    endif()
    if(TARGET ascii_protocol)
        target_link_libraries(${NAME} ascii_protocol)
    endif()
    
    target_link_libraries(${NAME} ws2_32 setupapi)
endmacro()

# Binary examples
add_example(basic_read            basic_read.c)
add_example(basic_write           basic_write.c)
add_example(batch_operations      batch_operations.c)
add_example(discrete_operations   discrete_operations.c)
add_example(discrete_write_verify discrete_write_verify.c)
add_example(enable_disable_test   enable_disable_test.c)
add_example(enable_status         enable_status.c)
add_example(full_test             full_test.c)
add_example(loopback_test         loopback_test.c)
add_example(plc_control           plc_control.c)
add_example(random_access         random_access.c)
add_example(register_write_verify register_write_verify.c)
add_example(test_real_plc         test_real_plc.c)
add_example(test_system_status    test_system_status.c)

# ASCII examples
add_example(ascii_basic_read      ascii_basic_read.c)
add_example(ascii_basic_write     ascii_basic_write.c)
add_example(ascii_discrete        ascii_discrete.c)
add_example(ascii_loopback        ascii_loopback.c)

# ========================================
# Interactive CLI (Simplified)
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
target_link_libraries(mplc_interactive_test_CLI setupapi ws2_32)