cmake_minimum_required(VERSION 3.16)
project(PythonExamples)

# Python examples don't need building, just copy
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/python_example.py DESTINATION ${CMAKE_BINARY_DIR}/bin)