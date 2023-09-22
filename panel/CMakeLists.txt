cmake_minimum_required(VERSION 3.16)

project(ukui-panel)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Quick Widgets LinguistTools REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Quick Widgets LinguistTools REQUIRED)

find_package(KF5WindowSystem REQUIRED)

add_subdirectory(3rd-parties/qtsingleapplication)
include_directories(3rd-parties/qtsingleapplication/src)

include_directories(../framework/view)
include_directories(src)
include_directories(src/view)

set(TS_FILES translations/panel_zh_CN.ts)
set(QRC_FILES qml/qml.qrc)

set(PROJECT_SOURCES
        src/main.cpp
        src/shell.cpp
        src/view/panel.cpp
        src/log-utils.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_create_translation(QM_FILES ${CMAKE_CURRENT_SOURCE_DIR} ${TS_FILES})
    qt_add_executable(${PROJECT_NAME}
            MANUAL_FINALIZATION
            ${PROJECT_SOURCES}
            ${QRC_FILES}
            ${QM_FILES}
    )

else()
    qt5_create_translation(QM_FILES ${CMAKE_CURRENT_SOURCE_DIR} ${TS_FILES})
    add_executable(${PROJECT_NAME}
            ${PROJECT_SOURCES}
            ${QRC_FILES}
            ${QM_FILES}
    )

endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE $<$<CONFIG:Debug>:PANEL_DISABLE_LOG_FILE>)
target_compile_definitions(${PROJECT_NAME} PRIVATE $<$<CONFIG:Debug>:QT_QML_DEBUG>)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::Widgets
        KF5::WindowSystem
        qtsingleapplication
        ukui-panel-framework
)

#if(QT_VERSION_MAJOR EQUAL 6)
#    qt_import_qml_plugins(${PROJECT_NAME})
#    qt_finalize_executable(${PROJECT_NAME})
#endif()
