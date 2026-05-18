cmake_minimum_required(VERSION 3.16)
project(LoopbackTest C)

set(CMAKE_C_STANDARD 11)

if(EXISTS "C:/Program Files/MPlcSDK/include")
    set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK")
else()
    message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
endif()

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

add_executable(loopback_test loopback_test.c)
target_link_libraries(loopback_test client_lib packet_maker)