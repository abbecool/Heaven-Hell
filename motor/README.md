# motor

motor is a C++20 engine library. The directory can be built on its own or
included by a Game with `add_subdirectory`; the consuming Game owns `main()`
and decides how its loop updates input, simulation and drawing.

## Prerequisites

Use CMake 3.15 or newer and a C++20 compiler. The windowed example and the
window and renderer parts of motor require SDL3 3.4.0 or newer, plus
SDL3_image and SDL3_ttf CMake packages. Audio builds require SDL3 and
SDL3_mixer. The standalone example is enabled by default and requires both
window and audio builds. On Windows, this repository uses the MSYS2 UCRT64
packages listed in the top-level README.

## Build motor by itself

From a clone of this repository, configure and build the `motor` directory:

```bash
cmake -S motor -B build/motor -DCMAKE_BUILD_TYPE=Debug
cmake --build build/motor
(cd build/motor && ctest --output-on-failure)
```

```powershell
cmake -S motor -B build/motor -DCMAKE_BUILD_TYPE=Debug
cmake --build build/motor
Push-Location build/motor
ctest --output-on-failure
Pop-Location
```

When configured as the source directory, CMake enables motor's core test and
the `motor_minimal_game` example. The example creates a window with a small
sprite; hold WASD or the arrow keys to move it. Its source and sprite are in
`motor/examples/`, and CMake copies the sprite beside the executable. Start
the example with the build directory as its working directory so its relative
`assets/player.png` path resolves correctly:

```bash
(cd build/motor && ./motor_minimal_game)
```

```powershell
Push-Location build/motor
.\motor_minimal_game.exe
Pop-Location
```

For only the platform-independent library and test, SDL packages are not
needed:

```bash
cmake -S motor -B build/motor-core \
  -DMOTOR_BUILD_WINDOW=OFF -DMOTOR_BUILD_AUDIO=OFF \
  -DMOTOR_BUILD_EXAMPLE=OFF
cmake --build build/motor-core
(cd build/motor-core && ctest --output-on-failure)
```

```powershell
cmake -S motor -B build/motor-core `
  -DMOTOR_BUILD_WINDOW=OFF -DMOTOR_BUILD_AUDIO=OFF `
  -DMOTOR_BUILD_EXAMPLE=OFF
cmake --build build/motor-core
Push-Location build/motor-core
ctest --output-on-failure
Pop-Location
```

## Start a Game with motor

Keep the Game's rules, assets, components and entry point in its own project.
Add motor as a source dependency and link the Game executable to the `motor`
target:

```cmake
add_subdirectory(external/motor)
add_executable(my_game src/main.cpp)
target_link_libraries(my_game PRIVATE motor)
```

Because motor is a static library target, building `my_game` builds the needed
motor sources as part of the same CMake build. The example shows the public
entry points together: construct `motor::Engine`, create a `motor::ECS<>`,
read `engine.window().pollEvent()`, update Game-defined bindings and ECS data,
then call `engine.beginFrame()`, use `motor::renderEcsPresentation()` and call
`engine.endFrame()`. A Game does not need `motor::SceneManager` or physics to
use those facilities. Tests and the example are enabled by default only when
`motor/` itself is the CMake source directory; a Game adding motor as a
subdirectory builds neither unless it opts in.
