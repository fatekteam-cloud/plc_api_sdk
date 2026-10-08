cmake_minimum_required(VERSION 3.16)
project(Communication_API VERSION 1.1.0 LANGUAGES C CXX)

# ==================== Protocol Selection ====================
#
# FATEK_PROTOCOL selects which protocol this build produces:
#   BINARY   — M-Series binary protocol with CRC16  (produces packet_maker.dll)
#   ASCII    — FBs-Series ASCII protocol with LRC   (produces ascii_protocol.dll)
#   COMBINED — both protocols, runtime selection    (internal QA only)
#
# Two packaged installers are built from the same source tree:
#   MPlcSDK_Binary_Setup_V1.1.0.exe   → FATEK_PROTOCOL=BINARY
#   MPlcSDK_ASCII_Setup_V1.1.0.exe    → FATEK_PROTOCOL=ASCII
#

set(FATEK_PROTOCOL "BINARY" CACHE STRING
    "Which protocol to build: BINARY, ASCII, or COMBINED")
set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII COMBINED)

string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)

if(FATEK_PROTOCOL STREQUAL "BINARY")
    add_compile_definitions(FATEK_BUILD_BINARY=1)
    set(FATEK_BUILD_NAME "Binary (M Series)")
    set(FATEK_INSTALL_DIR_NAME "MPlcSDK_Binary")
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    add_compile_definitions(FATEK_BUILD_ASCII=1)
    set(FATEK_BUILD_NAME "ASCII (FBs Series)")
    set(FATEK_INSTALL_DIR_NAME "MPlcSDK_ASCII")
elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
    add_compile_definitions(FATEK_BUILD_BINARY=1)
    add_compile_definitions(FATEK_BUILD_ASCII=1)
    add_compile_definitions(FATEK_BUILD_COMBINED=1)
    set(FATEK_BUILD_NAME "Binary + ASCII (Combined)")
    set(FATEK_INSTALL_DIR_NAME "MPlcSDK_Combined")
else()
    message(FATAL_ERROR
        "FATEK_PROTOCOL must be one of: BINARY, ASCII, COMBINED. "
        "Got: '${FATEK_PROTOCOL}'")
endif()

message(STATUS "=========================================================")
message(STATUS " FATEK Protocol Build: ${FATEK_BUILD_NAME}")
message(STATUS " Install directory:    ${FATEK_INSTALL_DIR_NAME}_V${PROJECT_VERSION}")
message(STATUS "=========================================================")

# ==================== Version Information ====================
set(PRODUCT_VERSION_MAJOR 1)
set(PRODUCT_VERSION_MINOR 1)
set(PRODUCT_VERSION_PATCH 0)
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
option(BUILD_TESTS            "Build unit tests"             ON)
option(BUILD_EXAMPLES         "Build example applications"   ON)
option(BUILD_CPP_WRAPPER      "Build C++ wrapper"            ON)
option(BUILD_PYTHON_BINDINGS  "Build Python bindings"        ON)
option(BUILD_CSHARP_BINDINGS  "Build C# bindings"            OFF)
option(BUILD_DEBUG_TOOL       "Build GUI Debug Tool"         OFF)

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

# ==================== Protocol Libraries ====================
# Only the protocol(s) selected by FATEK_PROTOCOL get built and linked.

if(FATEK_PROTOCOL STREQUAL "BINARY" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    add_subdirectory(packet_maker)
    message(STATUS "packet_maker (Binary protocol) will be built")
endif()

if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    add_subdirectory(ascii_protocol)
    message(STATUS "ascii_protocol (ASCII protocol) will be built")
endif()

# ==================== Client Library ====================
add_subdirectory(client_lib)

# ==================== Tests / Examples / Bindings ====================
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
if(FATEK_PROTOCOL STREQUAL "BINARY" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    install(DIRECTORY packet_maker/include/ DESTINATION include)
endif()

if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    install(DIRECTORY ascii_protocol/include/ DESTINATION include)
endif()

install(DIRECTORY client_lib/include/  DESTINATION include)
install(DIRECTORY cpp_wrapper/include/ DESTINATION include)