cmake_minimum_required(VERSION 3.21)

# Homebrew Qt на Mac. Якщо CLion все одно не бачить Qt, у CMake options додай:
# -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt
if(APPLE)
    foreach(qt_path "/opt/homebrew/opt/qt" "/opt/homebrew/opt/qt@6" "/usr/local/opt/qt" "/usr/local/opt/qt@6")
        if(EXISTS "${qt_path}")
            list(APPEND CMAKE_PREFIX_PATH "${qt_path}")
        endif()
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(Lab3
    main.cpp
    mainwindow.h
    mainwindow.cpp
    editor.h
    editor.cpp
    shape.h
    shape.cpp
)

target_link_libraries(Lab3 PRIVATE Qt6::Widgets)

set_target_properties(Lab3 PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
