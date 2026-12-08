# Python Bindings using pybind11
cmake_minimum_required(VERSION 3.16)

# Version: read from sdk_version.ini at the repository root (also shipped as
# <prefix>/src/sdk_version.ini), so a module built standalone from an installed
# SDK tree reports exactly the same version as the root project.
set(_MPLC_VER 1.3.0)
get_filename_component(_mplc_ver_root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
if(EXISTS "${_mplc_ver_root}/sdk_version.ini" AND
   EXISTS "${_mplc_ver_root}/cmake/Version.cmake")
    include("${_mplc_ver_root}/cmake/Version.cmake")
    mplc_read_version("${_mplc_ver_root}" "${FATEK_PROTOCOL}" _MPLC_VER)
endif()

project(mplc_bindings VERSION ${_MPLC_VER} LANGUAGES CXX)

# Standalone builds must locate the libraries they link against.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(FATEK_PROTOCOL "BINARY" CACHE STRING
        "Which protocol to build: BINARY or ASCII")
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)
    # client_lib's header hard-errors without one of the FATEK_BUILD_* macros.
    # The root project sets these globally; here we must do it before adding
    # the client_lib subdirectory.
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_compile_definitions(FATEK_BUILD_BINARY=1)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        add_compile_definitions(FATEK_BUILD_ASCII=1)
    endif()
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker
                         ${CMAKE_CURRENT_BINARY_DIR}/packet_maker)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol
                         ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol)
    endif()
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../client_lib
                     ${CMAKE_CURRENT_BINARY_DIR}/client_lib)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_wrapper
                     ${CMAKE_CURRENT_BINARY_DIR}/cpp_wrapper)
endif()

# ============================================================================
# Python detection
# ============================================================================
# pybind11 has two ways of locating Python:
#   legacy  - its own tools/FindPythonLibsNew.cmake
#   modern  - CMake's own FindPython, when PYBIND11_FINDPYTHON is ON
# With the legacy path pybind11 can resolve a DIFFERENT interpreter than the
# find_package(Python) below, which silently produces a .pyd built against the
# wrong Python version. Forcing the modern path makes both use one interpreter
# and one set of libraries.
set(PYBIND11_FINDPYTHON ON)

# The interpreter must match the target architecture: a .pyd is a DLL and can
# only be imported by a Python process of the same bitness. Selecting the wrong
# one is the most common cause of "DLL load failed" at import time, so report
# it here with an actionable message instead of failing later.
if(NOT DEFINED CMAKE_SIZEOF_VOID_P)
    enable_language(C)
endif()
math(EXPR _mplc_target_bits "${CMAKE_SIZEOF_VOID_P} * 8")
if(_mplc_target_bits EQUAL 64)
    set(_mplc_arch_tag "amd64")
else()
    set(_mplc_arch_tag "win32")
endif()

# Pass -DPython_ROOT_DIR=<path> to pick a specific interpreter, e.g. a 32-bit
# one for an x86 build.
#
# QUIET + explicit handling: FindPython refuses an interpreter whose bitness
# does not match the target, and its generic "Could NOT find Python" message
# hides the real reason. Report the architecture mismatch ourselves.
find_package(Python COMPONENTS Interpreter Development QUIET)
if(NOT Python_FOUND)
    message(FATAL_ERROR
        "Could not find a ${_mplc_target_bits}-bit Python installation.\n"
        "A .pyd can only be imported by a Python of the same bitness, so a "
        "${_mplc_target_bits}-bit build needs a ${_mplc_target_bits}-bit "
        "Python.\n"
        "Fix one of these and re-run CMake:\n"
        "  * install a ${_mplc_target_bits}-bit Python (e.g. "
        "python-3.12.x-${_mplc_arch_tag}.exe) and point at it with "
        "-DPython_ROOT_DIR=<path>\n"
        "  * or build for the architecture that matches your existing "
        "Python\n"
        "  * or disable the bindings with -DBUILD_PYTHON_BINDINGS=OFF")
endif()
if(Python_VERSION VERSION_LESS 3.8)
    message(FATAL_ERROR
        "Python ${Python_VERSION} found at ${Python_EXECUTABLE}, but the "
        "bindings need Python 3.8 or newer.")
endif()
# CMake 4.x no longer sets Python_SIZEOF_VOID_P, so ask the interpreter
# directly. struct.calcsize('P') is the pointer size in bytes.
set(_mplc_python_bits 0)
execute_process(
    COMMAND "${Python_EXECUTABLE}" -c "import struct;print(struct.calcsize('P')*8)"
    OUTPUT_VARIABLE _mplc_python_bits_out
    RESULT_VARIABLE _mplc_python_bits_rc
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
if(_mplc_python_bits_rc EQUAL 0 AND _mplc_python_bits_out MATCHES "^[0-9]+$")
    set(_mplc_python_bits "${_mplc_python_bits_out}")
endif()

if(_mplc_python_bits GREATER 0)
    if(NOT _mplc_python_bits EQUAL _mplc_target_bits)
        message(FATAL_ERROR
            "Python bitness mismatch: ${Python_EXECUTABLE} is "
            "${_mplc_python_bits}-bit but the target compiler is "
            "${_mplc_target_bits}-bit. "
            "A .pyd can only be imported by a Python of the same bitness. "
            "Fix one of these and re-run CMake: "
            "(1) point at a ${_mplc_target_bits}-bit Python with "
            "-DPython_ROOT_DIR=<path>; "
            "(2) or build for the ${_mplc_python_bits}-bit architecture; "
            "(3) or disable the bindings with -DBUILD_PYTHON_BINDINGS=OFF.")
    endif()
    message(STATUS "Python bindings: ${Python_EXECUTABLE} "
                   "(${_mplc_python_bits}-bit, ${Python_VERSION})")
endif()

# Find or download pybind11 (after Python, so the modern path sees it).
find_package(pybind11 CONFIG QUIET)
if(NOT pybind11_FOUND)
    message(STATUS "pybind11 not found, downloading...")
    include(FetchContent)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        # 2.13.x is the first line that supports Python 3.13/3.14.
        GIT_TAG v2.13.6
    )
    FetchContent_MakeAvailable(pybind11)
endif()

# ==================== Version Resource (Windows) ====================
# Generate the .rc here, in this module's own binary dir, so that this
# extension module owns its version resource and can be built standalone.
# (Do NOT reference ${CMAKE_BINARY_DIR} here: that is the TOP-LEVEL build
#  directory and the file would only exist when built from the root project.)
if(WIN32)
    # Fallback: when built standalone, PRODUCT_VERSION_* is not defined by the
    # top-level project, so derive it from this project's own version.
    if(NOT DEFINED PRODUCT_VERSION_MAJOR)
        set(PRODUCT_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
        set(PRODUCT_VERSION_MINOR ${PROJECT_VERSION_MINOR})
        set(PRODUCT_VERSION_PATCH ${PROJECT_VERSION_PATCH})
    endif()
    if(NOT DEFINED PRODUCT_VERSION_BUILD)
        set(PRODUCT_VERSION_BUILD 0)
    endif()
    if(NOT DEFINED PRODUCT_VERSION_STRING)
        set(PRODUCT_VERSION_STRING
            "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")
    endif()

    set(MPLC_BINDINGS_RC ${CMAKE_CURRENT_BINARY_DIR}/mplc_version.rc)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/mplc_version.rc.in
        ${MPLC_BINDINGS_RC}
        @ONLY
    )
    set(SOURCES mplc_bindings.cpp ${MPLC_BINDINGS_RC})
else()
    set(SOURCES mplc_bindings.cpp)
endif()

# Create Python module
pybind11_add_module(mplc ${SOURCES})
target_link_libraries(mplc PRIVATE cpp_wrapper)

# Version reported by `mplc.__version__` at run time: the same number as the
# .pyd's version resource, both derived from sdk_version.ini.
target_compile_definitions(mplc PRIVATE
    MPLC_VERSION_STRING="${PROJECT_VERSION}")

# Set output directory
set_target_properties(mplc PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    PREFIX ""
    SUFFIX ".pyd"
)

# Create python directory and copy DLLs
set(PYTHON_OUTPUT_DIR ${CMAKE_BINARY_DIR}/python)
file(MAKE_DIRECTORY ${PYTHON_OUTPUT_DIR})

# Copy the .pyd and all required DLLs
set(PYTHON_DLLS $<TARGET_FILE:client_lib> $<TARGET_FILE:cpp_wrapper>)

if(TARGET packet_maker)
    list(APPEND PYTHON_DLLS $<TARGET_FILE:packet_maker>)
endif()

if(TARGET ascii_protocol)
    list(APPEND PYTHON_DLLS $<TARGET_FILE:ascii_protocol>)
endif()

add_custom_command(TARGET mplc POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PYTHON_OUTPUT_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:mplc> ${PYTHON_OUTPUT_DIR}/mplc.pyd
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PYTHON_DLLS} ${PYTHON_OUTPUT_DIR}/
    COMMENT "Copying Python module and DLLs to python directory"
)

# ============================================================================
# Install (separate binding prefix)
# ============================================================================
# The Python binding is NOT installed into the SDK tree (<prefix>/bin etc.).
# It goes to <MPLC_BINDING_INSTALL_PREFIX>, which is a prefix of its own:
#   <binding_prefix>/python/            mplc.pyd + the runtime DLLs it loads
#   <binding_prefix>/src/python_bindings/  binding source (optional)
# so the bindings can be deployed and versioned independently of the SDK.
#
# The destination prefix comes from the root project; a standalone configure
# falls back to its own CMAKE_INSTALL_PREFIX.
set(_mplc_py_install_root "${MPLC_BINDING_INSTALL_PREFIX}")
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(NOT DEFINED MPLC_BINDING_INSTALL_PREFIX OR MPLC_BINDING_INSTALL_PREFIX STREQUAL "")
        set(_mplc_py_install_root "${CMAKE_INSTALL_PREFIX}")
    endif()
endif()
option(INSTALL_BINDINGS "Install Python/C# bindings into a separate prefix" ON)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # The root project declares this option; standalone builds need their own.
    option(INSTALL_LIBRARY_SOURCES "Install binding source code with the bindings" ON)
endif()

if(INSTALL_BINDINGS AND _mplc_py_install_root)
    # Runtime DLLs only. cpp_wrapper is a STATIC library (its TARGET_FILE is a
    # .lib) and is already linked into mplc.pyd, so it must not be shipped here.
    set(_mplc_py_runtime_files "$<TARGET_FILE:mplc>")
    foreach(_t client_lib packet_maker ascii_protocol)
        if(TARGET ${_t})
            list(APPEND _mplc_py_runtime_files "$<TARGET_FILE:${_t}>")
        endif()
    endforeach()

    install(CODE "
        set(_dest \"${_mplc_py_install_root}/python\")
        set(_files ${_mplc_py_runtime_files})
        foreach(_f IN LISTS _files)
            if(EXISTS \"\${_f}\")
                message(STATUS \"Installing: \${_f} -> \${_dest}\")
                file(INSTALL DESTINATION \"\${_dest}\" TYPE FILE FILES \"\${_f}\")
            endif()
        endforeach()
    ")

    if(INSTALL_LIBRARY_SOURCES)
        install(CODE "
            set(_dest \"${_mplc_py_install_root}/src/python_bindings\")
            file(INSTALL DESTINATION \"\${_dest}\" TYPE FILE FILES
                \"${CMAKE_CURRENT_SOURCE_DIR}/mplc_bindings.cpp\"
                \"${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt\")
            # The module CMakeLists configures ../resources/mplc_version.rc.in,
            # so ship that template too or the installed source cannot build.
            if(EXISTS \"${CMAKE_CURRENT_SOURCE_DIR}/../resources/mplc_version.rc.in\")
                file(INSTALL DESTINATION \"\${_dest}/../resources\" TYPE FILE FILES
                    \"${CMAKE_CURRENT_SOURCE_DIR}/../resources/mplc_version.rc.in\")
            endif()
        ")
    endif()
endif()
unset(_mplc_py_install_root)
