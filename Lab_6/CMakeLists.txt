cmake_minimum_required(VERSION 3.21)

if(APPLE)
    foreach(qt_path "/opt/homebrew/opt/qt" "/opt/homebrew/opt/qt@6" "/usr/local/opt/qt" "/usr/local/opt/qt@6")
        if(EXISTS "${qt_path}")
            list(APPEND CMAKE_PREFIX_PATH "${qt_path}")
        endif()
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup()

set(LAB6_COMMON
    ipc.h
)

qt_add_executable(Lab6
    lab6_main.cpp
    lab6_window.h
    lab6_window.cpp
    ${LAB6_COMMON}
)

qt_add_executable(Object2
    object2_main.cpp
    object2_window.h
    object2_window.cpp
    ${LAB6_COMMON}
)

qt_add_executable(Object3
    object3_main.cpp
    object3_window.h
    object3_window.cpp
    graph_widget.h
    graph_widget.cpp
    ${LAB6_COMMON}
)

foreach(target Lab6 Object2 Object3)
    target_link_libraries(${target} PRIVATE Qt6::Widgets Qt6::Network)
    set_target_properties(${target} PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE TRUE
    )
endforeach()