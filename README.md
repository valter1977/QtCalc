# QtCalc

This is a cross-platform desktop calculator, based on C++, [Qt Widgets](https://doc.qt.io/qt-6/qtwidgets-index.html) and
[QCustomPlot](https://www.qcustomplot.com/).
User enters free-form mathematical expressions in the left text area and sees
the numerical results on the right side. It can do some plotting as well.
The program launches extremely fast.

<img alt="screenshot" src="assets/screenshot-1.png" />

The project started as an exercise of agentic coding and Qt/C++, but turned out rather substantive, considering that
only free LLM providers, agents and tools were used (mostly GitHub Copilot in Visual Studio or Zed).

## Developing under Windows

You can use [aqtinstall](https://github.com/miurahr/aqtinstall) to
pull pre-compiled Qt 6 binaries. Install `aqtinstall` using Python's pip
(or download the standalone executable from their GitHub releases):
```powershell
pip install aqtinstall
```

Execute the following command to see the list of available versions:
```powershell
aqt list-qt windows desktop
```

Then install a specific version (this example installs version 6.8.3 into `C:\Qt`):
```powershell
aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O C:\Qt
```

Install [Visual Studio Community](https://visualstudio.microsoft.com/vs/community/).
Add the following folders into the `PATH` environment variable:
```
C:\Qt\6.8.3\msvc2022_64\bin
C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin
C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja
```
Also ensure `QT6_DIR` environment variable points to the MSVC Qt6 installation directory (`C:\Qt\6.8.3\msvc2022_64`).

In Visual Studio, use Git to clone the repository and then open it as a folder
(there is no solution file). On the top toolbar, select **Configure Preset** (such as `windows-msvc-debug`) and **Build Preset** (`QtCalc.exe`).
If CMake generation is successfully finished, run **Build > Build All**.

After moving the project folder, switching Qt version, or other such actions, it may be
necessary to execute **Project > Delete Cache and Reconfigure** first.

For testing, open **Test > Test Explorer**. Once you build the project, **Test Explorer**
automatically populates with test targets.

## Developing under Linux

Install Git:
```bash
sudo apt install git
```
or
```bash
sudo dnf install git
```

Install required build tools and Qt6 development packages. Under Debian:
```bash
sudo apt install build-essential cmake ninja-build clangd qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-declarative-dev libxkbcommon-dev qt6-svg-dev
```

Under Fedora:
```bash
sudo dnf install @c-development @development-tools cmake ninja-build clang-tools-extra qt6-qtbase-devel qt6-qttools-devel qt6-qtdeclarative-devel libxkbcommon-devel qt6-qtsvg-devel cups-devel
```

Being in a suitable folder, clone the repository:
```bash
git clone https://github.com/valter1977/QtCalc
```

Install [Zed](https://zed.dev/), open the cloned repository and Zed terminal panel.

Symlink `compile_commands.json` to the project root so the editor/LSP (`clangd`) can resolve include paths and compiler flags:

```bash
ln -sf build/linux-debug/compile_commands.json .
```

Compile with

```bash
cmake --preset <preset> && cmake --build --preset <preset>
```

where `<preset>` might be `linux-debug` or `linux-release`. Run the application:
```bash
 ./build/<preset>/QtCalc
```

Install:
```bash
sudo cmake --install ./build/linux-release
```

Uinstall:
```bash
sudo xargs rm -vf < ./build/linux-release/install_manifest.txt
```

## Translating

After adding or changing translatable strings, execute `lupdate` through
the command
```bash
cmake --build --preset <preset> --target update_translations
```
to refresh the references and add new messages to the `.ts` files.
Then open the `.ts` file with Qt Linguist to fill in translations for
new or unfinished entries:
```bash
linguist.exe translations\qtcalc_et.ts
```

## Deployment

Build a ready-to-distribute package (in the same folder with the binary executable) with
```bash
cpack --config build/<preset>/CPackConfig.cmake
```
