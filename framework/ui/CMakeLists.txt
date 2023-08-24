project(framework-ui VERSION 4.1 LANGUAGES CXX)

include_directories(../widget)

set(PROJECT_SOURCES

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
