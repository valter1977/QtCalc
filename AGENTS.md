# QtCalc Agent Instructions

QtCalc is a C++17 desktop calculator built with Qt 6 Widgets, CMake, and Ninja. Keep new code portable across Linux, Windows, and macOS. The repository provides presets for Linux and Windows.

## Directories, Files and Targets

- `QtCalcCore` — Static library for the lexer, parser, evaluator, variable store, function registry, and script engine. Keep calculator logic here and preserve its Qt Core-only dependency.
- `QtCalc` — Widgets application. Owns the main window, dialogs, editor widgets, and SVG icon handling. Links Qt Widgets, Qt Svg, and `QtCalcCore`. Use Widgets for new UI.
- `src/` — `QtCalc` and `QtCalcCore` source files
- `tests/` — Qt Test sources. Executable definitions and CTest registrations live in the root `CMakeLists.txt`.
- `resources/` — Application assets, including icons, images, HTML pages, help documentation, stylesheets, and other non-source files. Resources may be embedded via `.qrc` or distributed as external files.
- `resources/resources.qrc` — Manifest for embedded assets. When adding or renaming an asset, check its entry and the `:/...` path used by callers.
- `resources/help.html` — User-facing help file that describes the concept and usage of the program. Do not make changes.

## Build & Verify
Run commands from the repository root.

### IDE / Visual Studio Agents
- If running inside an IDE with native CMake integration (such as Visual Studio), prefer the IDE's built-in **Build** and **Test Explorer / CTest** tools first.
- If using terminal commands on Windows and `cmake` or `cl.exe` is not on `PATH`, locate an existing configured build directory under `build/` (e.g., `build/windows-msvc-debug`) or initialize the Visual Studio Developer environment before invoking CLI tools.

### Command-Line Workflow (Presets)
Use the active platform preset (`linux-debug` on Linux, `windows-msvc-debug` on Windows):
- **Configure:** `cmake --preset <preset>`
- **Build:** `cmake --build --preset <preset>`
- **Test:** `ctest --preset <preset>`

*(Note: Ninja automatically parallelizes builds across all CPU cores. Do not re-configure manually without `--preset` or `-G Ninja`.)*

## Testing Guidelines
- Use Qt Test for unit testing. Add new test cases to an existing test executable when appropriate.
- When adding a test executable, define it in `CMakeLists.txt` and register it with CTest using `add_test()`.
- Keep all test-related CMake configuration inside `if(BUILD_TESTING)`. Configure every Qt test to run with `QT_QPA_PLATFORM=offscreen` through CTest.

## Qt 6 & Widgets Conventions
- **UI framework.** Use Qt Widgets for all application UI. Keep QML and Qt Quick dependencies out of the project.
- **Ownership.** Prefer local variables and value members when their lifetimes fit. For dynamically allocated widgets and layouts, use Qt parent ownership or a Qt API that takes ownership. Use `std::unique_ptr` for objects that need a single C++ owner. Give each object one owner.
- **Signals and slots.** Use typed connections, such as `connect(sender, &Sender::signal, receiver, &Receiver::slot)`. For a lambda, supply a context object whose lifetime governs the connection. Avoid the legacy `SIGNAL()` and `SLOT()` macros.
- **Strings.** Use `tr("...")` for translatable UI text. For fixed `QString` values, use `QStringLiteral("...")` or, if the project's minimum Qt version is 6.4 or later, `u"..."_s`. Keep `using namespace Qt::StringLiterals;` out of header scope.
- **Containers.** Prefer `QList<T>` for new code that needs a Qt dynamic array. Leave existing `QVector<T>` uses alone unless the surrounding code needs a change.
- **Qt 6 APIs.** Use `QRegularExpression` for regular expressions, `QStringDecoder` and `QStringEncoder` for supported text encodings, and `QScreen` for screen information. When querying the screen that contains a widget, use `widget->screen()`.
- **Headers.** Forward-declare types in headers when a declaration is sufficient. Include the defining header when C++ or Qt's meta-object compiler (`moc`) needs the complete type.

## Cross-Platform Guardrails (Critical)
- **Platform APIs.** Use `QFile`, `QDir`, `QStandardPaths`, `QProcess`, or `std::filesystem` where applicable. Keep POSIX-specific headers such as `<unistd.h>` and `<sys/...>`, and the calls that depend on them, inside `#ifdef Q_OS_LINUX` blocks.
- **Paths.** Build paths with `QDir::filePath()` or `std::filesystem::path` and its `/` operator. Avoid joining path components with literal `/` or `\` separators.
- **CMake portability.** Keep `CMakeLists.txt` cross-platform. Guard GNU-style compiler flags with `if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")`.

## Agent Workflow Rules
- **Verify changes.** After changing C++ code, tests, or CMake files, build with the platform’s Debug preset and run the complete CTest suite. Reconfigure first on a fresh checkout or after changing the build configuration. Follow the configure, build, and test commands documented above.
- **Resolve and report.** Fix build errors, warnings, and test failures introduced by the change. Report any remaining failures or checks you could not complete, and explain why.
- **Keep diffs focused.** Edit only the files needed for the requested change. Preserve unrelated formatting.
- **Check project configuration.** Consult the relevant `CMakeLists.txt` for Qt modules and C++ standard requirements. Check existing headers for custom widget declarations.
- **Temporary diagnostics.** For disposable debugging files, create a unique directory under the system temporary directory or the active build directory. Keep these files out of the source tree and commits. Clean up only files or directories created for the current investigation. If a log is useful for diagnosing an unresolved failure, keep it and report its path.

## Code Formatting
- **Line endings.** Use Unix line endings (`LF`) for all source files. Only use `CRLF` for Windows-specific scripts.
Follow the indentation, charset, and trailing-newline rules defined in `.editorconfig`. When modifying existing files,
preserve `LF` line endings. Never introduce mixed `CRLF`/`LF` endings.
- **Comments.** Only comment non-obvious steps in complex algorithms and workarounds. Do not remove existing comments
explaining hacks, performance optimizations, code organization, or known bugs unless you are removing the underlying issue.
