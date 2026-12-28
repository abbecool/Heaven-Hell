# Heaven-Hell

Heaven-Hell is currently a top-down RPG built in C++20. motor provides the SDL3
window and platform services plus SDL and OpenGL render backends behind
`motor::RenderBackend`. The game explicitly selects OpenGL in
`src/core/Game.cpp` when it constructs `motor::Engine`.

![Gameplay](docs/gameplay.png)

## Current Architecture

- `motor/include/motor` contains the public engine headers, including ECS
  storage, shared components, math, and the rendering and input interfaces.
- `motor/src` implements the window, input polling, frame timing, audio,
  image loading, SDL and OpenGL renderers, physics, and collision detection.
- `src/core` owns the game loop, engine settings, and scene transitions.
- `src/assets` loads the game's asset catalog through motor.
- `src/ecs` defines game components and specializes the ECS for 2D.
- `src/scenes` handles gameplay, the editor, and scene-specific input bindings.
- `src/physics` handles camera behavior, level loading, and collision responses.
- `src/story` manages story progression, quests, events, and saves.

![Gameplay](docs/main_menu.png)

## Developer Setup

### Checkout and Update motor

For a new checkout, initialize motor with the rest of the repository:

```sh
git clone --recurse-submodules https://github.com/abbecool/Heaven-Hell.git
```

For an existing clone, initialize or refresh the pinned motor checkout with:

```sh
git submodule update --init --recursive
```

The game build compiles the pinned motor sources as part of the existing CMake
workflow. No separate motor build or installation is needed.

To update Heaven-Hell to a published motor revision, fetch and check out that
revision inside the submodule, then record its pointer in the Game repository:

```sh
git -C motor fetch origin
git -C motor checkout SHA
git add motor
git commit -m "Update motor pin"
```

Replace `SHA` with the full published motor commit ID.

When developing motor alongside Heaven-Hell, make and publish the engine
change from `motor/` first. Then update and commit the submodule pointer from
the Heaven-Hell root. Each repository has its own commit history and remote.

### Windows Setup with MSYS2

Install MSYS2 from:

```text
https://github.com/msys2/msys2-installer/releases
```

Use the **MSYS2 UCRT64** terminal. This project is set up for the UCRT64 MinGW
toolchain.

Update MSYS2:

```sh
pacman -Syu
```

If MSYS2 asks you to close the terminal after updating, close it, open
**MSYS2 UCRT64** again, and run:

```sh
pacman -Syu
```

Install the compiler, CMake, Ninja, and debugger:

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-gdb
```

Install SDL3 3.4.0 or newer and the SDL3 extension libraries:

```sh
pacman -S mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-sdl3-image mingw-w64-ucrt-x86_64-sdl3-mixer mingw-w64-ucrt-x86_64-sdl3-ttf
```

These packages install Windows tools and libraries into:

```text
C:/msys64/ucrt64
```

The main tools should be:

```text
C:/msys64/ucrt64/bin/g++.exe
C:/msys64/ucrt64/bin/cmake.exe
C:/msys64/ucrt64/bin/ninja.exe
C:/msys64/ucrt64/bin/gdb.exe
```

When MSYS2 is ready, open the repository in VS Code, select a launch
configuration, and press F5. VS Code will configure CMake, build the project,
and run the game.

## Formatting and Static Analysis

Use **Terminal > Run Task** in VS Code:

| Task | Action |
| --- | --- |
| `clang-format: current file` | Format the saved, active C/C++ file in place. |
| `clang-format: check project` | Report formatting differences without editing files. |
| `clang-format: format project` | Format all first-party C/C++ sources and headers in place. |
| `cppcheck: project` | Configure the debug preset, then analyze its compilation database. |

Save files before running these tasks: the tools read the files on disk.
Formatting uses `.clang-format`: four spaces, Allman braces, an 80-column
limit, `Type*`/`Type&` alignment, and preserved include order. The check task
reports the first formatting diagnostic per file in the Problems panel and
exits with code 1 when changes are needed. The formatting tasks apply those
changes; review the resulting diff before committing.

The shared `scripts/format-code.ps1` runner limits all formatting tasks to
`src/` and `tests/`, excludes `src/external/`, and skips symbolic links.
The current-file task rejects excluded files as well. `.clang-format-ignore`
also applies these directory exclusions to direct clang-format invocations
(requires a modern clang-format with ignore-file support).
Vendored dependencies live outside the formatting allowlist. The nlohmann
JSON header is in `motor/include/nlohmann/`, and GLAD and the Khronos headers
are in `motor/third_party/glad/`. Build outputs, packaged copies, and `.venv/`
are also outside the allowlist.

Cppcheck uses C++20 and the debug compilation database's include paths and
defines. It checks compiled project sources and their included headers,
including the test targets. External source files are excluded; diagnostics
from vendored headers are suppressed, though those headers must still be
read to understand project code. Warning, style, performance, and portability
checks are enabled. Findings appear as warnings in Problems with Cppcheck's
original severity and diagnostic ID in the message; findings cause exit code 1.
Review findings before treating them as confirmed bugs.

On Windows, install LLVM and Cppcheck at the paths used by `.vscode/tasks.json`:

- `C:/Program Files/LLVM/bin/clang-format.exe`
- `C:/Program Files/Cppcheck/cppcheck.exe`

Adjust the task paths if installed elsewhere. Formatting uses built-in
Windows PowerShell. On Linux, the formatting tasks require PowerShell 7
(`pwsh`) and `clang-format` on `PATH`; analysis requires `cppcheck` on `PATH`.
No VS Code extension is required for these tasks.

## Windows Manual Build

The VS Code tasks and package script use CMake presets. Windows presets use
Ninja build trees under `build/Windows/Ninja`.

PowerShell:

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
```

Debug:

```powershell
C:/msys64/ucrt64/bin/cmake.exe --preset windows-ninja-debug
C:/msys64/ucrt64/bin/cmake.exe --build --preset windows-ninja-debug
```

Release:

```powershell
C:/msys64/ucrt64/bin/cmake.exe --preset windows-ninja-release
C:/msys64/ucrt64/bin/cmake.exe --build --preset windows-ninja-release
```

The Windows executable is created at:

```text
run/Debug/heavenhell.exe
run/Release/heavenhell.exe
```

## Windows Release Package

To create a Windows release zip, run the package script from PowerShell:

```powershell
.\scripts\package-release.ps1
```

By default, the script uses the MSYS2 UCRT64 tools from
`C:/msys64/ucrt64/bin`, builds the `Release` configuration, copies the game
executable, assets, config files, and runtime DLL dependencies, then creates:

```text
dist/HeavenHell-<version>-win64.zip
```

The package version comes from `version.txt`.

If MSYS2 is installed somewhere else, pass the MinGW/UCRT64 `bin` directory:

```powershell
.\scripts\package-release.ps1 -MingwBin "D:/msys64/ucrt64/bin"
```

To package an existing build without rebuilding first:

```powershell
.\scripts\package-release.ps1 -SkipBuild
```

## Tests

The menu's **New Game** starts from the initial story and world state, even if
a save exists. **Continue** loads the saved player and host, quest progress,
and supported world changes. Saves are stored in the user data directory:
`%LOCALAPPDATA%/HeavenHell/save.json` on Windows and
`$XDG_DATA_HOME/heavenhell/save.json` (or
`~/.local/share/heavenhell/save.json`) on Linux. The
`config_files/game_save.json` file is a legacy sample, not the active save.
The snapshot's scope and quest event rules are documented in
[docs/QuestAndSaveState.md](docs/QuestAndSaveState.md).

Configure and build the debug preset, then run CTest:

```powershell
C:/msys64/ucrt64/bin/cmake.exe --preset windows-ninja-debug
C:/msys64/ucrt64/bin/cmake.exe --build --preset windows-ninja-debug
C:/msys64/ucrt64/bin/ctest.exe --preset windows-ninja-debug --output-on-failure
```

CTest registers one entry per test suite. Each suite runs all of its internal
cases and reports the failing case by name. The eight suites cover `Vec2`,
`RandomArray`, `SpriteDefinition`, ECS/component pools, `RenderView`,
`StoryManager`, world layouts, and the entity catalog.

## Linux Setup

Linux support exists in the CMake and VS Code setup, but the current day-to-day
workflow is Windows/MSYS2/Ninja.

Install a C++ compiler, CMake, GDB, and the SDL3 development packages.

On Arch Linux:

```sh
sudo pacman -S gcc cmake gdb sdl3 sdl3_image sdl3_mixer sdl3_ttf
```

On Debian/Ubuntu, package names may vary depending on distro version:

```sh
sudo apt install build-essential cmake gdb libsdl3-dev libsdl3-image-dev libsdl3-mixer-dev libsdl3-ttf-dev
```

Manual build:

```sh
cmake --preset linux-debug
cmake --build --preset linux-debug
```

```sh
cmake --preset linux-release
cmake --build --preset linux-release
```

The Linux executable is created at:

```text
run/Debug/heavenhell
run/Release/heavenhell
```

### Linux Release Package

With Python 3.10+, CMake 3.25+, a C++ compiler, and the SDL3 development
libraries installed, run from the repository root:

```sh
python3 scripts/package-release.py
```

The script builds `linux-release` and creates
`dist/HeavenHell-<version>-linux-<architecture>.tar.gz`. It bundles the
executable, configured runtime assets, config files, and shared-library
dependencies reported by `ldd`. Extract the archive and run `./play.sh`
inside the extracted directory; the launcher sets the asset working directory
and bundled library search path.

To package an existing trusted Release build without rebuilding:

```sh
python3 scripts/package-release.py --skip-build
```

Use `--output-dir PATH` to change the archive destination. An existing archive
with the same name is replaced only after packaging succeeds.

This is a native Linux package, not a cross-platform or universal AppImage.
Players need the same CPU architecture and a compatible Linux system (ideally
the same distribution/version or newer). glibc and graphics-stack libraries
are deliberately not bundled; the host needs a graphical session and OpenGL
drivers. Libraries/plugins loaded dynamically rather than linked may require
additional host packages. Build on the oldest distribution you intend to support.

### Core-only build

The platform-independent core and all tests can be built on a Linux machine
without SDL installed:

```sh
cmake --preset linux-core-debug
cmake --build --preset linux-core-debug
ctest --preset linux-core-debug
```

The equivalent sanitizer build is:

```sh
cmake --preset linux-core-sanitize
cmake --build --preset linux-core-sanitize
ctest --preset linux-core-sanitize
```

`HEAVENHELL_STRICT_CONVERSIONS=ON` enables the additional `-Wconversion` and
`-Wsign-conversion` audit warnings for GCC and Clang.

## Current Backend Notes

- Heaven-Hell selects its renderer in the `motor::EngineConfig` passed from
  `src/core/Game.cpp`: it currently sets `motor::RenderDriver::OpenGL`.
- motor's `EngineConfig` default is `motor::RenderDriver::SDLRenderer`. To use
  the SDL renderer in Heaven-Hell, change that Game configuration to
  `motor::RenderDriver::SDLRenderer`.
- `motor::Engine` constructs and owns the SDL window and the selected render
  backend. `motor::Window` owns the native SDL window; the OpenGL backend creates
  and owns its graphics context.
- The SDL backend is useful as a compatibility/reference renderer.
- The OpenGL backend supports batched textured sprites, filled/drawn
  rectangles, and text through glyph atlases.
- Scenes provide camera state through `RenderView` and submit world-space draw
  commands. The SDL backend converts those commands on the CPU; the OpenGL
  backend uses a world projection matrix. See
  [docs/WorldSpaceRendering.md](docs/WorldSpaceRendering.md).

See [docs/BackendSetupRoadmap.md](docs/BackendSetupRoadmap.md) for background on
the backend setup. Some of its status and priorities predate the current build
and quest/save work; use the code and current documentation for present behavior.
