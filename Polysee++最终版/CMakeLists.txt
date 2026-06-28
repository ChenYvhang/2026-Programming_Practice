cmake_minimum_required(VERSION 3.16)
project(PolyMemoryViz VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6 first, fallback to Qt5
find_package(Qt6 COMPONENTS Widgets Network QUIET)
if (NOT Qt6_FOUND)
    find_package(Qt5 5.15 COMPONENTS Widgets Network REQUIRED)
    set(QT_VERSION_MAJOR 5)
else()
    set(QT_VERSION_MAJOR 6)
endif()

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/stepcontroller.cpp
    src/editor/codeeditor.cpp
    src/editor/syntaxhighlighter.cpp
    src/parser/cppparser.cpp
    src/theme/thememanager.cpp
    src/visualizer/polymorphismview.cpp
    src/visualizer/memoryview.cpp
    src/visualizer/graphitems.cpp
    src/assistant/deepseekclient.cpp
    src/assistant/polyseeassistant.cpp
)

set(HEADERS
    src/mainwindow.h
    src/stepcontroller.h
    src/model/parseddata.h
    src/editor/codeeditor.h
    src/editor/syntaxhighlighter.h
    src/parser/cppparser.h
    src/theme/thememanager.h
    src/visualizer/polymorphismview.h
    src/visualizer/memoryview.h
    src/visualizer/graphitems.h
    src/assistant/deepseekclient.h
    src/assistant/polyseeassistant.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE src)

if (Qt6_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets Qt6::Network)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets Qt5::Network)
endif()

# Platform-specific settings
if (WIN32)
    set_property(TARGET ${PROJECT_NAME} PROPERTY WIN32_EXECUTABLE FALSE)
endif()
