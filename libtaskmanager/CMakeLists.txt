cmake_minimum_required(VERSION 3.14)

project(taskmanager LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#find QT modules
find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Gui Quick Widgets DBus X11Extras REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Quick Widgets DBus X11Extras REQUIRED)

#find kde modules
find_package(Qt5Xdg REQUIRED)
find_package(KF5Wayland)

#find other modules
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB2 REQUIRED glib-2.0)
pkg_check_modules(GIO2 REQUIRED gio-2.0)
pkg_check_modules(Gsetting REQUIRED gsettings-qt)
include_directories(${GLIB2_INCLUDE_DIRS})
include_directories(${GIO2_INCLUDE_DIRS})
include_directories(${Gsetting_INCLUDE_DIRS})


add_library(taskmanager SHARED
  libtaskmanager_global.h
  screencastingrequest.cpp
  screencastingrequest.h
  screencasting.cpp
  screencasting.h
  pipewirecore.cpp
  pipewirecore.h
  pipewiresourcestream.cpp
  pipewiresourcestream.h
  pipewiresourceitem.cpp
  pipewiresourceitem.h
  taskmanagerplugin.cpp
  taskmanagerplugin.h
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Quick
    Qt5::Widgets
    Qt5::DBus
    Qt5::X11Extras
    Qt5Xdg
    ${GLIB2_LIBRARIES}
    ${GIO2_LIBRARIES}
    ${Gsetting_LIBRARIES}
    KF5::WaylandClient
    )

target_compile_definitions(taskmanager PRIVATE TASKMANAGER_LIBRARY)
