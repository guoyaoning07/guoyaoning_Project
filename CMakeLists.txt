cmake_minimum_required(VERSION 3.16)
project(SlidingPuzzle VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(SOURCES
    main.cpp
    cpuzzle.cpp
    cpuzzle.h
    puzzlewidget.cpp
    puzzlewidget.h
    mainwindow.cpp
    mainwindow.h
    highscoremanager.cpp
    highscoremanager.h
)

add_executable(SlidingPuzzle WIN32 ${SOURCES})
target_link_libraries(SlidingPuzzle PRIVATE Qt6::Widgets)
