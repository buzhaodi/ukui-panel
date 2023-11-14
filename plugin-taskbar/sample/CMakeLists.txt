project(SignalListener)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core DBus REQUIRED)

set(SignalListener_SRC SignalListener.cpp)

add_executable(signallistener ${SignalListener_SRC})

target_link_libraries(signallistener PRIVATE
        Qt5::Core
        Qt5::DBus)