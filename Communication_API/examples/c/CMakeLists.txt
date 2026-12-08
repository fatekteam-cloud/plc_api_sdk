cmake_minimum_required(VERSION 3.16)
project(MPlc_C_Examples C)

set(CMAKE_C_STANDARD 11)

# ============================================================================
# 0. Link mode
#
# The examples link the SDK dynamically (client_lib.dll next to the .exe) by
# default. Pass -DMPLC_EXAMPLES_STATIC=ON to build them against the static
# libraries instead, which produces self-contained .exe files with no SDK DLLs
# to ship. The static targets carry PLC_STATIC_BUILD themselves, so nothing
# else has to be configured.
# ============================================================================
option(MPLC_EXAMPLES_STATIC
       "Link the examples against the static SDK libraries instead of the DLLs" OFF)

# ============================================================================
# 1. Setup SDK Paths (Source Tree vs Installed SDK)
#
# The chosen targets are stored in plain variables (MPLC_CLIENT,
# MPLC_PROTOCOL, MPLC_CPPWRAP). Variables are used rather than ALIAS targets
# because with an installed SDK the imported target is already named
# MPlcSDK::Client, so an alias with that name would clash.
# ============================================================================
if(TARGET client_lib)
    message(STATUS "Building examples from source tree - using local targets")

    if(MPLC_EXAMPLES_STATIC)
        set(MPLC_CLIENT client_lib_static)
        if(FATEK_PROTOCOL STREQUAL "ASCII")
            set(MPLC_PROTOCOL ascii_protocol_static)
        else()
            set(MPLC_PROTOCOL packet_maker_static)
        endif()
        if(TARGET cpp_wrapper_static)
            set(MPLC_CPPWRAP cpp_wrapper_static)
        endif()
    else()
        set(MPLC_CLIENT client_lib)
        if(FATEK_PROTOCOL STREQUAL "ASCII")
            set(MPLC_PROTOCOL ascii_protocol)
        else()
            set(MPLC_PROTOCOL packet_maker)
        endif()
        if(TARGET cpp_wrapper)
            set(MPLC_CPPWRAP cpp_wrapper)
        endif()
    endif()

    set(MPLC_INCLUDE_DIRS
        ${CMAKE_SOURCE_DIR}/client_lib/include
        ${CMAKE_SOURCE_DIR}/packet_maker/include
        ${CMAKE_SOURCE_DIR}/ascii_protocol/include
    )
    # Which protocol this tree builds, for example registration below.
    set(MPLC_PROTOCOL_KIND ${FATEK_PROTOCOL})
else()
    message(STATUS "Using installed SDK via find_package")
    find_package(MPlcSDK REQUIRED)

    if(MPLC_EXAMPLES_STATIC)
        set(MPLC_CLIENT MPlcSDK::ClientStatic)
        if(TARGET MPlcSDK::ASCIIStatic)
            set(MPLC_PROTOCOL MPlcSDK::ASCIIStatic)
            set(MPLC_PROTOCOL_KIND ASCII)
        elseif(TARGET MPlcSDK::BinaryStatic)
            set(MPLC_PROTOCOL MPlcSDK::BinaryStatic)
            set(MPLC_PROTOCOL_KIND BINARY)
        endif()
        if(TARGET MPlcSDK::CppWrapperStatic)
            set(MPLC_CPPWRAP MPlcSDK::CppWrapperStatic)
        endif()
    else()
        set(MPLC_CLIENT MPlcSDK::Client)
        if(TARGET MPlcSDK::ASCII)
            set(MPLC_PROTOCOL MPlcSDK::ASCII)
            set(MPLC_PROTOCOL_KIND ASCII)
        elseif(TARGET MPlcSDK::Binary)
            set(MPLC_PROTOCOL MPlcSDK::Binary)
            set(MPLC_PROTOCOL_KIND BINARY)
        endif()
        if(TARGET MPlcSDK::CppWrapper)
            set(MPLC_CPPWRAP MPlcSDK::CppWrapper)
        endif()
    endif()

    set(MPLC_INCLUDE_DIRS ${MPlcSDK_INCLUDE_DIRS})
endif()

if(MPLC_EXAMPLES_STATIC)
    message(STATUS "C examples: static link (no SDK DLLs required at run time)")
else()
    message(STATUS "C examples: dynamic link (client_lib.dll is copied next to the .exe)")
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
    target_link_libraries(${NAME} ${MPLC_CLIENT} ws2_32 setupapi)

    if(MPLC_CPPWRAP)
        target_link_libraries(${NAME} ${MPLC_CPPWRAP})
    endif()
    if(MPLC_PROTOCOL)
        target_link_libraries(${NAME} ${MPLC_PROTOCOL})
    endif()
endmacro()

# ============================================================================
# 4. Register Only Protocol-Relevant Examples
#
# Instead of relying on FATEK_BUILD_BINARY (which isn't propagated to
# consumers), use the protocol resolved above.
# ============================================================================
if(MPLC_PROTOCOL_KIND STREQUAL "BINARY")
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

if(MPLC_PROTOCOL_KIND STREQUAL "ASCII")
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
target_link_libraries(mplc_interactive_test_CLI ${MPLC_CLIENT} setupapi ws2_32)
if(MPLC_CPPWRAP)
    target_link_libraries(mplc_interactive_test_CLI ${MPLC_CPPWRAP})
endif()
if(MPLC_PROTOCOL)
    target_link_libraries(mplc_interactive_test_CLI ${MPLC_PROTOCOL})
endif()

# ============================================================================
# 5. Copy DLLs to Output Directory
#
# Only meaningful for a dynamic build: in static mode there is nothing to copy
# and the .exe runs on its own.
# ============================================================================
if(WIN32 AND NOT MPLC_EXAMPLES_STATIC)
    set(ALL_EXAMPLES)
    if(MPLC_PROTOCOL_KIND STREQUAL "BINARY")
        list(APPEND ALL_EXAMPLES
            basic_read basic_write batch_operations discrete_operations
            discrete_write_verify enable_disable_test enable_status full_test
            loopback_test plc_control random_access register_write_verify
            test_real_plc test_system_status
        )
    endif()
    if(MPLC_PROTOCOL_KIND STREQUAL "ASCII")
        list(APPEND ALL_EXAMPLES ascii_basic_read ascii_basic_write ascii_discrete ascii_loopback)
    endif()
    list(APPEND ALL_EXAMPLES mplc_interactive_test_CLI)

    foreach(EXE_NAME ${ALL_EXAMPLES})
        if(TARGET ${EXE_NAME})
            add_custom_command(TARGET ${EXE_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "$<TARGET_FILE:${MPLC_CLIENT}>"
                    "$<TARGET_FILE_DIR:${EXE_NAME}>")
            if(MPLC_PROTOCOL)
                add_custom_command(TARGET ${EXE_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:${MPLC_PROTOCOL}>"
                        "$<TARGET_FILE_DIR:${EXE_NAME}>")
            endif()
        endif()
    endforeach()
endif()
