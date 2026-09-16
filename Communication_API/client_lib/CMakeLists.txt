# Client Communication Library
project(client_lib VERSION 1.0.11 LANGUAGES C)

find_package(Threads REQUIRED)

set(SOURCES 
    src/plc_client.c 
    src/tcp_transport.c
    src/serial_transport.c
)
set(HEADERS 
    include/plc_client.h 
    src/tcp_transport.h
    src/serial_transport.h
)

# Add version resource for Windows
if(WIN32)
    list(APPEND SOURCES ${CMAKE_BINARY_DIR}/client_lib_version.rc)
endif()

# Create both static and shared libraries
add_library(client_lib_static STATIC ${SOURCES} ${HEADERS})
add_library(client_lib SHARED ${SOURCES} ${HEADERS})

target_include_directories(client_lib_static PUBLIC include)
target_include_directories(client_lib PUBLIC include)
target_include_directories(client_lib PRIVATE src)

target_link_libraries(client_lib 
    packet_maker 
    ascii_protocol 
    ${CMAKE_THREAD_LIBS_INIT})

target_link_libraries(client_lib_static 
    packet_maker_static 
    ascii_protocol 
    ${CMAKE_THREAD_LIBS_INIT})

if(WIN32)
    target_link_libraries(client_lib ws2_32)
    target_link_libraries(client_lib_static ws2_32)
    set_target_properties(client_lib PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# Add ASCII protocol include directory
target_include_directories(client_lib 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include
)

target_include_directories(client_lib_static 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol/include
)

# Alias
add_library(client_lib::client_lib ALIAS client_lib)