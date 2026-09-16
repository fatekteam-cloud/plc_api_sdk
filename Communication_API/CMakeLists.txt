cmake_minimum_required(VERSION 3.16)
project(Communication_API VERSION 1.0.11 LANGUAGES C CXX)

# ==================== Version Information ====================
set(PRODUCT_VERSION_MAJOR 1)
set(PRODUCT_VERSION_MINOR 0)
set(PRODUCT_VERSION_PATCH 11)
set(PRODUCT_VERSION_BUILD 0)
set(PRODUCT_VERSION_STRING "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")

# ==================== Configure Version Resources ====================
# Configure each version resource separately
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/client_lib_version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/client_lib_version.rc
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/packet_maker_version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/packet_maker_version.rc
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/interactive_test_version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/interactive_test_version.rc
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/mplc_version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/mplc_version.rc
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/test_version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/test_version.rc
    @ONLY
)

# ==================== Build Options ====================
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_EXAMPLES "Build example applications" ON)
option(BUILD_CPP_WRAPPER "Build C++ wrapper" ON)
option(BUILD_PYTHON_BINDINGS "Build Python bindings" ON)
option(BUILD_CSHARP_BINDINGS "Build C# bindings" OFF)
option(BUILD_DEBUG_TOOL "Build GUI Debug Tool" OFF)
option(BUILD_ASCII_PROTOCOL "Build ASCII protocol support (FBs Series)" ON)

# ==================== Global Settings ====================
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Set runtime output directory for ALL executables and DLLs to same folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/lib)

# ==================== Version Resource for Windows ====================
if(WIN32)
    set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /I${CMAKE_CURRENT_SOURCE_DIR}/resources")
endif()

# ==================== Include Directories ====================
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/packet_maker/include
    ${CMAKE_CURRENT_SOURCE_DIR}/client_lib/include
)

# ==================== ASCII Protocol Library ====================
if(BUILD_ASCII_PROTOCOL)
    add_subdirectory(ascii_protocol)
endif()

# ==================== Subdirectories ====================
add_subdirectory(packet_maker)
add_subdirectory(client_lib)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_CPP_WRAPPER)
    add_subdirectory(cpp_wrapper)
endif()

if(BUILD_PYTHON_BINDINGS)
    add_subdirectory(python_bindings)
endif()

if(BUILD_DEBUG_TOOL)
    add_subdirectory(tools/MPlcDebugTool)
endif()

# ==================== Install ====================
install(DIRECTORY packet_maker/include/ DESTINATION include)
install(DIRECTORY client_lib/include/ DESTINATION include)

# Install ASCII protocol headers if built
if(BUILD_ASCII_PROTOCOL)
    install(DIRECTORY ascii_protocol/include/ DESTINATION include)
endif()