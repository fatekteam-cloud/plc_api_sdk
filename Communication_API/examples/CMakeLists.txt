# Example Applications

function(add_mplc_example EXAMPLE_NAME SOURCE_FILE)
    add_executable(${EXAMPLE_NAME} ${SOURCE_FILE})
    target_link_libraries(${EXAMPLE_NAME} client_lib packet_maker)
    
    # Automatically copy DLLs to example output directory
    add_custom_command(TARGET ${EXAMPLE_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:client_lib> $<TARGET_FILE_DIR:${EXAMPLE_NAME}>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:packet_maker> $<TARGET_FILE_DIR:${EXAMPLE_NAME}>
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
# Write-Verify Test Programs
add_mplc_example(full_test full_test.c)
add_mplc_example(register_write_verify register_write_verify.c)
add_mplc_example(discrete_write_verify discrete_write_verify.c)
add_mplc_example(enable_disable_test enable_disable_test.c)
add_mplc_example(mplc_interactive_test mplc_interactive_test.c)


# C++ Example
add_executable(cpp_example cpp_example.cpp)
target_link_libraries(cpp_example cpp_wrapper)

add_custom_command(TARGET cpp_example POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:client_lib> $<TARGET_FILE_DIR:cpp_example>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:packet_maker> $<TARGET_FILE_DIR:cpp_example>
)

# Python Example (Script)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py
        ${CMAKE_BINARY_DIR}/bin/python_example.py
        COPYONLY
    )

    add_custom_command(TARGET cpp_example POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/bin/mplc.pyd ${CMAKE_BINARY_DIR}/bin/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/bin/client_lib.dll ${CMAKE_BINARY_DIR}/bin/
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/bin/packet_maker.dll ${CMAKE_BINARY_DIR}/bin/
        COMMENT "Copying Python example and dependencies"
    )
endif()