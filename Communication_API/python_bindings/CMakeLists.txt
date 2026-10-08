# Python Bindings using pybind11
project(mplc_bindings LANGUAGES CXX)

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

# Add version resource for Windows
if(WIN32)
    set(SOURCES mplc_bindings.cpp ${CMAKE_BINARY_DIR}/mplc_version.rc)
else()
    set(SOURCES mplc_bindings.cpp)
endif()

# Create Python module
pybind11_add_module(mplc mplc_bindings.cpp)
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

# Copy the pyd file to python directory
add_custom_command(TARGET mplc POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PYTHON_OUTPUT_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:mplc> ${PYTHON_OUTPUT_DIR}/mplc.pyd
    COMMENT "Copying Python module to python directory"
)

# ----------------------------------------------------------------------------
# Build the list of DLLs to copy dynamically, depending on which protocol
# library exists in this build.
# ----------------------------------------------------------------------------
set(PYTHON_DLLS $<TARGET_FILE:client_lib>)

if(TARGET packet_maker)
    list(APPEND PYTHON_DLLS $<TARGET_FILE:packet_maker>)
endif()

if(TARGET ascii_protocol)
    list(APPEND PYTHON_DLLS $<TARGET_FILE:ascii_protocol>)
endif()

add_custom_command(TARGET mplc POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${PYTHON_DLLS} ${PYTHON_OUTPUT_DIR}/
    COMMENT "Copying DLLs to Python directory"
)