cmake_minimum_required(VERSION 3.21)

if(APPLE)
    foreach(qt_path "/opt/homebrew/opt/qt" "/opt/homebrew/opt/qt@6" "/usr/local/opt/qt" "/usr/local/opt/qt@6")
        if(EXISTS "${qt_path}")
            list(APPEND CMAKE_PREFIX_PATH "${qt_path}")
        endif()
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(Lab5
    main.cpp
    mainwindow.h
    mainwindow.cpp
    myeditor.h
    myeditor.cpp
    mytable.h
    mytable.cpp
    shape.h
    shape.cpp
)

target_link_libraries(Lab5 PRIVATE Qt6::Widgets)

set_target_properties(Lab5 PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)