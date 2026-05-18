cmake_minimum_required(VERSION 3.16)
project(BasicRead C)

set(CMAKE_C_STANDARD 11)

if(EXISTS "C:/Program Files/MPlcSDK/include")
    set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK")
else()
    message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
endif()

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

add_executable(basic_read basic_read.c)
target_link_libraries(basic_read client_lib packet_maker)