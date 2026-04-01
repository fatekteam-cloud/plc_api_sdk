cmake_minimum_required(VERSION 3.16)

project(Communication_API VERSION 1.0 LANGUAGES CXX)

# C++ Configuration
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt Auto Tools
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)


# Output Directory Configuration
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
    ${CMAKE_SOURCE_DIR}/bin
)

# Optional but recommended for multi-config generators
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG}
        ${CMAKE_SOURCE_DIR}/bin
    )
endforeach()

# Qt Packages
find_package(QT
    NAMES Qt6 Qt5
    REQUIRED
    COMPONENTS Widgets
)
find_package(Qt${QT_VERSION_MAJOR}
    REQUIRED
    COMPONENTS Widgets
)

# Source Files
set(PROJECT_SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui

    # src/core/Logger.h
    # src/core/icommunicationclient.h
    # src/core/communicationmanager.h
    # src/core/Logger.cpp
    # src/core/icommunicationclient.cpp
    # src/core/communicationmanager.cpp

    # src/utils/settingsmanager.h
    # src/utils/settingsmanager.cpp

    # src/protocols/modbusclient.h
    # src/protocols/modbusclient.cpp
)

# Executable
qt_add_executable(Communication_API
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}




)

# Include Directories
target_include_directories(Communication_API PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/communication
    ${CMAKE_SOURCE_DIR}/src/protocols
    ${CMAKE_SOURCE_DIR}/src/utils
)

target_link_libraries(Communication_API PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)


# Windows Settings
set_target_properties(Communication_API PROPERTIES
    WIN32_EXECUTABLE TRUE
)

# Finalize Qt Executable
if(QT_VERSION_MAJOR EQUAL 6)

    qt_finalize_executable(
        Communication_API
    )

endif()
