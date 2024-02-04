cmake_minimum_required(VERSION 3.1.0)

project(sni-daemon)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(CMAKE_VERSION VERSION_LESS "3.7.0")
    set(CMAKE_INCLUDE_CURRENT_DIR ON)
endif()

find_package(Qt5 COMPONENTS Widgets Network DBus REQUIRED)
find_package(PkgConfig REQUIRED)

add_executable(sni-daemon
        main.cpp
        snidaemon.cpp
        statusnotifieritem_interface.cpp

        snidaemon.h
        statusnotifieritem_interface.h
        systemtraytypedefs.h
)

target_link_libraries(sni-daemon
    Qt5::Widgets
    Qt5::DBus
    -lukui-log4qt
    )

add_definitions(-DQT_MESSAGELOGCONTEXT)

install(TARGETS sni-daemon DESTINATION bin)

install(FILES
    resources/sni-daemon.desktop
    DESTINATION "/etc/xdg/autostart/"
    COMPONENT Runtime
)
