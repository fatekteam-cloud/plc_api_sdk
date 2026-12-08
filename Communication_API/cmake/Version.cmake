# ============================================================================
# Version.cmake - read the release version from sdk_version.ini
#
# sdk_version.ini at the repository root is the single source of truth for the
# released version of each protocol package. This module turns it into a CMake
# version string so the root project and every module (including standalone
# builds from an installed SDK tree) report the same numbers.
#
# Usage:
#   include(cmake/Version.cmake)
#   mplc_read_version(<root-dir> <protocol> <out-var>)
#
#     <root-dir>  directory that contains sdk_version.ini
#     <protocol>  BINARY or ASCII (case insensitive); empty = auto-detect
#     <out-var>   receives "major.minor.patch[.build]"
# ============================================================================

# Internal: parse sdk_version.ini into variables named MPLC_INI_<key>.
function(_mplc_parse_version_ini ini_path)
    if(NOT EXISTS "${ini_path}")
        message(FATAL_ERROR "sdk_version.ini not found: ${ini_path}")
    endif()

    file(STRINGS "${ini_path}" _lines)
    foreach(_line IN LISTS _lines)
        string(STRIP "${_line}" _line)
        # Skip blanks, comments and the cosmetic [section] headers.
        if(_line STREQUAL "")
            continue()
        endif()
        if(_line MATCHES "^[;#]")
            continue()
        endif()
        if(_line MATCHES "^\\[[^]]*\\]$")
            continue()
        endif()
        if(_line MATCHES "^([A-Za-z0-9_]+)[ \t]*=[ \t]*(.*)$")
            set(_key "${CMAKE_MATCH_1}")
            set(_val "${CMAKE_MATCH_2}")
            string(STRIP "${_val}" _val)
            set(MPLC_INI_${_key} "${_val}" PARENT_SCOPE)
        endif()
    endforeach()
endfunction()

# Internal: which protocol section to use. An explicit FATEK_PROTOCOL wins;
# otherwise infer it from the modules present (an installed SDK tree only ever
# contains one of them).
function(_mplc_resolve_protocol root_dir protocol out_var)
    set(_p "${protocol}")
    if(_p STREQUAL "")
        if(DEFINED FATEK_PROTOCOL AND NOT FATEK_PROTOCOL STREQUAL "")
            set(_p "${FATEK_PROTOCOL}")
        elseif(EXISTS "${root_dir}/ascii_protocol" AND
               NOT EXISTS "${root_dir}/packet_maker")
            set(_p "ASCII")
        else()
            set(_p "BINARY")
        endif()
    endif()
    string(TOUPPER "${_p}" _p)
    if(NOT _p STREQUAL "BINARY" AND NOT _p STREQUAL "ASCII")
        message(FATAL_ERROR "mplc_read_version: unknown protocol '${_p}'")
    endif()
    set(${out_var} "${_p}" PARENT_SCOPE)
endfunction()

# Public: read the version for one protocol.
function(mplc_read_version root_dir protocol out_var)
    _mplc_resolve_protocol("${root_dir}" "${protocol}" _proto)
    _mplc_parse_version_ini("${root_dir}/sdk_version.ini")

    string(TOLOWER "${_proto}" _prefix)

    set(_parts "")
    foreach(_part major minor patch build)
        set(_name "MPLC_INI_${_prefix}_${_part}")
        if(NOT DEFINED ${_name})
            message(FATAL_ERROR
                "sdk_version.ini is missing '${_prefix}_${_part}' "
                "(looked in ${root_dir}/sdk_version.ini)")
        endif()
        list(APPEND _parts "${${_name}}")
    endforeach()

    list(GET _parts 0 _maj)
    list(GET _parts 1 _min)
    list(GET _parts 2 _pat)
    list(GET _parts 3 _bld)

    set(${out_var} "${_maj}.${_min}.${_pat}" PARENT_SCOPE)
    set(${out_var}_FULL "${_maj}.${_min}.${_pat}.${_bld}" PARENT_SCOPE)
    set(${out_var}_MAJOR "${_maj}" PARENT_SCOPE)
    set(${out_var}_MINOR "${_min}" PARENT_SCOPE)
    set(${out_var}_PATCH "${_pat}" PARENT_SCOPE)
    set(${out_var}_BUILD "${_bld}" PARENT_SCOPE)
endfunction()

# Public: convenience wrapper used by the root project. Sets MPLC_VERSION and
# the PRODUCT_VERSION_* variables that the .rc templates consume.
function(mplc_set_product_version root_dir protocol)
    mplc_read_version("${root_dir}" "${protocol}" _ver)

    set(MPLC_VERSION          "${_ver}"           PARENT_SCOPE)
    set(MPLC_VERSION_FULL     "${_ver_FULL}"      PARENT_SCOPE)
    set(MPLC_VERSION_MAJOR    "${_ver_MAJOR}"     PARENT_SCOPE)
    set(MPLC_VERSION_MINOR    "${_ver_MINOR}"     PARENT_SCOPE)
    set(MPLC_VERSION_PATCH    "${_ver_PATCH}"     PARENT_SCOPE)
    set(MPLC_VERSION_BUILD    "${_ver_BUILD}"     PARENT_SCOPE)

    set(PRODUCT_VERSION_MAJOR "${_ver_MAJOR}"     PARENT_SCOPE)
    set(PRODUCT_VERSION_MINOR "${_ver_MINOR}"     PARENT_SCOPE)
    set(PRODUCT_VERSION_PATCH "${_ver_PATCH}"     PARENT_SCOPE)
    set(PRODUCT_VERSION_BUILD "${_ver_BUILD}"     PARENT_SCOPE)
    set(PRODUCT_VERSION_STRING "${_ver_FULL}"     PARENT_SCOPE)
endfunction()
