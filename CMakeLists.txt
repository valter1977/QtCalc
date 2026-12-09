cmake_minimum_required(VERSION 3.16)
project(QtCalc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
qt_standard_project_setup()

enable_testing()

qt_add_executable(QtCalc
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/Evaluator.h
    src/Evaluator.cpp
    src/VariablesDialog.h
    src/VariablesDialog.cpp
    src/HelpDialog.h
    src/HelpDialog.cpp
    src/LineNumberedEdit.h
    src/LineNumberedEdit.cpp
    resources/resources.qrc
)

target_link_libraries(QtCalc PRIVATE Qt6::Widgets)

target_include_directories(QtCalc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

qt_add_executable(TestEvaluator
    tests/TestEvaluator.cpp
    src/Evaluator.h
    src/Evaluator.cpp
)

target_link_libraries(TestEvaluator PRIVATE Qt6::Widgets Qt6::Test)
target_include_directories(TestEvaluator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_test(NAME EvaluatorTest COMMAND TestEvaluator)
