# ============================================================================
# C++ Wrapper Library
# ============================================================================

project(cpp_wrapper VERSION 1.2.0 LANGUAGES CXX)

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

target_include_directories(cpp_wrapper PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(cpp_wrapper PRIVATE src)

# Ensure Windows exports symbols properly for the DLL
target_compile_definitions(cpp_wrapper PRIVATE CPP_WRAPPER_BUILDING)
if(WIN32)
    set_target_properties(cpp_wrapper PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# Only add the ASCII include path if ASCII is being built
if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    target_include_directories(cpp_wrapper
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include)
endif()

# Decide which protocol libraries to link based on FATEK_PROTOCOL
if(FATEK_PROTOCOL STREQUAL "BINARY")
    target_link_libraries(cpp_wrapper
        client_lib
        packet_maker
        Threads::Threads)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    target_link_libraries(cpp_wrapper
        client_lib
        ascii_protocol
        Threads::Threads)
elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
    target_link_libraries(cpp_wrapper
        client_lib
        packet_maker
        ascii_protocol
        Threads::Threads)
else()
    message(FATAL_ERROR "Unknown FATEK_PROTOCOL: ${FATEK_PROTOCOL}")
endif()

if(WIN32)
    target_link_libraries(cpp_wrapper ws2_32)
endif()