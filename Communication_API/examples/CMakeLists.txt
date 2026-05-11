# Example Applications

function(add_mplc_example EXAMPLE_NAME SOURCE_FILE)
    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    target_link_libraries(${EXAMPLE_NAME} client_lib packet_maker)

    # Add Windows version resource
    if(WIN32)
        configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/../resources/version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/${EXAMPLE_NAME}.rc
            @ONLY
        )
        target_sources(${EXAMPLE_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/${EXAMPLE_NAME}.rc)
    endif()
    
    # Set target properties
    set_target_properties(${EXAMPLE_NAME} PROPERTIES
        OUTPUT_NAME ${EXAMPLE_NAME}
        VERSION ${PRODUCT_VERSION_STRING}
        SOVERSION 1
    )
    endfunction()

# C Examples
add_mplc_example(basic_read basic_read.c)
add_mplc_example(basic_write basic_write.c)
add_mplc_example(batch_operations batch_operations.c)
add_mplc_example(discrete_operations discrete_operations.c)
add_mplc_example(random_access random_access.c)
add_mplc_example(plc_control plc_control.c)
add_mplc_example(enable_status enable_status.c)
add_mplc_example(loopback_test loopback_test.c)
add_mplc_example(test_real_plc test_real_plc.c)
add_mplc_example(test_system_status test_system_status.c)
add_mplc_example(full_test full_test.c)
add_mplc_example(register_write_verify register_write_verify.c)
add_mplc_example(discrete_write_verify discrete_write_verify.c)
add_mplc_example(enable_disable_test enable_disable_test.c)
add_mplc_example(mplc_interactive_test mplc_interactive_test.c)

# C++ Example
add_executable(cpp_example cpp_example.cpp)
target_link_libraries(cpp_example cpp_wrapper)

if(WIN32)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/../resources/version.rc.in
        ${CMAKE_CURRENT_BINARY_DIR}/cpp_example.rc
        @ONLY
    )
    target_sources(cpp_example PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/cpp_example.rc)
endif()

set_target_properties(cpp_example PROPERTIES
    OUTPUT_NAME cpp_example
    VERSION ${PRODUCT_VERSION_STRING}
)

# Python Example - copy script only
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/python_example.py
        COPYONLY
    )
endif()