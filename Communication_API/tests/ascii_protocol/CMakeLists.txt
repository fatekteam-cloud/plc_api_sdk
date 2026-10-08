# ============================================================
# ASCII Protocol Unit Tests
#
# These tests validate the ASCII protocol library in isolation:
#   - LRC checksum calculation and verification
#   - ASCII address parsing / formatting
#   - ASCII frame building and parsing
#   - Known byte-for-byte reference vectors from FATEK Appendix 1
#
# No PLC connection required. All tests are pure computational.
# ============================================================

# Helper: register an ASCII-protocol unit test.
# Links against ascii_protocol only (no client_lib / packet_maker needed).
function(add_ascii_test TEST_NAME SOURCE_FILE)
    if(NOT TARGET ascii_protocol)
        message(WARNING "Skipping ${TEST_NAME}: ascii_protocol target not available")
        return()
    endif()

    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} ascii_protocol)

    if(WIN32)
        configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../../resources/test_version.rc.in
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

# Register each test
add_ascii_test(test_ascii_lrc              test_ascii_lrc.c)
add_ascii_test(test_ascii_address_parser   test_ascii_address_parser.c)
add_ascii_test(test_ascii_protocol         test_ascii_protocol.c)
add_ascii_test(test_ascii_known_vectors    test_ascii_known_vectors.c) 