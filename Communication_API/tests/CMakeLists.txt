if (MSVC)
    add_compile_options(/utf-8)
endif()

# Unit Tests
project(tests LANGUAGES C)

include(CTest)

# ========================================
# Helper: add a test that links client_lib plus one protocol lib.
# Silently skipped if the protocol lib isn't being built.
# ========================================
function(add_mplc_test TEST_NAME SOURCE_FILE PROTOCOL)
    if(PROTOCOL STREQUAL "binary")
        if(NOT TARGET packet_maker)
            return()
        endif()
        set(_proto_lib packet_maker)
    elseif(PROTOCOL STREQUAL "ascii")
        if(NOT TARGET ascii_protocol)
            return()
        endif()
        set(_proto_lib ascii_protocol)
    else()
        message(FATAL_ERROR "add_mplc_test: PROTOCOL must be 'binary' or 'ascii', got '${PROTOCOL}'")
    endif()

    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} client_lib ${_proto_lib})

    # Add Windows version resource
    if(WIN32)
        configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../resources/test_version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/${TEST_NAME}.rc
            @ONLY
        )
        target_sources(${TEST_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/${TEST_NAME}.rc)
    endif()

    set_target_properties(${TEST_NAME} PROPERTIES
        OUTPUT_NAME ${TEST_NAME}
        VERSION ${PRODUCT_VERSION_STRING}
    )

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endfunction()

# ========================================
# Binary-protocol tests
# ========================================
add_mplc_test(test_crc              test_crc.c              binary)
add_mplc_test(test_protocol         test_protocol.c         binary)
add_mplc_test(test_discrete         test_discrete.c         binary)
add_mplc_test(test_random           test_random.c           binary)
add_mplc_test(test_control          test_control.c          binary)
add_mplc_test(test_enable_loopback  test_enable_loopback.c  binary)
add_mplc_test(test_address_parser   test_address_parser.c   binary)
add_mplc_test(test_data_types       test_data_types.c       binary)
add_mplc_test(test_multi_thread     test_multi_thread.c     binary)
if(TARGET test_multi_thread)
    set_tests_properties(test_multi_thread PROPERTIES DISABLED TRUE)
endif()

# ========================================
# ASCII-protocol tests — separate subdir, only when ascii_protocol exists
# ========================================
if(TARGET ascii_protocol)
    add_subdirectory(ascii_protocol)
endif()