cmake_minimum_required(VERSION 3.16)
project(QtCalc
  VERSION 1.0.0
  DESCRIPTION "A fast Qt/C++ calculator"
  HOMEPAGE_URL "https://github.com/valter1977/QtCalc"
  LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(APP_ID "io.github.valter1977.${PROJECT_NAME}")
set(APP_ORGANIZATION_NAME "Valter Kiisk")
set(APP_LICENSE "MIT")
set(APP_COPYRIGHT "Copyright (c) 2026 Valter Kiisk")
set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/${PROJECT_NAME}.png")
set(APP_EXEC_PATH "$<TARGET_FILE:${PROJECT_NAME}>")

include(GNUInstallDirs)

configure_file(
    src/AppMetadata.h.in
    "${CMAKE_CURRENT_BINARY_DIR}/AppMetadata.h"
    @ONLY
)

if(UNIX AND NOT APPLE)
  configure_file(
      "${CMAKE_CURRENT_SOURCE_DIR}/resources/${PROJECT_NAME}.desktop.in"
      "${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop.tmp"
      @ONLY
  )

  file(GENERATE
      OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop"
      INPUT "${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop.tmp"
      FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
  )
endif()

# Qt automatic processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt dependencies
find_package(Qt6 REQUIRED COMPONENTS Widgets Svg PrintSupport LinguistTools)

qt_standard_project_setup()

# Testing configuration
include(CTest)

qt_add_library(QtCalcCore STATIC
    src/EvalExceptions.h
    src/NumericValue.h
    src/Expression.h
    src/Expression.cpp
    src/Evaluator.h
    src/Evaluator.cpp
    src/VariableStore.h
    src/VariableStore.cpp
    src/Lexer.h
    src/Lexer.cpp
    src/Parser.h
    src/Parser.cpp
    src/FunctionRegistry.h
    src/FunctionRegistry.cpp
    src/ScriptEngine.h
    src/ScriptEngine.cpp
)

target_link_libraries(QtCalcCore PUBLIC Qt6::Core)
target_include_directories(QtCalcCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

qt_add_executable(QtCalc WIN32
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/AboutDialog.h
    src/AboutDialog.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/AppMetadata.h"
    src/VariablesDialog.h
    src/VariablesDialog.cpp
    src/FunctionsDialog.h
    src/FunctionsDialog.cpp
    src/HelpDialog.h
    src/HelpDialog.cpp
    src/SettingsDialog.h
    src/SettingsDialog.cpp
    src/EditorSettings.h
    src/EditorSettings.cpp
    src/LineNumberedEdit.h
    src/LineNumberedEdit.cpp
    src/ThemedSvgIconEngine.h
    src/ThemedSvgIconEngine.cpp
    src/PlotDialog.h
    src/PlotDialog.cpp
    src/qcustomplot.cpp
    src/qcustomplot.h
    resources/resources.qrc
)

install(TARGETS ${PROJECT_NAME}
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE)
  install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/${APP_ID}.desktop"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications"
  )

  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/${APP_ID}.png"
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/256x256/apps
  )
endif()

set(DEPLOY_OPTIONS "")
if(WIN32)
    set(DEPLOY_OPTIONS
        --no-translations
        --no-opengl-sw                # Removes opengl32sw.dll
        --no-system-dxc-compiler      # Removes dxcompiler.dll & dxil.dll
        --no-compiler-runtime         # Removes vc_redist.x64.exe
    )

    # Automatically runs windeployqt during installation
    qt_generate_deploy_app_script(
        TARGET QtCalc
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
        DEPLOY_TOOL_OPTIONS ${DEPLOY_OPTIONS}
    )

    install(SCRIPT ${deploy_script})
endif()

# Optional: Bundle the MSVC runtime DLLs directly into the folder
include(InstallRequiredSystemLibraries)

# Optional: Enable CPack to generate a ZIP or NSIS installer
set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}")

if(WIN32)
    set(CPACK_GENERATOR "ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
else()
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)

target_link_libraries(QtCalc PRIVATE Qt6::Widgets Qt6::Svg Qt6::PrintSupport QtCalcCore)

target_include_directories(QtCalc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)

if(WIN32)
    file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/windows/${PROJECT_NAME}.ico" QTCALC_ICON_PATH)
    configure_file(
        resources/windows/QtCalc.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/QtCalc.rc"
        @ONLY
    )

    set_source_files_properties(
      "${CMAKE_CURRENT_BINARY_DIR}/QtCalc.rc"
      PROPERTIES OBJECT_DEPENDS "${QTCALC_ICON_PATH}"
    )

    target_sources(QtCalc PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/QtCalc.rc")

    # Locate windeployqt next to Qt's qmake/moc binaries
    get_target_property(_qmake_executable Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET QtCalc POST_BUILD
            COMMAND "$<$<CONFIG:Release>:${WINDEPLOYQT_EXECUTABLE}>"
                    "$<$<CONFIG:Release>:--no-compiler-runtime>"
                    "$<$<CONFIG:Release>:--no-translations>"
                    "$<$<CONFIG:Release>:$<TARGET_FILE:QtCalc>>"
            COMMENT "Deploying Qt6 runtime dependencies for Release build..."
        )
    endif()
endif()

# Tests
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    qt_add_executable(TestEvaluator
        tests/TestEvaluator.cpp
    )

    target_link_libraries(TestEvaluator PRIVATE
        Qt6::Core
        Qt6::Test
        QtCalcCore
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
        src/EditorSettings.h
        src/EditorSettings.cpp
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
        src/AboutDialog.h
        src/AboutDialog.cpp
        "${CMAKE_CURRENT_BINARY_DIR}/AppMetadata.h"
        src/SettingsDialog.h
        src/SettingsDialog.cpp
        src/EditorSettings.h
        src/EditorSettings.cpp
        src/LineNumberedEdit.h
        src/LineNumberedEdit.cpp
        src/VariablesDialog.h
        src/VariablesDialog.cpp
        src/FunctionsDialog.h
        src/FunctionsDialog.cpp
        src/HelpDialog.h
        src/HelpDialog.cpp
        src/ThemedSvgIconEngine.h
        src/ThemedSvgIconEngine.cpp
        src/PlotDialog.h
        src/PlotDialog.cpp
        src/qcustomplot.cpp
        src/qcustomplot.h
        resources/resources.qrc
    )

    target_link_libraries(TestMainWindow PRIVATE
        Qt6::Widgets
        Qt6::Svg
        Qt6::PrintSupport
        Qt6::Test
        QtCalcCore
    )

    target_include_directories(TestMainWindow PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_BINARY_DIR}
    )

    add_test(
        NAME MainWindowTest
        COMMAND TestMainWindow
    )

    set_tests_properties(MainWindowTest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    qt_add_translations(TARGETS QtCalc TestMainWindow
        TS_FILES translations/qtcalc_et.ts
        RESOURCE_PREFIX "/i18n"
    )
else()
    qt_add_translations(TARGETS QtCalc
        TS_FILES translations/qtcalc_et.ts
        RESOURCE_PREFIX "/i18n"
    )
endif()
