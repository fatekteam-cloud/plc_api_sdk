cmake_minimum_required(VERSION 3.16)
project(MPlcDebugTool VERSION 1.0.11)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Version info
set(PRODUCT_VERSION_MAJOR 1)
set(PRODUCT_VERSION_MINOR 0)
set(PRODUCT_VERSION_PATCH 10)
set(PRODUCT_VERSION_BUILD 0)
set(PRODUCT_VERSION_STRING "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Network Core SerialPort)

# Path to SDK build directory
set(SDK_BUILD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../build")

# Source files
set(SOURCES
    main.cpp
    mainwindow.h
    mainwindow.cpp
)

# Create executable with UI
qt6_add_executable(MPlcDebugTool
    ${SOURCES}
    mainwindow.ui
)

# Add Windows version resource
if(WIN32)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../resources/debug_tool_version.rc.in
        ${CMAKE_CURRENT_BINARY_DIR}/MPlcDebugTool.rc
        @ONLY
    )
    target_sources(MPlcDebugTool PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/MPlcDebugTool.rc)
endif()

set_target_properties(MPlcDebugTool PROPERTIES
    OUTPUT_NAME MPlcDebugTool
    VERSION ${PRODUCT_VERSION_STRING}
)

# Include directories
target_include_directories(MPlcDebugTool PRIVATE
    ${SDK_BUILD_DIR}/../client_lib/include
    ${SDK_BUILD_DIR}/../packet_maker/include
)

# Link libraries - USE PRIVATE KEYWORD consistently
target_link_libraries(MPlcDebugTool
    PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::SerialPort
)

# Platform-specific libraries - USE PRIVATE KEYWORD
if(WIN32)
    target_link_libraries(MPlcDebugTool
        PRIVATE
        ${SDK_BUILD_DIR}/lib/client_lib.lib
        ${SDK_BUILD_DIR}/lib/packet_maker.lib
        ws2_32
    )
else()
    target_link_libraries(MPlcDebugTool
        PRIVATE
        ${SDK_BUILD_DIR}/lib/libclient_lib.a
        ${SDK_BUILD_DIR}/lib/libpacket_maker.a
    )
endif()

# Set output directory
set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(MPlcDebugTool PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR}
)

# Copy DLLs
add_custom_command(TARGET MPlcDebugTool POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${SDK_BUILD_DIR}/bin/client_lib.dll ${OUTPUT_DIR}/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${SDK_BUILD_DIR}/bin/packet_maker.dll ${OUTPUT_DIR}/
    COMMENT "Copying SDK DLLs to ${OUTPUT_DIR}"
)
