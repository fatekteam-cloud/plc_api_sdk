cmake_minimum_required(VERSION 3.16)
project(Communication_API VERSION 1.2.0 LANGUAGES C CXX)

# ==================== Protocol Selection ====================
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
set(PRODUCT_VERSION_MINOR 2)
set(PRODUCT_VERSION_PATCH 0)
set(PRODUCT_VERSION_BUILD 0)
set(PRODUCT_VERSION_STRING "${PRODUCT_VERSION_MAJOR}.${PRODUCT_VERSION_MINOR}.${PRODUCT_VERSION_PATCH}.${PRODUCT_VERSION_BUILD}")

# ==================== Configure Version Resources ====================
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/client_lib_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/client_lib_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/ascii_protocol_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/ascii_protocol_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/packet_maker_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/packet_maker_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/interactive_test_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/interactive_test_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/mplc_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/mplc_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/test_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/test_version.rc @ONLY)

# ==================== Build Options ====================
option(BUILD_TESTS            "Build unit tests"             ON)
option(BUILD_EXAMPLES         "Build example applications"   ON)
option(BUILD_CPP_WRAPPER      "Build C++ wrapper"            ON)
option(BUILD_PYTHON_BINDINGS  "Build Python bindings"        ON)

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

if(BUILD_CPP_WRAPPER)
    add_subdirectory(cpp_wrapper)
endif()

if(BUILD_PYTHON_BINDINGS)
    add_subdirectory(python_bindings)
endif()

# ==================== Tests / Examples / Bindings ====================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_DEBUG_TOOL)
    add_subdirectory(tools/MPlcDebugTool)
endif()

# ==================== Install & CMake Package Config ====================
# Install shared headers
install(DIRECTORY client_lib/include/  DESTINATION include)

if(BUILD_CPP_WRAPPER)
    install(DIRECTORY cpp_wrapper/include/ DESTINATION include)
endif()
if(FATEK_PROTOCOL STREQUAL "BINARY" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    install(DIRECTORY packet_maker/include/ DESTINATION include)
endif()
if(FATEK_PROTOCOL STREQUAL "ASCII" OR FATEK_PROTOCOL STREQUAL "COMBINED")
    install(DIRECTORY ascii_protocol/include/ DESTINATION include)
endif()


# 2. Install Targets and Export them
if(FATEK_PROTOCOL STREQUAL "BINARY")
    target_compile_definitions(client_lib INTERFACE FATEK_BUILD_BINARY=1)
    install(TARGETS client_lib packet_maker EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(client_lib PROPERTIES EXPORT_NAME Client)
    set_target_properties(packet_maker PROPERTIES EXPORT_NAME Binary)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    target_compile_definitions(client_lib INTERFACE FATEK_BUILD_ASCII=1)
    install(TARGETS client_lib ascii_protocol EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(client_lib PROPERTIES EXPORT_NAME Client)
    set_target_properties(ascii_protocol PROPERTIES EXPORT_NAME ASCII)
elseif(FATEK_PROTOCOL STREQUAL "COMBINED")
    target_compile_definitions(client_lib INTERFACE FATEK_BUILD_BINARY=1 FATEK_BUILD_ASCII=1 FATEK_BUILD_COMBINED=1)
    install(TARGETS client_lib packet_maker ascii_protocol EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(client_lib PROPERTIES EXPORT_NAME Client)
    set_target_properties(packet_maker PROPERTIES EXPORT_NAME Binary)
    set_target_properties(ascii_protocol PROPERTIES EXPORT_NAME ASCII)
endif()

if(BUILD_CPP_WRAPPER)
    install(TARGETS cpp_wrapper EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(cpp_wrapper PROPERTIES EXPORT_NAME CppWrapper)
endif()

# 3. Generate and Install CMake Package Configs
# Generate CMake Package Config
include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/MPlcSDKConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/MPlcSDKConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/MPlcSDKConfig.cmake"
    INSTALL_DESTINATION lib/cmake/MPlcSDK
)

install(EXPORT MPlcSDKTargets
    FILE MPlcSDKTargets.cmake
    NAMESPACE MPlcSDK::
    DESTINATION lib/cmake/MPlcSDK
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/MPlcSDKConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/MPlcSDKConfigVersion.cmake"
    DESTINATION lib/cmake/MPlcSDK
)

export(EXPORT MPlcSDKTargets
    FILE "${CMAKE_CURRENT_BINARY_DIR}/lib/cmake/MPlcSDK/MPlcSDKTargets.cmake"
    NAMESPACE MPlcSDK::
)