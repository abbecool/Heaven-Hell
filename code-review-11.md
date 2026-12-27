# Code review of motor extraction through #18

Reviewed [#11](https://github.com/abbecool/Heaven-Hell/issues/11) and the acceptance criteria for #12–#18 on `integration/motor-11`, ending at `e68b02a`. The two independent reviews cover the committed changes including merges and fixes. Findings describe what remains at that revision.

## Coverage

The [20 commits since the required reference](https://github.com/abbecool/Heaven-Hell/compare/58591c7c55f6...e68b02a) include the planning commit `5c6ce14`, which changed documentation only. The implementation comparison starts there. Untracked files were excluded.

| Scope | Commits including merges |
|---|---|
| [#12 Embedded library](https://github.com/abbecool/Heaven-Hell/issues/12) | `92c58c3`, `ffb8e4b` |
| [#13 ECS](https://github.com/abbecool/Heaven-Hell/issues/13) | `1dfc431`, `f9913c0` |
| [#14 Window and input](https://github.com/abbecool/Heaven-Hell/issues/14) | `5273c0d`, `209a1d2` |
| [#15 Rendering](https://github.com/abbecool/Heaven-Hell/issues/15) | `7f808a2`, `771c3fb`, `dbf8923` |
| [#16 Audio](https://github.com/abbecool/Heaven-Hell/issues/16) | `9898f54`, `6862542` |
| [#17 Physics and contacts](https://github.com/abbecool/Heaven-Hell/issues/17) | `ab2e041`, `6b15f40`, `1c6baec` |
| [#18 Scenes and review fixes](https://github.com/abbecool/Heaven-Hell/issues/18) | `a8b5afd`, `9b6fac3`, `b6fb132`, `e68b02a` |
| Separate OpenCode configuration | `272a6c4` |

The Windows Ninja debug build succeeded and all 9 CTest suites passed. Each top-level public motor header also passed a standalone C++20 syntax check with UCRT64 GCC. These checks used the existing build tree. No interactive gameplay, renderer comparison, audio playback, save compatibility, Linux or packaging checks were performed. Later lifecycle, standalone and cutover milestones are outside this review.

## Standards

### Documented concerns

1. **Medium · Public renderer constructors expose SDL.** The [engine split plan](docs/EngineGameSplit.md#L52-L53) says to hide backend types. Both [SDLRenderBackend](motor/include/motor/SDLRenderBackend.hpp#L27) and [OpenGLRenderBackend](motor/include/motor/OpenGLRenderBackend.hpp#L53) require `SDL_Window*`. The [Game adapter](src/core/SDLPlatform.cpp#L29) casts an opaque handle back to SDL. Let motor construct the selected renderer from a `Window&` and `RenderDriver`, keeping the conversion private.

2. **Medium · Owning raw handles leave a gap in exception safety.** The [ownership convention](docs/superpowers/plans/2026-09-21-project-structure-and-standards.md#L807) reserves raw pointers for observers. [Audio](motor/include/motor/Audio.hpp#L14-L17) and [Window](motor/include/motor/Window.hpp#L24) own raw handles. Normal destruction releases them, but if insertion into the map throws after [loading a new sound](motor/src/Audio.cpp#L118-L130), the new handle has no owner to release it. Wrap acquired resources immediately in RAII handles with matching deleters. Preserve track, audio, mixer and subsystem teardown order.

3. **Low · Components relies on indirect includes.** The [header convention](docs/superpowers/plans/2026-09-21-project-structure-and-standards.md#L809) requires direct includes. [Components.hpp](motor/include/motor/Components.hpp#L13) uses `uint8_t`, `std::invalid_argument` and `std::vector` at lines 13, 75 and 111. It compiles today through other headers. Include `<cstdint>`, `<stdexcept>` and `<vector>` directly and qualify `std::uint8_t`.

### Judgment calls

4. **Possible Duplicated Code · View setup.** [Scene.cpp](src/scenes/Scene.cpp#L224-L253) calls `setWorldView(worldRenderView())` and recomputes the view for [presentation](motor/include/motor/Presentation.hpp#L16), which calls `renderer.setWorldView(view)`. Set it once per path. Keep the view available to collision and grid drawing when textures are disabled.

5. **Possible Duplicated Code · Audio loading.** [Audio.cpp](motor/src/Audio.cpp#L86-L156) repeats lookup and error handling around `m_audio.at(name)` and `m_music.at(name)`. Both loaders repeat `MIX_LoadAudio(m_mixer, path.c_str(), true)`. Share the lookup and acquisition helpers while keeping track invalidation specific to music.

## Spec

### Medium · #17 forces solid resolution before the Game can choose a response

> #11 — Keep solid and trigger responses in the Game.

[Collisions::step](motor/src/Collisions.cpp#L341-L344) calls `resolveBodyCollision` before reporting a solid contact. Even a Game that just records contacts can have its bodies displaced and inward velocity removed. The [existing ECS test](tests/ecs/test_ecs.cpp#L563-L577) expects the actor to have moved to x = −4 by the time the callback starts. This explains why the suite passes despite the restriction.

Keep the resolution primitive in motor. Invoke it for non-trigger contacts in [Heaven-Hell’s callback](src/physics/CollisionManager.cpp#L171-L177) immediately before solid dispatch. Preserve synchronous processing so each response affects later contacts. Verify that an observation-only callback leaves position and velocity unchanged, then explicitly resolve in the existing trigger-before-solid case and retain its order and position assertions.

### Medium · #14 leaks SDL into renderer creation

> #14 — Keep SDL details internal.

[Game.cpp](src/core/Game.cpp#L24) needs a native SDL window for both renderer choices. [SDLPlatform.cpp](src/core/SDLPlatform.cpp#L15-L30) performs the conversion and calls SDL for icon and position changes. A consumer using motor’s own window and renderers still needs to know the native type. Accept `motor::Window&` for renderer creation and expose window operations through motor. Keep the icon path and position choices in the Game. Verify that a consumer can create either renderer without naming SDL types.

### Integration follow-up · #11 still owns an outstanding camera requirement

> #11 — motor owns the SDL and OpenGL renderers, 2D camera and projection

[RenderView](motor/include/motor/RenderTypes.hpp#L32) supplies projection as requested by #15. The [Game build](CMakeLists.txt#L73) still owns [camera movement, shake, zoom and pan](src/physics/Camera.cpp#L23-L188). A second Game cannot reuse those facilities through motor alone. Extract reusable camera state and operations during integration, leaving level constraints and gameplay decisions with Heaven-Hell. This is a parent milestone follow-up.

**Scope note.** #11 asks to “consider unrelated improvements separately.” The OpenCode changes in `272a6c4` are already isolated in their own commit. No additional finding is counted for them.

**Summary** — Standards has 5 findings (3 documented concerns and 2 judgment calls), led by public SDL coupling. Spec has 3 findings (2 current gaps and 1 integration follow-up), led by mandatory solid resolution.

