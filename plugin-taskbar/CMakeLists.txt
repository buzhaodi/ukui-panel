set(PLUGIN "taskbar")

set(HEADERS
    ukuitaskbar.h
    ukuitaskbutton.h
    ukuitaskbarplugin.h
    ukuitaskgroup.h
    ukuigrouppopup.h
    ukuitaskwidget.h
    ukuitaskclosebutton.h
    quicklaunchaction.h
    waylandpreviewpopup.h
    icontheme.h
)

set(SOURCES
    ukuitaskbar.cpp
    ukuitaskbutton.cpp
    ukuitaskbarplugin.cpp
    ukuitaskgroup.cpp
    ukuigrouppopup.cpp
    ukuitaskwidget.cpp
    ukuitaskclosebutton.cpp
    quicklaunchaction.cpp
    waylandpreviewpopup.cpp
    icontheme.cpp
    qml.qrc
)

find_package(X11 REQUIRED)

find_package(PkgConfig)

set(LIBRARIES
    ${X11_LIBRARIES}
    Qt5X11Extras
    Qt::Quick
    Qt5::QuickWidgets
)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Quick Widgets QuickWidgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Quick Widgets QuickWidgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS QuickWidgets REQUIRED)


pkg_check_modules(GIOUNIX2 REQUIRED gio-unix-2.0)
pkg_check_modules(GLIB2 REQUIRED glib-2.0 gio-2.0)
pkg_check_modules(KYSDKWAYLANDHELPER_PKG kysdk-waylandhelper)
find_package(KF5WindowSystem)
find_package(KF5Wayland)
include_directories(${GLIB2_INCLUDE_DIRS})
#for <QDBusInterface>
include_directories(${_Qt5DBus_OWN_INCLUDE_DIRS})
include_directories(
    ${UKUI_INCLUDE_DIRS}
    "${CMAKE_CURRENT_SOURCE_DIR}/../panel"
    ${GIOUNIX2_INCLUDE_DIRS}
    ${KYSDKWAYLANDHELPER_PKG_INCLUDE_DIRS}
)
include_directories(/usr/include/ukui-kwin/)

set(LIBRARIES
    Qt5Xdg
    ${GIOUNIX2_LIBRARIES}
    ${X11_LIBRARIES}
    Qt5X11Extras
    KF5::WaylandClient
)

install(FILES
    resources/name-icon.match
    DESTINATION "/usr/share/ukui/ukui-panel/plugin-taskbar"
    COMPONENT Runtime
    PERMISSIONS OWNER_EXECUTE OWNER_WRITE OWNER_READ GROUP_EXECUTE GROUP_READ GROUP_WRITE WORLD_READ WORLD_WRITE WORLD_EXECUTE
    GROUP_EXECUTE GROUP_READ
)
file(GLOB QML_FILES "${PROJECT_SOURCE_DIR}/plugin-taskbar/qml/*.qml")
install(FILES ${QML_FILES}
    DESTINATION "/usr/share/ukui/ukui-panel/plugin-taskbar/qml")

include(../cmake/UkuiPluginTranslationTs.cmake)
ukui_plugin_translate_ts(${PLUGIN})

BUILD_UKUI_PLUGIN(${PLUGIN})

SET(_code "#include <KStartupInfo>
    #include <KWindowSystem>
    int main()
    {
        KStartupInfoData asn_data;
        asn_data.iconGeometry();
        return 0;
    }")
SET(_file ${CMAKE_CURRENT_BINARY_DIR}/quicklaunchaction.cpp)
FILE(WRITE "${_file}" "${_code}")
TRY_COMPILE(HAVE_STARTUP_ICON_GEOMETRY
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${_file}"
    LINK_LIBRARIES KF5::WindowSystem
    OUTPUT_VARIABLE OUTPUT)
MESSAGE("Build output:${OUTPUT} HAVE_STARTUP_ICON_GEOMETRY: ${HAVE_STARTUP_ICON_GEOMETRY}")
if(HAVE_STARTUP_ICON_GEOMETRY)
    add_definitions(-DHAVE_STARTUP_ICON_GEOMETRY=1)
endif()
