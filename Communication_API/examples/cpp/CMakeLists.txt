cmake_minimum_required(VERSION 3.16)
project(MPlc_CPP_Examples CXX)

set(CMAKE_CXX_STANDARD 17)

# ========================================
# Detect SDK installation path
# ========================================
if(CMAKE_SOURCE_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/client_lib/include/plc_client.h")
    # Building from source
    set(MPLC_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/client_lib/include;${CMAKE_SOURCE_DIR}/packet_maker/include;${CMAKE_SOURCE_DIR}/cpp_wrapper/include")
    set(MPLC_LIB_DIR "${CMAKE_BINARY_DIR}/lib")
    message(STATUS "Building C++ examples from source")
else()
    # Installed SDK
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
# Helper: add a C++ example that links cpp_wrapper + client_lib + one protocol lib.
# ========================================
function(add_mplc_cpp_example EXAMPLE_NAME SOURCE_FILE PROTOCOL)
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
        message(FATAL_ERROR "add_mplc_cpp_example: PROTOCOL must be 'binary' or 'ascii', got '${PROTOCOL}'")
    endif()

    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    target_link_libraries(${EXAMPLE_NAME} cpp_wrapper client_lib ${_proto_lib})
endfunction()

# ========================================
# C++ Examples
# ========================================
add_mplc_cpp_example(cpp_example            cpp_example.cpp            binary)
add_mplc_cpp_example(cpp_callbacks_example  cpp_callbacks_example.cpp  binary)
add_mplc_cpp_example(ascii_cpp_example      ascii_cpp_example.cpp      ascii)

# ========================================
# Set output directory
# ========================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")