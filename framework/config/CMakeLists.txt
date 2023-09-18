project(framework-config)

set(PROJECT_SOURCES
        config.h config.cpp
        ini-config.h ini-config.cpp
        json-config.h json-config.cpp
)

add_library(${PROJECT_NAME} SHARED ${PROJECT_SOURCES})
target_link_libraries(
        ${PROJECT_NAME}
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
)
