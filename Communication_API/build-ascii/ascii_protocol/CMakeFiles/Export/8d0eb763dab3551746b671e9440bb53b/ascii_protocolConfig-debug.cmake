#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "ascii_protocol::ascii_protocol" for configuration "Debug"
set_property(TARGET ascii_protocol::ascii_protocol APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(ascii_protocol::ascii_protocol PROPERTIES
  IMPORTED_IMPLIB_DEBUG "${_IMPORT_PREFIX}/lib/ascii_protocol.lib"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/bin/ascii_protocol.dll"
  )

list(APPEND _cmake_import_check_targets ascii_protocol::ascii_protocol )
list(APPEND _cmake_import_check_files_for_ascii_protocol::ascii_protocol "${_IMPORT_PREFIX}/lib/ascii_protocol.lib" "${_IMPORT_PREFIX}/bin/ascii_protocol.dll" )

# Import target "ascii_protocol::ascii_protocol_static" for configuration "Debug"
set_property(TARGET ascii_protocol::ascii_protocol_static APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(ascii_protocol::ascii_protocol_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_DEBUG "C"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/lib/ascii_protocol_static.lib"
  )

list(APPEND _cmake_import_check_targets ascii_protocol::ascii_protocol_static )
list(APPEND _cmake_import_check_files_for_ascii_protocol::ascii_protocol_static "${_IMPORT_PREFIX}/lib/ascii_protocol_static.lib" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
