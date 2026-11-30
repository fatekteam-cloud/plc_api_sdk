cmake_minimum_required(VERSION 3.16)
project(MPlc_C_Examples C)

set(CMAKE_C_STANDARD 11)

# ============================================================================
# 1. Setup SDK Paths (Source Tree vs Installed SDK)
# ============================================================================
if(TARGET client_lib)
    message(STATUS "Building examples from source tree - using local targets")
    add_library(MPlcSDK::Client ALIAS client_lib)
    if(TARGET packet_maker)
        add_library(MPlcSDK::Binary ALIAS packet_maker)
    endif()
    if(TARGET ascii_protocol)
        add_library(MPlcSDK::ASCII ALIAS ascii_protocol)
    endif()
    if(TARGET cpp_wrapper)
        add_library(MPlcSDK::CppWrapper ALIAS cpp_wrapper)
    endif()
    set(MPLC_INCLUDE_DIRS
        ${CMAKE_SOURCE_DIR}/client_lib/include
        ${CMAKE_SOURCE_DIR}/packet_maker/include
        ${CMAKE_SOURCE_DIR}/ascii_protocol/include
    )
else()
    message(STATUS "Using installed SDK via find_package")
    find_package(MPlcSDK REQUIRED)
    set(MPLC_INCLUDE_DIRS ${MPlcSDK_INCLUDE_DIRS})
endif()

include_directories(${MPLC_INCLUDE_DIRS})

# ============================================================================
# 2. Setup Output Path
# ============================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ============================================================================
# 3. Helper macro to add an example
# ============================================================================
macro(add_example NAME SOURCE)
    add_executable(${NAME} ${SOURCE})
    target_link_libraries(${NAME} MPlcSDK::Client ws2_32 setupapi)
    
    if(TARGET MPlcSDK::CppWrapper)
        target_link_libraries(${NAME} MPlcSDK::CppWrapper)
    endif()
    if(TARGET MPlcSDK::Binary)
        target_link_libraries(${NAME} MPlcSDK::Binary)
    endif()
    if(TARGET MPlcSDK::ASCII)
        target_link_libraries(${NAME} MPlcSDK::ASCII)
    endif()
endmacro()

# ============================================================================
# 4. Register Only Protocol-Relevant Examples
# ============================================================================

# Instead of relying on FATEK_BUILD_BINARY (which isn't propagated to consumers),
# check which imported targets exist.
if(TARGET MPlcSDK::Binary)
    message(STATUS "Registering Binary protocol examples")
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
endif()

if(TARGET MPlcSDK::ASCII)
    message(STATUS "Registering ASCII protocol examples")
    add_example(ascii_basic_read      ascii_basic_read.c)
    add_example(ascii_basic_write     ascii_basic_write.c)
    add_example(ascii_discrete        ascii_discrete.c)
    add_example(ascii_loopback        ascii_loopback.c)
endif()

# ========================================
# Interactive CLI (Always included)
# ========================================
add_executable(mplc_interactive_test_CLI mplc_interactive_test_CLI.c)
target_link_libraries(mplc_interactive_test_CLI MPlcSDK::Client setupapi ws2_32)
if(TARGET MPlcSDK::CppWrapper)
    target_link_libraries(mplc_interactive_test_CLI MPlcSDK::CppWrapper)
endif()
if(TARGET MPlcSDK::Binary)
    target_link_libraries(mplc_interactive_test_CLI MPlcSDK::Binary)
endif()
if(TARGET MPlcSDK::ASCII)
    target_link_libraries(mplc_interactive_test_CLI MPlcSDK::ASCII)
endif()

# ============================================================================
# 5. Copy DLLs to Output Directory
# ============================================================================
if(WIN32)
    set(ALL_EXAMPLES)
    if(TARGET MPlcSDK::Binary)
        list(APPEND ALL_EXAMPLES
            basic_read basic_write batch_operations discrete_operations
            discrete_write_verify enable_disable_test enable_status full_test
            loopback_test plc_control random_access register_write_verify
            test_real_plc test_system_status
        )
    endif()
    if(TARGET MPlcSDK::ASCII)
        list(APPEND ALL_EXAMPLES ascii_basic_read ascii_basic_write ascii_discrete ascii_loopback)
    endif()
    list(APPEND ALL_EXAMPLES mplc_interactive_test_CLI)

    foreach(EXE_NAME ${ALL_EXAMPLES})
        if(TARGET ${EXE_NAME})
            if(TARGET MPlcSDK::Client)
                add_custom_command(TARGET ${EXE_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:MPlcSDK::Client>"
                        "$<TARGET_FILE_DIR:${EXE_NAME}>")
            endif()
            if(TARGET MPlcSDK::Binary)
                add_custom_command(TARGET ${EXE_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:MPlcSDK::Binary>"
                        "$<TARGET_FILE_DIR:${EXE_NAME}>")
            endif()
            if(TARGET MPlcSDK::ASCII)
                add_custom_command(TARGET ${EXE_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:MPlcSDK::ASCII>"
                        "$<TARGET_FILE_DIR:${EXE_NAME}>")
            endif()
        endif()
    endforeach()
endif()