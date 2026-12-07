cmake_minimum_required(VERSION 3.16)
project(QtCalc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(QtCalc
    main.cpp
    MainWindow.h
    MainWindow.cpp
    Evaluator.h
    Evaluator.cpp
    VariablesDialog.h
    VariablesDialog.cpp
    HelpDialog.h
    HelpDialog.cpp
    LineNumberedEdit.h
    LineNumberedEdit.cpp
)

target_link_libraries(QtCalc PRIVATE Qt6::Widgets)
