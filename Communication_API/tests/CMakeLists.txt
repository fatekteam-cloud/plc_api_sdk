# Unit Tests
project(tests LANGUAGES C)

include(CTest)

function(add_mplc_test TEST_NAME SOURCE_FILE)
    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} client_lib packet_maker)
    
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

# Create tests
add_mplc_test(test_crc test_crc.c)
add_mplc_test(test_protocol test_protocol.c)
add_mplc_test(test_discrete test_discrete.c)
add_mplc_test(test_random test_random.c)
add_mplc_test(test_control test_control.c)
add_mplc_test(test_enable_loopback test_enable_loopback.c)
add_mplc_test(test_address_parser test_address_parser.c)
add_mplc_test(test_data_types test_data_types.c)
add_mplc_test(test_multi_thread test_multi_thread.c)
set_tests_properties(test_multi_thread PROPERTIES DISABLED TRUE)
# ============================================================
# ASCII Protocol tests (NEW)
# ============================================================
add_subdirectory(ascii_protocol)