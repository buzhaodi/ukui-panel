project(framework-widget)

set(PROJECT_SOURCES
        widget.cpp widget.h
        widget-loader.cpp widget-loader.h
        widget-metadata.cpp widget-metadata.h
        widget-content.cpp widget-content.h
        widget-container.cpp widget-container.h
)

add_library(${PROJECT_NAME} SHARED ${PROJECT_SOURCES})
#set_target_properties(${PROJECT_NAME}
#        VERSION 4
#        EXPORT_NAME LIB${PROJECT_NAME}
#)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Quick
)
