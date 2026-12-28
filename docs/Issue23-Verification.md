# Issue #23 verification record

Requested integration revision: `77bfd25c11d5940fb4364fdbeac3ddd9609a9401` (`integration/motor-11`).

Fresh recursive clone result:

- Game checkout: `77bfd25c11d5940fb4364fdbeac3ddd9609a9401`.
- `motor` submodule fetched and checked out at `70c050f6c313a55294936a6ca4e2c93466d09d89` (public `abbecool/Spelmotor` main pin).
- Clone completed with `git clone --recurse-submodules --branch integration/motor-11 https://github.com/abbecool/Heaven-Hell.git`.

Checks on the available Debian 13 Linux environment:

- `linux-core-debug` configure and build: passed; compiled the pinned motor and Heaven-Hell core targets.
- `ctest --preset linux-core-debug --output-on-failure`: 9/9 suites passed.
- `python3 -m unittest discover -s tests/scripts -v`: 6/6 release-packaging tests passed.
- The full `linux-debug` consumer preset could not configure because SDL3 development files (`SDL3Config.cmake`/`sdl3-config.cmake`) are not installed. Consequently, the SDL-backed Game build, actual release archive, package launch, and visual/gameplay comparison were not run here.

Deferred acceptance checks: native Windows fresh-clone debug build and CTest; Windows release packaging with runtime DLLs; launch outside the checkout; menu-to-gameplay and movement comparison on the default renderer against baseline `58591c7c55f6` and the verified internal build. These checks were explicitly deferred by the task owner and remain pending. No gameplay or release-launch result is claimed.
