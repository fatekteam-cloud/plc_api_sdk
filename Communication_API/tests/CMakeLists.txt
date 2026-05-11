# Unit Tests
project(tests LANGUAGES C)

include(CTest)

function(add_mplc_test TEST_NAME SOURCE_FILE)
    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} client_lib packet_maker)
    # No POST_BUILD copy needed - DLLs are already in bin with the executable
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