cmake_minimum_required(VERSION 3.14)

project(ukui-task-manager LANGUAGES CXX)
set(VERSION_MAJOR 1)
set(VERSION_MINOR 0)
set(VERSION_MICRO 0)
set(UKUI_TASK_MANAGER_VERSION ${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_MICRO})

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core LinguistTools DBus Widgets Quick X11Extras Qml REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core LinguistTools DBus Widgets Quick X11Extras Qml REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(KF5WindowSystem)
find_package(Qt5Xdg REQUIRED)


set(UKUI_TASK_MANAGER_PC_PKGS kysdk-waylandhelper ukui-search x11 xcb xcb-damage xcb-composite egl xcb-render)
foreach(external_lib IN ITEMS ${UKUI_TASK_MANAGER_PC_PKGS})
    pkg_check_modules(${external_lib} REQUIRED ${external_lib})
    if(${${external_lib}_FOUND})
        include_directories(${${external_lib}_INCLUDE_DIRS})
        link_directories(${${external_lib}_LIBRARY_DIRS})
        list(APPEND UKUI_TASK_MANAGER_EXTERNAL_LIBS ${${external_lib}_LIBRARIES})
    endif()
endforeach()

set(TS_FILES libukui-task-manager_zh_CN.ts)

set(TRANSLATION_FILE_DIR "/usr/share/ukui-task-manager/translations")
add_compile_definitions(TRANSLATION_FILE_DIR="${TRANSLATION_FILE_DIR}"
        UKUI_TASK_MANAGER_VERSION="${UKUI_TASK_MANAGER_VERSION}")

set(ukuiTaskManager_SRC
        ukui-task-manager.cpp
        ukui-task-manager.h
        task-manager-item.cpp
        task-manager-item.h
        utils.cpp
        utils.h
        actions.cpp
        actions.h
        window-thumbnail.cpp
        window-thumbnail.h
        task-manager-model.cpp
        task-manager-model.h
        task-manager-model.cpp)
if(COMMAND qt_add_dbus_adaptor)
    qt_add_dbus_adaptor(ukuiTaskManager_SRC dbus/org.ukui.TaskManager.xml ukui-task-manager.h TaskManager::UkuiTaskManager)
else()
    qt5_add_dbus_adaptor(ukuiTaskManager_SRC dbus/org.ukui.TaskManager.xml ukui-task-manager.h TaskManager::UkuiTaskManager)
endif()

if(COMMAND qt_create_translation)
    qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
else()
    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

add_library(ukui-task-manager SHARED
        ${ukuiTaskManager_SRC}
        )

target_link_libraries(ukui-task-manager PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::DBus
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::X11Extras
        Qt${QT_VERSION_MAJOR}::Qml
        ${UKUI_TASK_MANAGER_EXTERNAL_LIBS}
        KF5::WindowSystem
        Qt5Xdg)

set_target_properties(ukui-task-manager PROPERTIES
        VERSION ${UKUI_TASK_MANAGER_VERSION}
        SOVERSION ${VERSION_MAJOR}
        OUTPUT_NAME ukui-task-manager
        )

install(FILES ${QM_FILES} DESTINATION "${TRANSLATION_FILE_DIR}")

if (BUILD_TEST)
    add_subdirectory(test)
endif ()
