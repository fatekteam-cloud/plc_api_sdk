cmake_minimum_required(VERSION 3.16)
project(PythonExamples LANGUAGES C)

# ============================================================================
# 1. Setup SDK Paths (Source Tree vs Installed SDK)
# ============================================================================
if(CMAKE_SOURCE_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/client_lib/include/plc_client.h")
    # Building from source
    message(STATUS "Bundling Python examples from source tree")
    set(MPLC_BIN_DIR "${CMAKE_BINARY_DIR}/bin")
    set(MPLC_PYTHON_DIR "${CMAKE_BINARY_DIR}/python")
else()
    # Installed SDK (find_package handles the path resolution)
    message(STATUS "Using installed SDK via find_package")
    find_package(MPlcSDK REQUIRED)
    
    # Derive the SDK paths from the package config
    # MPlcSDKConfig.cmake sets MPlcSDK_INCLUDE_DIR, but for python we need bin/lib
    # We assume the standard FATEK\PLC_SDK\{Binary|ASCII} layout
    if(DEFINED MPlcSDK_DIR)
        get_filename_component(MPLC_SDK_ROOT "${MPlcSDK_DIR}/../../../" ABSOLUTE)
    elseif(DEFINED CMAKE_PREFIX_PATH)
        set(MPLC_SDK_ROOT "${CMAKE_PREFIX_PATH}")
    else()
        message(FATAL_ERROR "Could not resolve MPlcSDK root path.")
    endif()
    
    set(MPLC_BIN_DIR "${MPLC_SDK_ROOT}/bin")
    set(MPLC_PYTHON_DIR "${MPLC_SDK_ROOT}/library_bindings/python")
endif()

set(EXAMPLE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/python_example.py")
set(EXAMPLE_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

file(MAKE_DIRECTORY "${EXAMPLE_BIN_DIR}")

# Copy the example script
configure_file("${EXAMPLE_SRC}" "${EXAMPLE_BIN_DIR}/python_example.py" COPYONLY)

# Helper: copy a file if it exists
function(copy_if_present SRC DST)
    if(EXISTS "${SRC}")
        configure_file("${SRC}" "${DST}" COPYONLY)
        message(STATUS "Bundled: ${SRC}")
    endif()
endfunction()

# ============================================================================
# 2. Bundle the Python module and required DLLs
# ============================================================================
# Python module (mplc.pyd)
copy_if_present("${MPLC_PYTHON_DIR}/mplc.pyd" "${EXAMPLE_BIN_DIR}/mplc.pyd")

# Native DLLs (Windows)
if(WIN32)
    copy_if_present("${MPLC_BIN_DIR}/client_lib.dll"  "${EXAMPLE_BIN_DIR}/client_lib.dll")
    copy_if_present("${MPLC_BIN_DIR}/packet_maker.dll"  "${EXAMPLE_BIN_DIR}/packet_maker.dll")
    copy_if_present("${MPLC_BIN_DIR}/ascii_protocol.dll" "${EXAMPLE_BIN_DIR}/ascii_protocol.dll")
endif()

# Native SO/DYLIB (Linux/macOS)
if(UNIX)
    set(CLIENT_SO "${MPLC_BIN_DIR}/libclient_lib.so")
    set(PACKET_SO "${MPLC_BIN_DIR}/libpacket_maker.so")
    set(ASCII_SO  "${MPLC_BIN_DIR}/libascii_protocol.so")
    if(APPLE)
        set(CLIENT_SO "${MPLC_BIN_DIR}/libclient_lib.dylib")
        set(PACKET_SO "${MPLC_BIN_DIR}/libpacket_maker.dylib")
        set(ASCII_SO  "${MPLC_BIN_DIR}/libascii_protocol.dylib")
    endif()
    copy_if_present("${CLIENT_SO}" "${EXAMPLE_BIN_DIR}/")
    copy_if_present("${PACKET_SO}" "${EXAMPLE_BIN_DIR}/")
    copy_if_present("${ASCII_SO}"  "${EXAMPLE_BIN_DIR}/")
endif()

message(STATUS "Python example bundle ready at: ${EXAMPLE_BIN_DIR}")