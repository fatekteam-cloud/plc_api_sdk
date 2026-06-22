cmake_minimum_required(VERSION 3.16)
project(PythonExamples)

# Python examples don't need building, just copy to build/bin
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/bin)

message(STATUS "Python example copied to: ${CMAKE_CURRENT_BINARY_DIR}/bin/python_example.py")