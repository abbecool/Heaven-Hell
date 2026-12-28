# Motor extraction verification record

## Tested revisions

- Pre-extraction reference: `58591c7c55f6a186c23351f8c1a136547edfd83e`.
- Verified internal-engine Game revision: `ad77770fad94cda1221397eba30bb58f45b9ae5d`.
- Integrated Game revision tested from one fresh recursive clone: `dbef3ca923b102eb770a1b8a2c38ad3fba0f6861`.
- Required `motor` submodule pin: `70c050f6c313a55294936a6ca4e2c93466d09d89`.

The local `C:\repos\Spelmotor` checkout was clean at the same `70c050f6` revision. The fresh Heaven-Hell clone was created with `--recurse-submodules`, checked out at the exact requested Game SHA, and confirmed with `git submodule status`. It was relocated under this checkout's generated `build/` directory because MSYS2's linker could not open output paths containing the accented Windows profile directory. This was the only fresh clone used. The release archive was extracted to `%TEMP%\HH23-package`, outside both checkouts.

## Native Windows results

Toolchain: MSYS2 UCRT64, GCC 16.1.0, CMake/Ninja Windows presets, SDL 3.4.0+ and SDL extension libraries.

Commands run from the fresh clone, with `C:\msys64\ucrt64\bin` prepended to `PATH`:

```powershell
git clone --recurse-submodules --no-checkout https://github.com/abbecool/Heaven-Hell.git <fresh-clone>
git -C <fresh-clone> checkout dbef3ca923b102eb770a1b8a2c38ad3fba0f6861
git -C <fresh-clone> submodule update --init --recursive
git -C <fresh-clone> rev-parse HEAD
git -C <fresh-clone> submodule status

$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
New-Item -ItemType Directory -Force run/Debug | Out-Null
C:\msys64\ucrt64\bin\cmake.exe --preset windows-ninja-debug
C:\msys64\ucrt64\bin\cmake.exe --build --preset windows-ninja-debug
C:\msys64\ucrt64\bin\ctest.exe --preset windows-ninja-debug --output-on-failure

New-Item -ItemType Directory -Force run/Release | Out-Null
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\package-release.ps1
C:\msys64\ucrt64\bin\ctest.exe --preset windows-ninja-release --output-on-failure
```

The `ExecutionPolicy Bypass` applied only to the child PowerShell process; no machine or user policy was changed.

Results:

- Fresh recursive clone: passed at `dbef3ca923b102eb770a1b8a2c38ad3fba0f6861`.
- `motor` submodule: passed at exactly `70c050f6c313a55294936a6ca4e2c93466d09d89`.
- `windows-ninja-debug` configure and build: passed.
- Debug CTest: 9/9 suites passed.
- `windows-ninja-release` configure/build through `package-release.ps1`: passed.
- Release CTest: 9/9 suites passed.
- Package: `dist/HeavenHell-0.7.0-win64.zip`, 10,770,214 bytes. Extracted package contained 107 files: `heavenhell.exe`, 19 DLLs, 48 runtime asset files, 38 config files, and `README.txt`.
- Package SHA-256: `0C1F99FDE2EEAD32B5298D0DA927ACBB1CF1796CA711BACD0E7A07BD27DEBC59`.
- Launch: passed from `%TEMP%\HH23-package` via File Explorer, which supplied the package directory as the working directory. Reached the menu, started New Game, and moved right with repeated D input; the camera-follow world shifted left as expected.

The Release build emitted GCC 16.1 `-Warray-bounds` warnings while optimizing the existing ECS capacity-growth test. The optimized Release CTest run passed that suite and all eight others. No runtime regression or failing test was observed, so no unrelated source change was made.

### Internal and pre-extraction comparison

From the fresh clone, detached worktrees were created and built with these commands:

```powershell
git worktree add --detach build/issue20-internal ad77770fad94cda1221397eba30bb58f45b9ae5d
git worktree add --detach build/reference-58591 58591c7c55f6a186c23351f8c1a136547edfd83e

# Run in each worktree:
New-Item -ItemType Directory -Force run/Debug | Out-Null
C:\msys64\ucrt64\bin\cmake.exe --preset windows-ninja-debug
C:\msys64\ucrt64\bin\cmake.exe --build --preset windows-ninja-debug
```

Both revisions configured and built, then launched with the default OpenGL renderer. Their Debug run directories were supplemented with the 19 runtime DLLs from the verified release package so the local GUI launch had the same runtime dependencies as the package.

The three Windows runs (baseline, internal, extracted package) showed the same main menu, New Game transition, gameplay layout and sprite presentation. Repeated D input moved the world left under the centered player in each run. No gameplay, visual or movement regression was observed.

Frame timing remains configured at 60 FPS in the Game. The baseline and motor implementations both calculate the displayed FPS from pre-sleep frame work and then sleep to the same target duration. The on-screen estimate varied between captures (roughly 61–143 FPS) and is not the capped presentation rate; the source comparison and gameplay runs showed no timing regression.

Computer loopback recording was unavailable in this model. Abbe manually compared menu music and in-game effects in all three revisions and reported: “They sound the same.” This is recorded as owner-performed audio evidence, not an assistant audio capture.

## Existing Linux and review evidence

The earlier record remains valid: Linux core configure/build passed, core CTest passed 9/9, and the release-packaging unit tests passed 6/6. The independent two-axis review reported zero actionable Standards findings and zero actionable Spec findings. Its separate Linux SDL environment built the full Game and ran a packaged gameplay smoke test. These are carried-forward results; this Windows verification did not rerun Linux work.

## Ticket acceptance summary

| Ticket | Acceptance summary |
| --- | --- |
| #11 | Parent extraction acceptance complete for the requested cutover checks: internal compatibility and fresh-clone integration/package checks passed; the owner also reported matching audio across all three builds. |
| #19 | Lifecycle and frame management built and ran in the internal and integrated revisions. Menu, gameplay transition, frame cap configuration and presentation matched the baseline. |
| #20 | Internal revision `ad77770fad94cda1221397eba30bb58f45b9ae5d` built and launched on Windows. Menu-to-gameplay and rightward movement matched `58591c7c55f6`. |
| #21 | Previously independently reviewed and covered by the earlier standalone/Linux implementation evidence. No native Windows standalone example rerun was required for this cutover check. |
| #22 | Fresh recursive checkout fetched the exact published `motor` pin. Existing Game presets built motor with the Game; no separate motor installation or build was needed. |
| #23 | Fresh clone, Debug and Release CTests, actual Release package with runtime DLLs/assets, extraction outside the clone and gameplay launch all passed. Owner-performed audio comparison reported a match. |

No concrete gameplay regression was found. No Game or motor source fix was needed, and the `motor` pin was not changed. Linux release packaging remains deferred as specified by the parent issue; it is not a remaining Windows cutover check.
