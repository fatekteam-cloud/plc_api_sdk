cmake_minimum_required(VERSION 3.16)
project(PythonExamples LANGUAGES C)

set(EXAMPLE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/python_example.py")
set(EXAMPLE_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

set(MPLC_PYD         "${CMAKE_BINARY_DIR}/python/mplc.pyd")
set(MPLC_CLIENT_DLL  "${CMAKE_BINARY_DIR}/bin/client_lib.dll")
set(MPLC_PACKET_DLL  "${CMAKE_BINARY_DIR}/bin/packet_maker.dll")
set(MPLC_ASCII_DLL   "${CMAKE_BINARY_DIR}/bin/ascii_protocol.dll")

file(MAKE_DIRECTORY "${EXAMPLE_BIN_DIR}")

# copy the example script — it's a source file, always present.
configure_file("${EXAMPLE_SRC}" "${EXAMPLE_BIN_DIR}/python_example.py" COPYONLY)

# copy a file if it exists; silent if not.
function(copy_if_present SRC DST)
    if(EXISTS "${SRC}")
        configure_file("${SRC}" "${DST}" COPYONLY)
        message(STATUS "Bundled: ${SRC}")
    endif()
endfunction()

# Python module
copy_if_present("${MPLC_PYD}" "${EXAMPLE_BIN_DIR}/mplc.pyd")

# Native DLLs (Windows)
if(WIN32)
    copy_if_present("${MPLC_CLIENT_DLL}"  "${EXAMPLE_BIN_DIR}/client_lib.dll")
    copy_if_present("${MPLC_PACKET_DLL}"  "${EXAMPLE_BIN_DIR}/packet_maker.dll")
    copy_if_present("${MPLC_ASCII_DLL}"   "${EXAMPLE_BIN_DIR}/ascii_protocol.dll")
endif()

# Native SO/DYLIB (Linux/macOS)
if(UNIX)
    set(MPLC_CLIENT_SO "${CMAKE_BINARY_DIR}/bin/libclient_lib.so")
    set(MPLC_PACKET_SO "${CMAKE_BINARY_DIR}/bin/libpacket_maker.so")
    set(MPLC_ASCII_SO  "${CMAKE_BINARY_DIR}/bin/libascii_protocol.so")
    if(APPLE)
        set(MPLC_CLIENT_SO "${CMAKE_BINARY_DIR}/bin/libclient_lib.dylib")
        set(MPLC_PACKET_SO "${CMAKE_BINARY_DIR}/bin/libpacket_maker.dylib")
        set(MPLC_ASCII_SO  "${CMAKE_BINARY_DIR}/bin/libascii_protocol.dylib")
    endif()
    copy_if_present("${MPLC_CLIENT_SO}" "${EXAMPLE_BIN_DIR}/")
    copy_if_present("${MPLC_PACKET_SO}" "${EXAMPLE_BIN_DIR}/")
    copy_if_present("${MPLC_ASCII_SO}"  "${EXAMPLE_BIN_DIR}/")
endif()

message(STATUS "Python example bundle ready at: ${EXAMPLE_BIN_DIR}")