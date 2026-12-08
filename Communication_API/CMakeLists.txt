cmake_minimum_required(VERSION 3.16)

# ==================== Protocol Selection ====================
# Declared before project() so the version below can be resolved for the
# protocol that is actually being built.
set(FATEK_PROTOCOL "BINARY" CACHE STRING
    "Which protocol to build: BINARY or ASCII")
set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII)

string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)

if(FATEK_PROTOCOL STREQUAL "BINARY")
    set(FATEK_BUILD_NAME "Binary (M Series)")
    set(FATEK_INSTALL_DIR_NAME "MPlcSDK_Binary")
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    set(FATEK_BUILD_NAME "ASCII (FBs Series)")
    set(FATEK_INSTALL_DIR_NAME "MPlcSDK_ASCII")
else()
    message(FATAL_ERROR
        "FATEK_PROTOCOL must be one of: BINARY, ASCII. "
        "Got: '${FATEK_PROTOCOL}'")
endif()

# ==================== Version Information ====================
# sdk_version.ini at the repository root is the single source of truth for the
# released version - Binary and ASCII are versioned independently because they
# ship as separate products. cmake/Version.cmake turns the ini into
# PRODUCT_VERSION_* (consumed by the .rc templates and the package config), so
# the CMake build, the NSIS installers and the HTML manuals all report the same
# numbers without a second place to edit.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Version.cmake)
mplc_set_product_version("${CMAKE_CURRENT_SOURCE_DIR}" "${FATEK_PROTOCOL}")

project(Communication_API VERSION ${MPLC_VERSION} LANGUAGES C CXX)

if(FATEK_PROTOCOL STREQUAL "BINARY")
    add_compile_definitions(FATEK_BUILD_BINARY=1)
else()
    add_compile_definitions(FATEK_BUILD_ASCII=1)
endif()

message(STATUS "=========================================================")
message(STATUS " FATEK Protocol Build: ${FATEK_BUILD_NAME}")
message(STATUS " Install directory:    ${FATEK_INSTALL_DIR_NAME}_V${PROJECT_VERSION}")
message(STATUS "=========================================================")

# ==================== Configure Version Resources ====================
# Library/extension modules generate their own .rc in their own binary dir
# (client_lib, ascii_protocol, packet_maker, python_bindings), so that each
# module owns its version resource and can be configured standalone.
# Only the ones consumed by the root project's tests/tools are generated here.
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/interactive_test_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/interactive_test_version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/resources/test_version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/test_version.rc @ONLY)

# ==================== Build Options ====================
option(BUILD_TESTS            "Build unit tests"             ON)
option(BUILD_EXAMPLES         "Build example applications"   ON)
option(BUILD_CPP_WRAPPER      "Build C++ wrapper"            ON)
option(BUILD_PYTHON_BINDINGS  "Build Python bindings"        ON)
option(BUILD_CSHARP_BINDINGS  "Build C# bindings (needs .NET SDK)" ON)
# Declared here (not next to the install rules) so that subdirectories added
# below can already see it. The install(DIRECTORY ...) block further down reads
# the same cache entry.
option(INSTALL_LIBRARY_SOURCES "Install library source code with the SDK" ON)
# Language bindings (Python / C#) are NOT installed into the SDK tree. They get
# their own install prefix (see MPLC_BINDING_INSTALL_PREFIX below) so that
# consumers can deploy/version them independently of the native SDK.
option(INSTALL_BINDINGS "Install Python/C# bindings into a separate prefix" ON)

# ==================== Binding Install Prefix ====================
# Separate install root for the Python and C# bindings, deliberately kept out
# of CMAKE_INSTALL_PREFIX so that installing the SDK never mixes bindings into
# bin/ or src/.
#
# The value is a plain (non-cache) variable derived from CMAKE_INSTALL_PREFIX,
# so it always follows a changed install prefix. Only an explicit override is
# cached:
#   -DMPLC_BINDING_INSTALL_PREFIX_OVERRIDE=D:/sdk_bindings
#
# Default derivation: the last path component named "install" is renamed to
# "install_binding", e.g.
#   <...>/install/x86/binary  ->  <...>/install_binding/x86/binary
# When no such component exists the prefix goes next to the install tree:
#   <parent>/install_binding/<leaf>
set(MPLC_BINDING_INSTALL_PREFIX_OVERRIDE "" CACHE PATH
    "Explicit install prefix for the Python/C# bindings (empty = derive from CMAKE_INSTALL_PREFIX)")

if(MPLC_BINDING_INSTALL_PREFIX_OVERRIDE)
    set(MPLC_BINDING_INSTALL_PREFIX "${MPLC_BINDING_INSTALL_PREFIX_OVERRIDE}")
else()
    file(TO_CMAKE_PATH "${CMAKE_INSTALL_PREFIX}" _mplc_prefix_cmake)
    if(_mplc_prefix_cmake MATCHES "^(.*)/[iI]nstall(/.*)?$")
        set(MPLC_BINDING_INSTALL_PREFIX "${CMAKE_MATCH_1}/install_binding${CMAKE_MATCH_2}")
    else()
        get_filename_component(_mplc_prefix_parent "${_mplc_prefix_cmake}" DIRECTORY)
        get_filename_component(_mplc_prefix_leaf   "${_mplc_prefix_cmake}" NAME)
        set(MPLC_BINDING_INSTALL_PREFIX
            "${_mplc_prefix_parent}/install_binding/${_mplc_prefix_leaf}")
    endif()
    unset(_mplc_prefix_cmake)
    unset(_mplc_prefix_parent)
    unset(_mplc_prefix_leaf)
endif()

if(INSTALL_BINDINGS)
    message(STATUS " Binding install dir:  ${MPLC_BINDING_INSTALL_PREFIX}")
endif()

# ==================== Global Settings ====================
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Source files are UTF-8 without BOM. On a Traditional Chinese (CP950) Windows,
# MSVC otherwise decodes them as the ANSI code page and emits
#   warning C4819: The file contains a character that cannot be represented
#   in the current code page (950)
# for every non-ASCII character (em dash, box drawing, check marks in comments
# and log strings). /utf-8 tells MSVC both the source and execution charset are
# UTF-8, which matches the files and fixes the warning. Verified: no source file
# contains CP950-encoded (Big5) text, so this cannot corrupt existing strings.
if(MSVC)
    add_compile_options(/utf-8)
endif()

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
if(FATEK_PROTOCOL STREQUAL "BINARY")
    add_subdirectory(packet_maker)
    message(STATUS "packet_maker (Binary protocol) will be built")
endif()

if(FATEK_PROTOCOL STREQUAL "ASCII")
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

if(BUILD_CSHARP_BINDINGS)
    # Needs the .NET SDK; csharp_bindings/CMakeLists.txt degrades to a warning
    # (and skips the target) when `dotnet` is not on PATH.
    add_subdirectory(csharp_bindings)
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
# Install shared headers.
# client_lib/include/ holds three headers: the protocol-neutral plc_client.h
# plus one header per protocol. Only the neutral header and the header of the
# protocol actually being built are installed, so a Binary SDK never ships
# plc_client_ascii.h (and vice versa).
install(FILES client_lib/include/plc_client.h DESTINATION include)
if(FATEK_PROTOCOL STREQUAL "BINARY")
    install(FILES client_lib/include/plc_client_binary.h DESTINATION include)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    install(FILES client_lib/include/plc_client_ascii.h DESTINATION include)
endif()

if(BUILD_CPP_WRAPPER)
    install(DIRECTORY cpp_wrapper/include/ DESTINATION include)
endif()
if(FATEK_PROTOCOL STREQUAL "BINARY")
    install(DIRECTORY packet_maker/include/ DESTINATION include)
endif()
if(FATEK_PROTOCOL STREQUAL "ASCII")
    install(DIRECTORY ascii_protocol/include/ DESTINATION include)
endif()

# ==================== Install Library Source Code ====================
# Ship the sources of every library that is actually built, so the SDK can be
# read, debugged and rebuilt by the customer without a separate source drop.
# Layout mirrors the repository, one folder per module:
#   <prefix>/src/client_lib/{include,src,CMakeLists.txt}
#   <prefix>/src/packet_maker/{include,src,CMakeLists.txt}
#   <prefix>/src/ascii_protocol/{include,src,CMakeLists.txt}
#   <prefix>/src/cpp_wrapper/{include,src,CMakeLists.txt}
#   <prefix>/src/resources/*.rc.in
#   <prefix>/src/sdk_version.ini + <prefix>/src/cmake/Version.cmake
# Each module ships its own CMakeLists.txt (plus the shared resources/ .rc.in
# templates it configures), so the installed tree is directly buildable:
#   cmake -S <prefix>/src/client_lib -B build
# Build artefacts and the internal-only version .rc files stay out.
# NOTE: option(INSTALL_LIBRARY_SOURCES) is declared near the top of this file so
# subdirectories (e.g. csharp_bindings) can use it during their own configure.

if(INSTALL_LIBRARY_SOURCES)
    # client_lib is always built. Its sources are listed explicitly rather than
    # installed as a whole directory, because src/ holds BOTH protocol back ends
    # and a Binary SDK must not ship the ASCII implementation (or vice versa).
    install(FILES client_lib/include/plc_client.h
            DESTINATION src/client_lib/include)
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        install(FILES client_lib/include/plc_client_binary.h
                DESTINATION src/client_lib/include)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        install(FILES client_lib/include/plc_client_ascii.h
                DESTINATION src/client_lib/include)
    endif()
    install(FILES
            client_lib/src/plc_client.c
            client_lib/src/plc_client_internal.h
            client_lib/src/tcp_transport.c
            client_lib/src/tcp_transport.h
            client_lib/src/serial_transport.c
            client_lib/src/serial_transport.h
            DESTINATION src/client_lib/src)
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        install(FILES client_lib/src/plc_client_binary.c
                DESTINATION src/client_lib/src)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        install(FILES client_lib/src/plc_client_ascii.c
                DESTINATION src/client_lib/src)
    endif()
    install(FILES client_lib/CMakeLists.txt DESTINATION src/client_lib)

    if(FATEK_PROTOCOL STREQUAL "BINARY")
        install(DIRECTORY packet_maker/include/ DESTINATION src/packet_maker/include)
        install(DIRECTORY packet_maker/src/     DESTINATION src/packet_maker/src
                FILES_MATCHING PATTERN "*.c" PATTERN "*.h")
        install(FILES packet_maker/CMakeLists.txt DESTINATION src/packet_maker)
    endif()

    if(FATEK_PROTOCOL STREQUAL "ASCII")
        install(DIRECTORY ascii_protocol/include/ DESTINATION src/ascii_protocol/include)
        install(DIRECTORY ascii_protocol/src/     DESTINATION src/ascii_protocol/src
                FILES_MATCHING PATTERN "*.c" PATTERN "*.h")
        install(FILES ascii_protocol/CMakeLists.txt DESTINATION src/ascii_protocol)
    endif()

    if(BUILD_CPP_WRAPPER)
        install(DIRECTORY cpp_wrapper/include/ DESTINATION src/cpp_wrapper/include)
        install(DIRECTORY cpp_wrapper/src/     DESTINATION src/cpp_wrapper/src
                FILES_MATCHING PATTERN "*.cpp" PATTERN "*.hpp")
        install(FILES cpp_wrapper/CMakeLists.txt DESTINATION src/cpp_wrapper)
    endif()

    # Version source + reader, so the shipped module CMakeLists can resolve the
    # same version they were built with (see the block at the top of each one).
    install(FILES sdk_version.ini DESTINATION src)
    install(FILES cmake/Version.cmake DESTINATION src/cmake)

    # Shared version-resource templates, referenced by the module CMakeLists as
    # ${CMAKE_CURRENT_SOURCE_DIR}/../resources/<name>_version.rc.in
    # Only the templates this protocol's sources actually configure are shipped,
    # so a Binary SDK never carries the ASCII protocol's .rc.in (and vice versa).
    # Only the templates the shipped module CMakeLists actually configure.
    # client_lib is always present; the protocol module adds its own.
    set(_mplc_rc_templates client_lib_version.rc.in)
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        list(APPEND _mplc_rc_templates packet_maker_version.rc.in)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII")
        list(APPEND _mplc_rc_templates ascii_protocol_version.rc.in)
    endif()
    foreach(_rc IN LISTS _mplc_rc_templates)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/${_rc}")
            install(FILES "resources/${_rc}" DESTINATION src/resources)
        endif()
    endforeach()
    unset(_mplc_rc_templates)
endif()

# 2. Install Targets and Export them
# Both the shared (bin/) and static (library/) flavours are installed, so the
# SDK tree is self-contained and the installer packages can copy it verbatim.
if(FATEK_PROTOCOL STREQUAL "BINARY")
    # Both flavours must hand the protocol macro to consumers; the static one
    # additionally carries PLC_STATIC_BUILD from client_lib/CMakeLists.txt.
    target_compile_definitions(client_lib        INTERFACE FATEK_BUILD_BINARY=1)
    target_compile_definitions(client_lib_static INTERFACE FATEK_BUILD_BINARY=1)
    install(TARGETS client_lib client_lib_static packet_maker packet_maker_static
            EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(client_lib           PROPERTIES EXPORT_NAME Client)
    set_target_properties(client_lib_static    PROPERTIES EXPORT_NAME ClientStatic)
    set_target_properties(packet_maker         PROPERTIES EXPORT_NAME Binary)
    set_target_properties(packet_maker_static  PROPERTIES EXPORT_NAME BinaryStatic)
elseif(FATEK_PROTOCOL STREQUAL "ASCII")
    target_compile_definitions(client_lib        INTERFACE FATEK_BUILD_ASCII=1)
    target_compile_definitions(client_lib_static INTERFACE FATEK_BUILD_ASCII=1)
    install(TARGETS client_lib client_lib_static ascii_protocol ascii_protocol_static
            EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(client_lib             PROPERTIES EXPORT_NAME Client)
    set_target_properties(client_lib_static      PROPERTIES EXPORT_NAME ClientStatic)
    set_target_properties(ascii_protocol         PROPERTIES EXPORT_NAME ASCII)
    set_target_properties(ascii_protocol_static  PROPERTIES EXPORT_NAME ASCIIStatic)
endif()

if(BUILD_CPP_WRAPPER)
    # Two flavours, mirroring client_lib:
    #   cpp_wrapper        -> built against the shared client_lib (default)
    #   cpp_wrapper_static -> built against client_lib_static, for self-contained
    #                         .exe builds. Both are static archives; the difference
    #                         is which client library their objects call into.
    install(TARGETS cpp_wrapper cpp_wrapper_static EXPORT MPlcSDKTargets
            RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION library)
    set_target_properties(cpp_wrapper        PROPERTIES EXPORT_NAME CppWrapper)
    set_target_properties(cpp_wrapper_static PROPERTIES EXPORT_NAME CppWrapperStatic)
endif()

# Python extension import library (mplc.lib). Deliberately NOT part of
# MPlcSDKTargets: exporting it would make every consumer of the package config
# require pybind11. It is shipped as a plain file, as the docs describe.
if(BUILD_PYTHON_BINDINGS AND TARGET mplc)
    # Import library only. mplc is a MODULE target: $<TARGET_LINKER_FILE> would
    # resolve to the .pyd itself, so the .lib is installed by its explicit path.
    # The .pyd is installed by python_bindings into the separate binding prefix,
    # never into the SDK tree.
    install(FILES "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/mplc.lib"
            DESTINATION library OPTIONAL)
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

# ==================== Install Examples / Tools / Docs ====================
# Everything below is what the NSIS installers package. Keeping it in the CMake
# install step (instead of listing files in the .nsi) means the installer only
# has to copy <install prefix> verbatim, and the protocol-specific file sets
# (Binary vs ASCII examples/headers) are selected here, once.
option(INSTALL_EXAMPLES "Install example sources with the SDK" ON)
option(INSTALL_TOOLS    "Install the debug tool and CLI test utility" ON)
option(INSTALL_DOCS     "Install HTML documentation with the SDK" ON)

if(INSTALL_EXAMPLES)
    # Binary and ASCII examples live side by side in examples/. Ship only the
    # set that matches this build's protocol.
    set(_mplc_example_files "")
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        list(APPEND _mplc_example_files
            examples/c/basic_read.c
            examples/c/basic_write.c
            examples/c/batch_operations.c
            examples/c/discrete_operations.c
            examples/c/discrete_write_verify.c
            examples/c/enable_disable_test.c
            examples/c/enable_status.c
            examples/c/full_test.c
            examples/c/loopback_test.c
            examples/c/plc_control.c
            examples/c/random_access.c
            examples/c/register_write_verify.c
            examples/c/test_real_plc.c
            examples/c/test_system_status.c
            examples/cpp/cpp_example.cpp
            examples/cpp/cpp_callbacks_example.cpp)
    endif()
    if(FATEK_PROTOCOL STREQUAL "ASCII")
        list(APPEND _mplc_example_files
            examples/c/ascii_basic_read.c
            examples/c/ascii_basic_write.c
            examples/c/ascii_discrete.c
            examples/c/ascii_loopback.c
            examples/cpp/ascii_cpp_example.cpp)
    endif()
    # Protocol-independent examples.
    list(APPEND _mplc_example_files
        examples/c/mplc_interactive_test_CLI.c
        examples/c/CMakeLists.txt
        examples/cpp/CMakeLists.txt
        examples/python/python_example.py
        examples/python/CMakeLists.txt
        examples/csharp/CMakeLists.txt)

    foreach(_f IN LISTS _mplc_example_files)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_f}")
            get_filename_component(_dir "${_f}" DIRECTORY)
            install(FILES "${_f}" DESTINATION "${_dir}")
        endif()
    endforeach()

    # C# examples are the C# binding sources plus the example project file.
    install(FILES csharp_bindings/Program.cs csharp_bindings/MPlcSDK.csproj
            DESTINATION examples/csharp OPTIONAL)
endif()

if(INSTALL_TOOLS)
    # The debug tool is built by a separate configuration (Qt); pick it up from
    # its output folder when present. The CLI test utility is built by the
    # examples, so it is taken from the build tree.
    install(PROGRAMS "${CMAKE_BINARY_DIR}/bin/mplc_interactive_test_CLI.exe"
            DESTINATION tools OPTIONAL)
    install(PROGRAMS "${CMAKE_CURRENT_SOURCE_DIR}/tools/MPlcDebugTool/bin/MPlcDebugTool.exe"
            DESTINATION tools OPTIONAL)
endif()

if(INSTALL_DOCS)
    # The user manual is generated from Markdown by docs/manual/build_docs.py.
    # Each protocol gets its own manual, so an installer only ever carries the
    # pages that describe the protocol it installs.
    if(FATEK_PROTOCOL STREQUAL "BINARY")
        set(_mplc_doc_flavours bin)
    elseif(FATEK_PROTOCOL STREQUAL "ASCII")
        set(_mplc_doc_flavours ascii)
    else()
        set(_mplc_doc_flavours bin ascii)
    endif()

    foreach(_flavour IN LISTS _mplc_doc_flavours)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/build/manual/${_flavour}/index.html")
            # The flavour folder is self-contained (pages + assets/style.css),
            # so it is copied verbatim to <install>/docs.
            install(DIRECTORY "docs/build/manual/${_flavour}/"
                    DESTINATION docs
                    FILES_MATCHING PATTERN "*.html" PATTERN "*.css")
        else()
            message(WARNING
                "HTML manual for '${_flavour}' not found. "
                "Run: python docs/manual/build_docs.py")
        endif()
    endforeach()
endif()
