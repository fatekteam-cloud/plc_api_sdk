cmake_minimum_required(VERSION 3.16)
project(MPlc_CPP_Examples CXX)

set(CMAKE_CXX_STANDARD 17)

# ============================================================================
# 1. Setup SDK Paths (Source Tree vs Installed SDK)
# ============================================================================
if(TARGET client_lib)
    message(STATUS "Building C++ examples from source tree - using local targets")
    add_library(MPlcSDK::Client ALIAS client_lib)
    add_library(MPlcSDK::CppWrapper ALIAS cpp_wrapper)
    if(TARGET packet_maker)
        add_library(MPlcSDK::Binary ALIAS packet_maker)
    endif()
    if(TARGET ascii_protocol)
        add_library(MPlcSDK::ASCII ALIAS ascii_protocol)
    endif()
    set(MPLC_INCLUDE_DIRS
        ${CMAKE_SOURCE_DIR}/client_lib/include
        ${CMAKE_SOURCE_DIR}/packet_maker/include
        ${CMAKE_SOURCE_DIR}/ascii_protocol/include
        ${CMAKE_SOURCE_DIR}/cpp_wrapper/include
    )
else()
    message(STATUS "Using installed SDK via find_package")
    find_package(MPlcSDK REQUIRED)
    set(MPLC_INCLUDE_DIRS ${MPlcSDK_INCLUDE_DIRS})
endif()

include_directories(${MPLC_INCLUDE_DIRS})

# ============================================================================
# 2. Helper: add a C++ example
# ============================================================================
function(add_mplc_cpp_example EXAMPLE_NAME SOURCE_FILE PROTOCOL)
    # 1. Check if the protocol target exists BEFORE creating the executable
    if(PROTOCOL STREQUAL "binary")
        if(NOT TARGET MPlcSDK::Binary)
            message(STATUS "Skipping ${EXAMPLE_NAME} (Binary protocol not found)")
            return()
        endif()
    elseif(PROTOCOL STREQUAL "ascii")
        if(NOT TARGET MPlcSDK::ASCII)
            message(STATUS "Skipping ${EXAMPLE_NAME} (ASCII protocol not found)")
            return()
        endif()
    endif()

    # 2. Create the executable
    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    
    # 3. Link everything
    target_link_libraries(${EXAMPLE_NAME} MPlcSDK::Client MPlcSDK::CppWrapper)
    
    if(PROTOCOL STREQUAL "binary")
        target_link_libraries(${EXAMPLE_NAME} MPlcSDK::Binary)
    elseif(PROTOCOL STREQUAL "ascii")
        target_link_libraries(${EXAMPLE_NAME} MPlcSDK::ASCII)
    endif()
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