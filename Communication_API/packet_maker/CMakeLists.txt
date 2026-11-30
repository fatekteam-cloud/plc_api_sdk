# Packet Maker Library
project(packet_maker VERSION 1.0.11 LANGUAGES C)

set(SOURCES 
    src/fatek_protocol.c 
    src/fatek_crc.c
    src/address_parser.c
)
set(HEADERS 
    include/fatek_protocol.h 
    include/address_parser.h
    src/fatek_crc.h
)

# Add version resource for Windows
if(WIN32)
    list(APPEND SOURCES ${CMAKE_BINARY_DIR}/packet_maker_version.rc)
endif()

# Create both static and shared libraries
add_library(packet_maker_static STATIC ${SOURCES} ${HEADERS})
add_library(packet_maker SHARED ${SOURCES} ${HEADERS})

target_include_directories(packet_maker_static PUBLIC include)
target_include_directories(packet_maker PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_include_directories(packet_maker_static PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Alias for easy linking
add_library(packet_maker::packet_maker ALIAS packet_maker)

if(WIN32)
    set_target_properties(packet_maker PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()