project(framework-widget-ui VERSION 4.1 LANGUAGES CXX)

include_directories(../widget)

set(PROJECT_SOURCES
        widget-item.cpp widget-item.h
        widget-item-engine.cpp
        widget-item-engine.h
        widget-item-context.cpp
        widget-item-context.h
        widget-item-attached.cpp
        widget-item-attached.h
)

add_library(${PROJECT_NAME} ${PROJECT_SOURCES})
#set_target_properties(${PROJECT_NAME}
#        VERSION 4
#        EXPORT_NAME LIB${PROJECT_NAME}
#)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Quick
        framework-widget
)
