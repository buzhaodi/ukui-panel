project(framework-view)

set(PROJECT_SOURCES
        shared-engine-view.h shared-engine-view.cpp
)

add_library(${PROJECT_NAME} SHARED ${PROJECT_SOURCES})
target_link_libraries(
        ${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Quick
)
