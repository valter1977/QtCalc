cmake_minimum_required(VERSION 3.16)
project(QtCalc LANGUAGES CXX)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt automatic processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt dependencies
find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

# Testing configuration
include(CTest)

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

# Tests
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    qt_add_executable(TestEvaluator
        tests/TestEvaluator.cpp
        src/Evaluator.h
        src/Evaluator.cpp
    )

    target_link_libraries(TestEvaluator PRIVATE
        Qt6::Widgets
        Qt6::Test
    )

    target_include_directories(TestEvaluator PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    add_test(
        NAME EvaluatorTest
        COMMAND TestEvaluator
    )

    # Run Qt tests without requiring a graphical display
    set_tests_properties(EvaluatorTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_executable(TestLineNumberedEdit
        tests/TestLineNumberedEdit.cpp
        src/LineNumberedEdit.h
        src/LineNumberedEdit.cpp
        resources/resources.qrc
    )

    target_link_libraries(TestLineNumberedEdit PRIVATE
        Qt6::Widgets
        Qt6::Test
    )

    target_include_directories(TestLineNumberedEdit PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    add_test(
        NAME LineNumberedEditTest
        COMMAND TestLineNumberedEdit
    )

    set_tests_properties(LineNumberedEditTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_executable(TestMainWindow
        tests/TestMainWindow.cpp
        src/MainWindow.h
        src/MainWindow.cpp
        src/Evaluator.h
        src/Evaluator.cpp
        src/LineNumberedEdit.h
        src/LineNumberedEdit.cpp
        src/VariablesDialog.h
        src/VariablesDialog.cpp
        src/HelpDialog.h
        src/HelpDialog.cpp
        resources/resources.qrc
    )

    target_link_libraries(TestMainWindow PRIVATE
        Qt6::Widgets
        Qt6::Test
    )

    target_include_directories(TestMainWindow PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    add_test(
        NAME MainWindowTest
        COMMAND TestMainWindow
    )

    set_tests_properties(MainWindowTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
