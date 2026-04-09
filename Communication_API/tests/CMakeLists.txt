# Unit Tests
project(tests LANGUAGES C)

include(CTest)

# Function to create test with automatic DLL copying
function(add_mplc_test TEST_NAME SOURCE_FILE)
    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} client_lib packet_maker)
    
    # DLLs are in bin directory, tests run from build/tests directory
    # So we need to copy from bin to tests directory
    add_custom_command(TARGET ${TEST_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/bin/client_lib.dll ${CMAKE_CURRENT_BINARY_DIR}/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/bin/packet_maker.dll ${CMAKE_CURRENT_BINARY_DIR}/
        COMMENT "Copying DLLs for ${TEST_NAME}"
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