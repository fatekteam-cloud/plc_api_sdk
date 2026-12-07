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

    # The Python binding is installed into its OWN prefix (install_binding/…),
    # not into the SDK tree. Look it up in the candidate locations, newest
    # layout first, so the examples keep working with older SDK drops too.
    set(_mplc_python_candidates "")
    if(DEFINED MPLC_BINDING_INSTALL_PREFIX AND MPLC_BINDING_INSTALL_PREFIX)
        list(APPEND _mplc_python_candidates
            "${MPLC_BINDING_INSTALL_PREFIX}/python")      # same build, separate prefix
    endif()
    list(APPEND _mplc_python_candidates
        "${MPLC_SDK_ROOT}/python"                         # prefix == binding prefix
        "${MPLC_SDK_ROOT}/library_bindings/python"        # legacy layout
    )
    # Sibling binding prefix next to the SDK tree: replace the FIRST path
    # component named "install" (case-insensitive) with "install_binding":
    #   <root>/install/x86/binary  -> <root>/install_binding/x86/binary
    #   <root>/<flavour>           -> <root>/install_binding/<flavour>
    file(TO_CMAKE_PATH "${MPLC_SDK_ROOT}" _mplc_sdk_cmake)
    set(_mplc_bind_root "")
    if(_mplc_sdk_cmake MATCHES "^(.*)/[iI]nstall(/.*)?$")
        set(_mplc_bind_root "${CMAKE_MATCH_1}/install_binding${CMAKE_MATCH_2}")
    else()
        get_filename_component(_mplc_sdk_parent "${_mplc_sdk_cmake}" DIRECTORY)
        get_filename_component(_mplc_sdk_leaf   "${_mplc_sdk_cmake}" NAME)
        set(_mplc_bind_root "${_mplc_sdk_parent}/install_binding/${_mplc_sdk_leaf}")
    endif()
    list(APPEND _mplc_python_candidates "${_mplc_bind_root}/python")

    set(MPLC_PYTHON_DIR "")
    foreach(_cand IN LISTS _mplc_python_candidates)
        if(_cand AND (EXISTS "${_cand}/mplc.pyd" OR EXISTS "${_cand}/mplc.so"))
            set(MPLC_PYTHON_DIR "${_cand}")
            break()
        endif()
    endforeach()
    if(NOT MPLC_PYTHON_DIR)
        # Nothing found yet: fall back to the first candidate and let
        # copy_if_present() report exactly what is missing.
        list(GET _mplc_python_candidates 0 MPLC_PYTHON_DIR)
        message(STATUS "Python binding not found; expected under one of: "
                       "${_mplc_python_candidates}")
    endif()
    message(STATUS "Python binding dir: ${MPLC_PYTHON_DIR}")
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