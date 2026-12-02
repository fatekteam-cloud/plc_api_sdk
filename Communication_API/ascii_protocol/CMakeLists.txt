cmake_minimum_required(VERSION 3.16)

project(ascii_protocol VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Source files
set(SOURCES
    src/fatek_lrc.c
    src/fatek_ascii_address_parser.c
    src/fatek_ascii_protocol.c
)

# Header files
set(HEADERS
    include/fatek_lrc.h
    include/fatek_ascii_address_parser.h
    include/fatek_ascii_protocol.h
)

# Add version resource for Windows
if(WIN32)
    list(APPEND SOURCES ${CMAKE_BINARY_DIR}/ascii_protocol_version.rc)
endif()

# Create both static and shared libraries
add_library(ascii_protocol_static STATIC ${SOURCES} ${HEADERS})
add_library(ascii_protocol SHARED ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(ascii_protocol_static 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_include_directories(ascii_protocol 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Compile definitions
target_compile_definitions(ascii_protocol
    PRIVATE
        FATEK_ASCII_PROTOCOL_BUILD
)

target_compile_definitions(ascii_protocol_static
    PRIVATE
        FATEK_ASCII_PROTOCOL_BUILD
)

# Windows specific
if(WIN32)
    set_target_properties(ascii_protocol PROPERTIES 
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

# Alias
add_library(ascii_protocol::ascii_protocol ALIAS ascii_protocol)

# Install
install(TARGETS ascii_protocol ascii_protocol_static
    EXPORT ascii_protocolTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${HEADERS}
    DESTINATION include
)

# Export targets
install(EXPORT ascii_protocolTargets
    DESTINATION lib/cmake/ascii_protocol
    FILE ascii_protocolConfig.cmake
    NAMESPACE ascii_protocol::
)