# C++ Wrapper Library
project(cpp_wrapper VERSION 1.0.11 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

set(SOURCES 
    src/MPlcClient.cpp
)
set(HEADERS 
    include/MPlcClient.hpp
)

add_library(cpp_wrapper STATIC ${SOURCES} ${HEADERS})

target_include_directories(cpp_wrapper PUBLIC include)
target_include_directories(cpp_wrapper PRIVATE src)

target_link_libraries(cpp_wrapper 
    client_lib 
    packet_maker 
    ascii_protocol
    Threads::Threads)

if(WIN32)
    target_link_libraries(cpp_wrapper ws2_32)
endif()

target_include_directories(cpp_wrapper 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include
)