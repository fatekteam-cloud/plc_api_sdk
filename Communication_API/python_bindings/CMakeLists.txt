# Python Bindings using pybind11
cmake_minimum_required(VERSION 3.16)

project(mplc_bindings VERSION 1.2.0 LANGUAGES CXX)

# Standalone builds must locate the libraries they link against.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(FATEK_PROTOCOL "BINARY" CACHE STRING
        "Which protocol to build: BINARY, ASCII, or COMBINED")
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)
    # client_lib's header hard-errors without one of the FATEK_BUILD_* macros.
    # The root project sets these globally; here we must do it before adding
    # the client_lib subdirectory.
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        add_compile_definitions(FATEK_BUILD_BINARY=1)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        add_compile_definitions(FATEK_BUILD_ASCII=1)
    elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
        add_compile_definitions(FATEK_BUILD_BINARY=1 FATEK_BUILD_ASCII=1 FATEK_BUILD_COMBINED=1)
    endif()
    if(FATEK_PROTOCOL STREQUAL "BINARY" OR FATEK_PROTOCOL STREQUAL "COMBINED")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../packet_maker
                         ${CMAKE_CURRENT_BINARY_DIR}/packet_maker)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
        add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ascii_protocol
                         ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol)
    endif()
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../client_lib
                     ${CMAKE_CURRENT_BINARY_DIR}/client_lib)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_wrapper
                     ${CMAKE_CURRENT_BINARY_DIR}/cpp_wrapper)
endif()

# Find or download pybind11
find_package(pybind11 CONFIG QUIET)
if(NOT pybind11_FOUND)
    message(STATUS "pybind11 not found, downloading...")
    include(FetchContent)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        GIT_TAG v2.12.0
    )
    FetchContent_MakeAvailable(pybind11)
endif()

# Find Python
find_package(Python REQUIRED COMPONENTS Interpreter Development)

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