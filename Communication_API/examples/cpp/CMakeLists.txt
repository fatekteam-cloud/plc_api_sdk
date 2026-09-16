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
    set(MPLC_LIBS cpp_wrapper client_lib packet_maker)
    message(STATUS "Building C++ examples from source")
else()
    # Installed SDK
    if(EXISTS "C:/Program Files/MPlcSDK_V1.0.11/include")
        set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK_V1.0.11")
    elseif(EXISTS "$ENV{MPLC_SDK_ROOT}/include")
        set(MPLC_SDK_DIR "$ENV{MPLC_SDK_ROOT}")
    else()
        message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
    endif()
    set(MPLC_INCLUDE_DIR "${MPLC_SDK_DIR}/include")
    set(MPLC_LIB_DIR "${MPLC_SDK_DIR}/lib")
    set(MPLC_LIBS cpp_wrapper client_lib packet_maker)
    message(STATUS "Using installed SDK at: ${MPLC_SDK_DIR}")
endif()

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

# ========================================
# C++ Examples
# ========================================

add_executable(cpp_example cpp_example.cpp)
target_link_libraries(cpp_example cpp_wrapper client_lib packet_maker)

add_executable(cpp_callbacks_example cpp_callbacks_example.cpp)
target_link_libraries(cpp_callbacks_example cpp_wrapper client_lib packet_maker)

# ASCII protocol C++ example (NEW)
add_executable(ascii_cpp_example ascii_cpp_example.cpp)
target_link_libraries(ascii_cpp_example cpp_wrapper client_lib packet_maker ascii_protocol)

# ========================================
# Optional: Set output directory
# ========================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")