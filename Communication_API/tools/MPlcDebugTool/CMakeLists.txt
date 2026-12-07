cmake_minimum_required(VERSION 3.16)
project(MPlcDebugTool VERSION 1.2.0)

if (MSVC)
    add_compile_options(/utf-8)
endif()



set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(PRODUCT_VERSION_MAJOR 1)
set(PRODUCT_VERSION_MINOR 2)
set(PRODUCT_VERSION_PATCH 0)
set(PRODUCT_VERSION_BUILD 0)
set(PRODUCT_VERSION_STRING
    "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")

set(QT_PATH_PREFIX "C:/Qt/Qt5.15.17/5.15.17/msvc2019")#QT_5.15.2_OUT_nonD3D")#QT_5.15_2_OUT_X86_FULL")#QT_5.15_OUT")#F:/Github/QtStatic/QT_5.15.1_OUT")

set(Qt5_DIR "${QT_PATH_PREFIX}/lib/cmake/Qt5")

# Find Qt6
find_package(Qt5 REQUIRED COMPONENTS Widgets Network Core SerialPort)

set(SDK_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../client_lib/include")

if(NOT EXISTS "${SDK_INCLUDE_DIR}/plc_client.h")
    message(FATAL_ERROR
        "plc_client.h not found at: ${SDK_INCLUDE_DIR}\n"
        "The debug tool needs the SDK source tree available at build time.")
endif()

# ============================================================
# Sources
# ============================================================
set(SOURCES
    main.cpp
    mainwindow.h
    mainwindow.cpp
    sdkloader.h
    sdkloader.cpp
)

add_executable(MPlcDebugTool
    ${SOURCES}
    mainwindow.ui
)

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

target_include_directories(MPlcDebugTool PRIVATE
    ${SDK_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../packet_maker/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../ascii_protocol/include
)

# The debug tool is protocol-agnostic at runtime — it discovers which
# protocol DLL is present and calls it through function pointers. plc_client.h
# still requires one FATEK_BUILD_* macro to be defined, so pick BINARY. Either
# choice yields the same struct layouts (no protocol field), which is what
# matters for the pointers it passes across the DLL boundary.
target_compile_definitions(MPlcDebugTool PRIVATE
    FATEK_BUILD_BINARY=1
)
# ============================================================
# Link ONLY Qt. No SDK libs.
# ============================================================
target_link_libraries(MPlcDebugTool
    PRIVATE
    Qt5::Core
    Qt5::Widgets
    Qt5::Network
    Qt5::SerialPort
)

if(WIN32)
    target_link_libraries(MPlcDebugTool PRIVATE ws2_32)
endif()

set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(MPlcDebugTool PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIR}
)
