# Project Instructions

## Overview
- This is a cross-platform desktop calculator app built with **C++17/20** and **Qt 6 (Qt Widgets)** using **CMake** and **Ninja**.
- User enters expressions (or a whole script) in the input area whereas numerical results are returned in the output area.
- Currently developed and built on **Linux** (ensure all new code remains portable across Windows, macOS, and Linux).

## Build & Verification Commands
Always build after modifying C++ or CMake files:
- **Configure (if `build/` is missing):** `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`
- **Build:** `cmake --build build`
Run tests if any are available:
- **Test (if tests are configured):** `ctest --test-dir build --output-on-failure`

*(Note: Ninja automatically parallelizes builds across all CPU cores. Do not re-run `cmake -B build` without `-G Ninja`.)*

## Architecture & Directory Layout
- `src/` — Application source and headers (`.cpp`, `.h`)
- `ui/` — Qt Designer `.ui` files and `.qrc` resource files
- `resources/` — Application assets, including icons, images, HTML pages, help documentation, stylesheets, and other non-source files. Resources may be embedded via `.qrc` or distributed as external files.
- `tests/` — Unit tests (Qt Test / GoogleTest)
- `CMakeLists.txt` — Root build configuration (uses `find_package(Qt6 REQUIRED COMPONENTS Widgets ...)`)

## Testing Guidelines
- Use Qt Test for unit testing.
- When creating a new test, add the corresponding test executable and `add_test()` entry to `CMakeLists.txt`.
- Ensure every Qt test is configured to run with `QT_QPA_PLATFORM=offscreen` through CTest.
- Keep all test-related CMake configuration inside the `if(BUILD_TESTING)` block.
- After modifying tests or CMake configuration, reconfigure, build, and run the complete test suite.

## Qt 6 & Widgets Conventions
- **UI Framework:** Use **Qt Widgets** (`QMainWindow`, `QDialog`, `QWidget`, `QLayout`) only. Do not introduce QML or Qt Quick dependencies.
- **Memory & Ownership:** Rely on `QObject` parent-child ownership for widgets/layouts, and `std::unique_ptr` / RAII for non-`QObject` data. Avoid raw `new`/`delete` without explicit parent ownership.
- **Signals & Slots:** Always use compile-time function pointer syntax (`connect(sender, &Sender::signal, receiver, &Receiver::slot)`). Never use legacy `SIGNAL()` / `SLOT()` string macros.
- **Qt 6 APIs & Strings:**
  - Use `using namespace Qt::StringLiterals;` with `u"..."_s` (or `QStringLiteral`) for string literals.
  - Use `QList` (which is now the unified dynamic array in Qt 6) instead of `QVector`.
  - Avoid removed/deprecated Qt 5 classes (`QRegExp`, `QTextCodec`, `QDesktopWidget`). Use `QRegularExpression` and `QScreen` instead.
- **Headers:** Prefer forward declarations in `.h` files to minimize `moc` and Ninja rebuild times.

## Cross-Platform Guardrails (Critical)
- **No Linux-only APIs:** Never include `<unistd.h>`, `<sys/...>`, or POSIX calls outside guarded `#ifdef Q_OS_LINUX` blocks. Use `QFile`, `QDir`, `QStandardPaths`, `QProcess`, and `std::filesystem`.
- **Paths:** Never hardcode `/` or `\` separators; use `QDir` or `std::filesystem::path`.
- **CMake Portability:** Keep `CMakeLists.txt` cross-platform; guard GCC/Clang-specific compiler flags with `if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")`.

## Agent Workflow Rules
- **Verify builds:** Never conclude a task with uncompiled C++ or CMake changes. Run `cmake --build build` and fix any compiler warnings or errors.
- **Minimal diffs:** Edit only the files necessary for the requested change. Do not reformat unrelated files.
- **Missing context:** Inspect `CMakeLists.txt` or existing headers before assuming Qt modules, custom widget classes, or C++ standard versions.
