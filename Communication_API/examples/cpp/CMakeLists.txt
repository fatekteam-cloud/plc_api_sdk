cmake_minimum_required(VERSION 3.16)
project(MPlc_CPP_Examples CXX)

set(CMAKE_CXX_STANDARD 17)

# ============================================================================
# 0. Link mode
#
# Dynamic by default (the SDK DLLs are copied next to the .exe). Pass
# -DMPLC_EXAMPLES_STATIC=ON for self-contained .exe files.
#
# NOTE: the C++ wrapper must match the link mode. cpp_wrapper.lib is compiled
# against the shared client_lib and therefore imports plc_client_* from the
# DLL; combining it with client_lib_static fails with unresolved __imp_*
# symbols. cpp_wrapper_static is the matching flavour for static builds.
# ============================================================================
option(MPLC_EXAMPLES_STATIC
       "Link the examples against the static SDK libraries instead of the DLLs" OFF)

# ============================================================================
# 1. Setup SDK Paths (Source Tree vs Installed SDK)
# ============================================================================
if(TARGET client_lib)
    message(STATUS "Building C++ examples from source tree - using local targets")

    if(MPLC_EXAMPLES_STATIC)
        set(MPLC_CLIENT   client_lib_static)
        set(MPLC_CPPWRAP  cpp_wrapper_static)
        if(FATEK_PROTOCOL STREQUAL "ASCII")
            set(MPLC_PROTOCOL ascii_protocol_static)
        else()
            set(MPLC_PROTOCOL packet_maker_static)
        endif()
    else()
        set(MPLC_CLIENT   client_lib)
        set(MPLC_CPPWRAP  cpp_wrapper)
        if(FATEK_PROTOCOL STREQUAL "ASCII")
            set(MPLC_PROTOCOL ascii_protocol)
        else()
            set(MPLC_PROTOCOL packet_maker)
        endif()
    endif()
    set(MPLC_PROTOCOL_KIND ${FATEK_PROTOCOL})

    set(MPLC_INCLUDE_DIRS
        ${CMAKE_SOURCE_DIR}/client_lib/include
        ${CMAKE_SOURCE_DIR}/packet_maker/include
        ${CMAKE_SOURCE_DIR}/ascii_protocol/include
        ${CMAKE_SOURCE_DIR}/cpp_wrapper/include
    )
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
        set(MPLC_CPPWRAP MPlcSDK::CppWrapperStatic)
    else()
        set(MPLC_CLIENT MPlcSDK::Client)
        if(TARGET MPlcSDK::ASCII)
            set(MPLC_PROTOCOL MPlcSDK::ASCII)
            set(MPLC_PROTOCOL_KIND ASCII)
        elseif(TARGET MPlcSDK::Binary)
            set(MPLC_PROTOCOL MPlcSDK::Binary)
            set(MPLC_PROTOCOL_KIND BINARY)
        endif()
        set(MPLC_CPPWRAP MPlcSDK::CppWrapper)
    endif()

    set(MPLC_INCLUDE_DIRS ${MPlcSDK_INCLUDE_DIRS})
endif()

if(MPLC_EXAMPLES_STATIC)
    message(STATUS "C++ examples: static link (no SDK DLLs required at run time)")
else()
    message(STATUS "C++ examples: dynamic link (client_lib.dll is copied next to the .exe)")
endif()

include_directories(${MPLC_INCLUDE_DIRS})

# ============================================================================
# 2. Helper: add a C++ example
# ============================================================================
function(add_mplc_cpp_example EXAMPLE_NAME SOURCE_FILE PROTOCOL)
    # Only build the example when the requested protocol is the one this SDK
    # was built for.
    if(NOT PROTOCOL STREQUAL MPLC_PROTOCOL_KIND)
        string(TOLOWER "${PROTOCOL}" _wanted)
        string(TOLOWER "${MPLC_PROTOCOL_KIND}" _have)
        if(NOT _wanted STREQUAL _have)
            message(STATUS "Skipping ${EXAMPLE_NAME} (${PROTOCOL} protocol not found)")
            return()
        endif()
    endif()

    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    target_link_libraries(${EXAMPLE_NAME} ${MPLC_CLIENT} ${MPLC_CPPWRAP} ${MPLC_PROTOCOL})
endfunction()

# ============================================================================
# 3. Define Executables
# ============================================================================
add_mplc_cpp_example(cpp_example            cpp_example.cpp            binary)
add_mplc_cpp_example(cpp_callbacks_example  cpp_callbacks_example.cpp  binary)
add_mplc_cpp_example(ascii_cpp_example      ascii_cpp_example.cpp      ascii)

# ============================================================================
# 4. Set Output Directory
# ============================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ============================================================================
# 5. Copy DLLs to Output Directory (dynamic builds only)
# ============================================================================
if(WIN32 AND NOT MPLC_EXAMPLES_STATIC)
    foreach(EXE_NAME cpp_example cpp_callbacks_example ascii_cpp_example)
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
