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

## Independent review follow-up

After this record was first committed, the independent Astra 6.3 Low review of `fb625efb184443d0e572b9d6c8779c7d2630e7d4` reported **Standards: 0 actionable findings; Spec: 0 actionable findings**. The reviewer independently verified the same recursive clone and `motor` pin, all 9 core CTest suites, and all 6 packaging unit tests. In a separate Linux environment with SDL 3.4.22, SDL_mixer 3.2.0, SDL_image 3.4.0, and SDL_ttf 3.2.2, it also:

- Built the full Linux debug Game.
- Used the Linux packaging function with that debug executable, extracted the result outside the checkout, and launched it under Xvfb with the default OpenGL renderer and dummy audio.
- Reached the menu and New Game, then observed the character move right after pressing D.
- Confirmed Game and motor implementation files matched the verified internal candidate `ad77770fad94cda1221397eba30bb58f45b9ae5d`, and that baseline `58591c7c55f6` assets, configuration, and packaging scripts matched.

This is independent reviewer evidence, not a rerun in the original Debian environment: that environment still lacks SDL3 development files, so its full `linux-debug` configure remains blocked as noted above. The follow-up did not include a live three-way gameplay comparison, a normal Linux release build, audio validation, or native Windows build/package/launch checks. Native Windows acceptance remains pending as explicitly deferred; no result is claimed for those checks.
