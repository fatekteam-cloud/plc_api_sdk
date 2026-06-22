cmake_minimum_required(VERSION 3.16)
project(MPlc_CPP_Examples CXX)

set(CMAKE_CXX_STANDARD 17)

# ========================================
# Detect SDK installation path
# ========================================
if(EXISTS "C:/Program Files/MPlcSDK_V1.0.4/include")
    set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK_V1.0.4")
elseif(EXISTS "C:/Program Files/MPlcSDK/include")
    set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK")
elseif(EXISTS "$ENV{MPLC_SDK_ROOT}/include")
    set(MPLC_SDK_DIR "$ENV{MPLC_SDK_ROOT}")
else()
    message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
endif()

message(STATUS "Using M-PLC SDK at: ${MPLC_SDK_DIR}")

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

# ========================================
# C++ Examples
# ========================================

add_executable(cpp_example cpp_example.cpp)
target_link_libraries(cpp_example cpp_wrapper client_lib packet_maker)

add_executable(cpp_callbacks_example cpp_callbacks_example.cpp)
target_link_libraries(cpp_callbacks_example cpp_wrapper client_lib packet_maker)

# ========================================
# Optional: Set output directory
# ========================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")