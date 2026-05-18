cmake_minimum_required(VERSION 3.16)
project(CppCallbacksExample CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(EXISTS "C:/Program Files/MPlcSDK/include")
    set(MPLC_SDK_DIR "C:/Program Files/MPlcSDK")
else()
    message(FATAL_ERROR "M-PLC SDK not found! Please install SDK first.")
endif()

include_directories(${MPLC_SDK_DIR}/include)
link_directories(${MPLC_SDK_DIR}/lib)

add_executable(cpp_callbacks_example cpp_callbacks_example.cpp)
target_link_libraries(cpp_callbacks_example cpp_wrapper client_lib packet_maker)