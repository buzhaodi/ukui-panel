cmake_minimum_required(VERSION 3.16)

project(ukui-panel-public-items)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#find QT modules
find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Qml  Quick REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Qml Quick REQUIRED)

find_package(PkgConfig REQUIRED)
set(PLUGIN_EXTERNAL_LIBS "")
set(PLUGIN_PC_PKGS gsettings-qt)

foreach(PC_LIB IN ITEMS ${PLUGIN_PC_PKGS})
    pkg_check_modules(${PC_LIB} REQUIRED ${PC_LIB})
    if(${${PC_LIB}_FOUND})
        include_directories(${${PC_LIB}_INCLUDE_DIRS})
        link_directories(${${PC_LIB}_LIBRARY_DIRS})
        list(APPEND PLUGIN_EXTERNAL_LIBS ${${PC_LIB}_LIBRARIES})
    endif()
endforeach()

set (PLUGIN_SRCS
        panel-framework-public-plugin.cpp
        panel-framework-public-plugin.h
        items/theme-icon.cpp
        items/theme-icon.h
        theme-palette.cpp
        theme-palette.h
)
add_library(${PROJECT_NAME} SHARED ${PLUGIN_SRCS})
set(PLUGIN_IMPORT_URI "org.ukui.panel.publicItems")
target_compile_definitions(${PROJECT_NAME} PRIVATE PLUGIN_IMPORT_URI="${PLUGIN_IMPORT_URI}")

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::Quick
        ${PLUGIN_EXTERNAL_LIBS}
)
set(PLUGIN_INSTALL_PATH "/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/qt5/qml/org/ukui/panel/publicItems")
install(DIRECTORY "qml" DESTINATION "${PLUGIN_INSTALL_PATH}")
install(FILES qmldir DESTINATION ${PLUGIN_INSTALL_PATH})
install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION ${PLUGIN_INSTALL_PATH})
