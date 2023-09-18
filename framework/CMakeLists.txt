cmake_minimum_required(VERSION 3.16)

project(framework)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Quick REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Quick REQUIRED)
add_subdirectory(public-items)
add_subdirectory(widget)
add_subdirectory(widget-ui)
add_subdirectory(view)
add_subdirectory(config)
add_subdirectory(test)
