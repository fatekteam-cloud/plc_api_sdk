# ============================================================================
# C# Bindings (MPlcSDK.dll)
#
# This module is driven by the .NET SDK, not by a C/C++ compiler, so there is
# nothing to compile with MSVC here. CMake is only used to:
#   * hook `dotnet build` into the normal configure/build/install pipeline
#   * pass FATEK_PROTOCOL and the native DLL location down to MSBuild
#   * place the managed assembly next to the native DLLs it P/Invokes
#
# Works both ways:
#   * added via add_subdirectory() from the root Communication_API project
#   * configured standalone:  cmake -S csharp_bindings -B build
# ============================================================================
cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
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

project(csharp_bindings VERSION ${_MPLC_VER} LANGUAGES C)
    # The root project declares this option; standalone builds need their own.
    option(INSTALL_LIBRARY_SOURCES "Install library source code with the SDK" ON)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)

    # Mirror the root project's output layout. Without these, the Visual Studio
    # generator puts the .dll in <target>/<Config>/ but expects the import
    # library (.lib) elsewhere, so the DLL's import library never lands and any
    # consumer fails with LNK1181.
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/lib)

    # Standalone builds have no root project to declare FATEK_PROTOCOL, and no
    # root project to build the native DLLs, so do both here.
    if(NOT DEFINED FATEK_PROTOCOL OR FATEK_PROTOCOL STREQUAL "")
        set(FATEK_PROTOCOL "BINARY" CACHE STRING
            "Which protocol to build: BINARY or ASCII")
        set_property(CACHE FATEK_PROTOCOL PROPERTY STRINGS BINARY ASCII)
        message(STATUS "csharp_bindings standalone build: defaulting FATEK_PROTOCOL to BINARY")
    endif()
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)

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
else()
    if(NOT DEFINED FATEK_PROTOCOL OR FATEK_PROTOCOL STREQUAL "")
        message(FATAL_ERROR "FATEK_PROTOCOL is not set (expected BINARY or ASCII).")
    endif()
    string(TOUPPER "${FATEK_PROTOCOL}" FATEK_PROTOCOL)
endif()

# ============================================================================
# Locate the .NET SDK
# ============================================================================
find_program(DOTNET_EXECUTABLE NAMES dotnet
    DOC "The .NET SDK CLI used to build the C# bindings")
if(NOT DOTNET_EXECUTABLE)
    message(WARNING
        "dotnet was not found on PATH. The C# bindings will NOT be built.\n"
        "Install the .NET SDK (https://dotnet.microsoft.com/download) and "
        "re-run CMake, or configure with -DBUILD_CSHARP_BINDINGS=OFF.")
    return()
endif()
message(STATUS "csharp_bindings: using dotnet at ${DOTNET_EXECUTABLE}")

# ============================================================================
# Collect the native DLLs the managed assembly P/Invokes
# ============================================================================
# MPlcClient.cs declares  [DllImport("client_lib.dll")], so client_lib must sit
# next to MPlcSDK.dll at runtime. packet_maker / ascii_protocol are loaded
# transitively by client_lib depending on FATEK_PROTOCOL.
set(CSHARP_NATIVE_DLLS $<TARGET_FILE:client_lib>)
if(FATEK_PROTOCOL STREQUAL "BINARY")
    list(APPEND CSHARP_NATIVE_DLLS $<TARGET_FILE:packet_maker>)
endif()
if(FATEK_PROTOCOL STREQUAL "ASCII")
    list(APPEND CSHARP_NATIVE_DLLS $<TARGET_FILE:ascii_protocol>)
endif()

# The .csproj copies DLLs from its own lib\ folder. Point it at the CMake build
# tree instead of relying on a stale, manually-maintained lib\ directory.
set(CSHARP_NATIVE_DLL_DIR ${CMAKE_CURRENT_BINARY_DIR}/native)

add_custom_command(
    OUTPUT ${CSHARP_NATIVE_DLL_DIR}/.stamp
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CSHARP_NATIVE_DLL_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CSHARP_NATIVE_DLLS} ${CSHARP_NATIVE_DLL_DIR}
    COMMAND ${CMAKE_COMMAND} -E touch ${CSHARP_NATIVE_DLL_DIR}/.stamp
    DEPENDS ${CSHARP_NATIVE_DLLS}
    COMMENT "Staging native DLLs for the C# bindings"
    VERBATIM
)

# ============================================================================
# dotnet build
# ============================================================================
# MPlcSDK P/Invokes client_lib.dll, so the managed assembly's PlatformTarget
# must match the native build's bitness. The .csproj defaults to x64; override
# it here from the CMake target architecture (32-bit CMake pointer size => x86).
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CSHARP_PLATFORM_TARGET x64)
else()
    set(CSHARP_PLATFORM_TARGET x86)
endif()
set(CSHARP_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/bin)

add_custom_command(
    OUTPUT ${CSHARP_OUTPUT_DIR}/MPlcSDK.dll
    COMMAND ${DOTNET_EXECUTABLE} build ${CMAKE_CURRENT_SOURCE_DIR}/MPlcSDK.csproj
            --configuration $<IF:$<CONFIG:Debug>,Debug,Release>
            --output ${CSHARP_OUTPUT_DIR}
            -p:FATEK_PROTOCOL=${FATEK_PROTOCOL}
            -p:NativeDllDir=${CSHARP_NATIVE_DLL_DIR}
            -p:PlatformTarget=${CSHARP_PLATFORM_TARGET}
            -p:MPlcSdkVersion=${PROJECT_VERSION}
    DEPENDS ${CSHARP_NATIVE_DLL_DIR}/.stamp
            ${CMAKE_CURRENT_SOURCE_DIR}/MPlcSDK.csproj
            ${CMAKE_CURRENT_SOURCE_DIR}/MPlcClient.cs
            ${CMAKE_CURRENT_SOURCE_DIR}/Program.cs
    COMMENT "Building C# bindings (FATEK_PROTOCOL=${FATEK_PROTOCOL}, ${CSHARP_PLATFORM_TARGET}, v${PROJECT_VERSION})"
    VERBATIM
)

add_custom_target(csharp_bindings ALL
    DEPENDS ${CSHARP_OUTPUT_DIR}/MPlcSDK.dll
)

# ============================================================================
# Install (separate binding prefix)
# ============================================================================
# The C# binding is NOT installed into the SDK tree. It goes to
# <MPLC_BINDING_INSTALL_PREFIX>, a prefix of its own (see the root
# CMakeLists.txt):
#   <binding_prefix>/csharp/                MPlcSDK.dll + runtimeconfig + native DLLs
#   <binding_prefix>/src/csharp_bindings/   .cs / .csproj / CMakeLists.txt
#
# The destination prefix comes from the root project; a standalone configure
# falls back to its own CMAKE_INSTALL_PREFIX.
set(_mplc_csharp_install_root "${MPLC_BINDING_INSTALL_PREFIX}")
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(NOT DEFINED MPLC_BINDING_INSTALL_PREFIX OR MPLC_BINDING_INSTALL_PREFIX STREQUAL "")
        set(_mplc_csharp_install_root "${CMAKE_INSTALL_PREFIX}")
    endif()
endif()
option(INSTALL_BINDINGS "Install Python/C# bindings into a separate prefix" ON)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # The root project declares this option; standalone builds need their own.
    option(INSTALL_LIBRARY_SOURCES "Install binding source code with the bindings" ON)
endif()

if(INSTALL_BINDINGS AND _mplc_csharp_install_root)
    # MPlcSDK.dll P/Invokes client_lib.dll, which in turn loads the protocol
    # DLL, so all of them must sit next to the assembly.
    set(_mplc_csharp_runtime_files
        "${CSHARP_OUTPUT_DIR}/MPlcSDK.dll"
        "${CSHARP_OUTPUT_DIR}/MPlcSDK.runtimeconfig.json")
    foreach(_t client_lib packet_maker ascii_protocol)
        if(TARGET ${_t})
            list(APPEND _mplc_csharp_runtime_files "$<TARGET_FILE:${_t}>")
        endif()
    endforeach()

    install(CODE "
        set(_dest \"${_mplc_csharp_install_root}/csharp\")
        set(_files ${_mplc_csharp_runtime_files})
        foreach(_f IN LISTS _files)
            if(EXISTS \"\${_f}\")
                message(STATUS \"Installing: \${_f} -> \${_dest}\")
                file(INSTALL DESTINATION \"\${_dest}\" TYPE FILE FILES \"\${_f}\")
            endif()
        endforeach()
    ")

    if(INSTALL_LIBRARY_SOURCES)
        install(CODE "
            set(_dest \"${_mplc_csharp_install_root}/src/csharp_bindings\")
            file(INSTALL DESTINATION \"\${_dest}\" TYPE FILE FILES
                \"${CMAKE_CURRENT_SOURCE_DIR}/MPlcClient.cs\"
                \"${CMAKE_CURRENT_SOURCE_DIR}/MPlcSDK.csproj\"
                \"${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt\")
        ")
    endif()
endif()
unset(_mplc_csharp_install_root)
