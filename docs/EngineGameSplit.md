# Engine/Game Split: Historical Design Notes

> Historical record of the extraction design and migration plan. Paths and
> component ownership below describe earlier stages of the split and are not
> current setup instructions. For the current renderer selection and ownership,
> see [OpenGL Render Backend Current State](OpenGLRenderBackend.md).

## Current Renderer Ownership

Heaven-Hell passes `motor::RenderDriver::OpenGL` explicitly in the
`motor::EngineConfig` constructed by `src/core/Game.cpp`. motor's
`EngineConfig` defaults to `motor::RenderDriver::SDLRenderer` for callers that
do not override it. `motor::Engine` constructs and owns `motor::Window` and the
selected render backend; the OpenGL backend creates its context, while the SDL
backend creates its SDL renderer. Heaven-Hell can select the SDL renderer by
passing `motor::RenderDriver::SDLRenderer` in the same Game configuration.

**Design agreed.** Build motor inside Heaven-Hell first, prove it works on its
own, then move it to `abbecool/Spelmotor`. See the [migration milestones](#migration-milestones)
and [component ownership](#ecs).

## Agreed scope — round 1

- Build a feature-rich personal [engine](../GLOSSARY.md) for games across genres.
  Extract reusable technology now; generalize gameplay when a second use case exists.
- Deliver 2D for this split. The next game needs 3D soon, so review shared
  interfaces for assumptions about dimensionality during extraction.
- Keep custom implementations, C++ gameplay, data-driven content, Windows and
  Linux. No general rewrite or long-term third-party library policy is required.
- Prioritize extraction over major Heaven-Hell features. Keep behavior changes
  separate from this work.

## Compatibility required at both stages

Use Heaven-Hell revision `58591c7c55f6` as the pre-split reference. Preserve
the existing build presets, launch workflow, controls, timing, gameplay, visuals,
audio, assets and save compatibility. Fix regressions before proceeding.

1. **Internal extraction:** Heaven-Hell must build and play as before while
   motor is still in the Game repository. Verify this before publishing motor.
2. **Repository split:** Pin the same verified motor sources at the same location.
   Only checkout changes: clone recursively or initialize the submodule. The
   normal Game build still compiles motor without separate setup or installation.

## Agreed repository design — round 2

- **motor** is one engine for 2D and future 3D games. It must build and run
  its own tests and one small example without a Heaven-Hell checkout.
- Follow the [roadmap](BackendSetupRoadmap.md#enginegame-separation): separate
  the code inside Heaven-Hell first, then extract motor into a public,
  independent `abbecool/Spelmotor` repository.
- Each game consumes motor as a Git submodule and pins its own tested commit.
  This replaces the original FetchContent proposal. Publish motor changes
  before updating a game's submodule pointer so fresh clones can fetch them.

## Agreed architecture — round 3

- Start with one static motor library in `motor/`, built from source as part of
  each game's CMake build. Keep internal dependencies one-way. Revisit multiple
  targets if games need distinct builds.
- Every game uses motor's ECS. Keep ECS-driven rendering and audio alongside
  [direct drawing](../src/scenes/Scene_Inventory.cpp#L54-L84) and
  [direct playback](../src/scenes/Scene_Play_Systems.cpp#L302). Physics and
  collision detection ship with motor; games can skip running them.
- Debug rendering reads quadtree bounds. The quadtree never calls the renderer.
- Keep shared code dimension-independent and use distinct 2D and future 3D types.
- Use `motor::`, separate public headers from private implementation, and pass
  dependencies explicitly. Hide backend types; expose JSON to game code.
- Preserve simple headless testing without building a dedicated headless runtime.

## Agreed lifecycle — round 4

- Each game owns `main()` and its loop. A configurable `motor::Engine` supplies
  defaults, manages common resources, frame timing and presentation. Individual
  modules can still be constructed separately where useful.
- Each game scene chooses its system order. Preserve Heaven-Hell's
  [frame order](../src/core/Game.cpp#L133-L146), including input dispatch after
  the scene update. Moving input into `beginFrame()` would change this behavior.
- Keep [one ECS per scene](../src/scenes/Scene.hpp#L62-L64) in Heaven-Hell.
  A shared world is outside this split.

## Extraction decisions — round 5

- Move existing implementations and refactor only as needed for separation.
  motor supplies generic scene management; Heaven-Hell owns concrete scenes,
  transitions, gameplay, content, editor and release packaging.
- Start `abbecool/Spelmotor` with clean history referencing the source Heaven-Hell
  commit. Preserve Heaven-Hell history. Add no project license to motor;
  retain third-party notices and licenses.
- motor's generic scene manager is optional. Heaven-Hell uses it, but other
  games can run their own loops without creating scenes.

## Where the build stands

The [current targets](../CMakeLists.txt#L40-L111) separate code by whether it
needs SDL. Both libraries contain game code:

| Target | Reusable candidates | Heaven-Hell owns |
| --- | --- | --- |
| `heavenhell_core` | Math, sprite definitions, spatial queries | Story, saves, world layouts, entity catalog |
| `heavenhell_runtime` | Rendering, window, input, audio | `Game`, scenes, editor, gameplay, level loading |

Both expose the entire `src/` include tree. A new library with the same include
path could still silently depend on game headers. Give the engine its own
include directory and build it independently. Keep `HEAVENHELL_SOURCE_DIR` on
the game side for [world paths](../src/world/WorldLayout.cpp#L228-L238) and
[content tests](../tests/story/test_story_manager.cpp#L19).

## Migration milestones

Keep Heaven-Hell buildable and functional after each milestone.

1. Establish `motor/` and its static library via `add_subdirectory(motor)`.
2. Extract mathematics, utilities and shared data types.
3. Extract ECS storage and separate engine and game components (see below).
4. Extract rendering, animation and resource management.
5. Extract platform, input, audio and timing.
6. Extract physics, collision and spatial queries.
7. Establish engine initialization and generic scene management.
8. Complete Heaven-Hell integration and remove all game dependencies from motor.
9. Build motor independently with tests, a small example and setup documentation.
10. Extract the public repository and replace `motor/` with a pinned submodule.
11. Run the one-time Windows cutover check below.

## Completion checks

Use existing build and CTest coverage. Mechanical moves need no new tests.
Only add checks for specific risks that existing coverage misses.

- **ECS extraction:** Verify a mixed engine and game component query and cleanup
  once in the existing ECS suite or example.
- **Before publishing:** Use the normal incremental Heaven-Hell build and briefly
  check menu to gameplay and movement against the pre-split reference.
  Run the standalone example without Heaven-Hell once.
  Confirm input moves a visible entity. Document setup for a new game.
- **Windows cutover:** From one fresh recursive clone, build, run existing tests
  and [package the game](../scripts/package-release.ps1). Launch the package,
  repeat the same brief gameplay check on the default renderer and compare
  with both the pre-split reference and the internal build.

Defer Linux validation. Keep [SDL-free presets](../CMakePresets.json#L78-L94).
Skip broader manual checks unless a change or failure warrants them.

## Startup and scenes

Keep [main](../src/main.cpp), [Game](../src/core/Game.cpp) and concrete scenes
in Heaven-Hell. They select `config_files/assets.json`, the window title and
`Scene_Menu`, and decide when `PLAY` updates under `SETTINGS`. The engine can
own window and renderer creation, frame timing and shutdown. Let the game supply
the [resolution and driver](../src/core/Game.hpp#L25-L32); use the same driver
for the [window flags](../src/core/SDLPlatform.cpp#L120-L134) and backend.

The current [Scene](../src/scenes/Scene.hpp) holds `Game*`, grants `LevelLoader`
friend access and spawns tiles and dialogs. Keep [gameplay system order and scene
transitions](../src/scenes/Scene_Play.cpp#L352-L383) in the game.

## Rendering, input and audio

- **Rendering:** [RenderBackend](../src/render/RenderBackend.hpp) already has
  [SDL](../src/render/sdl/SDLRenderBackend.hpp) and
  [OpenGL](../src/render/opengl/OpenGLRenderBackend.hpp) adapters. Keep both in
  the engine. Games submit [draw commands and views](../src/render/RenderTypes.hpp)
  and choose what to draw and in which order.
- **Input:** [SDLPlatform::pollEvents](../src/core/SDLPlatform.cpp#L199-L252)
  takes `Game&`, reads the current scene's action map and scales mouse positions.
  Have the platform emit `InputCode`, pointer, wheel and quit events. Let the
  game map each event to the active scene and its coordinates.
- **Resources:** [Assets::loadFromFile](../src/assets/Assets.cpp#L111-L162)
  loads textures before resolving sprite dimensions, but sends audio and music
  to [SDLPlatform's mixer and maps](../src/core/SDLPlatform.hpp#L21-L42).
  Keep the sprite catalog and [frame calculations](../src/assets/SpriteDefinition.cpp)
  reusable. Give mixer lifetime, loading and playback to an engine audio module;
  each game supplies its manifest, resource names and files.

## ECS

**One ECS per scene, two owners of component definitions.** The system that
understands a component determines where its type belongs. Game systems can
query both sets in one [view](../src/ecs/ECS.hpp#L625-L652), as the existing
[AI query](../src/scenes/Scene_Play_Systems.cpp#L65) does. Adding a game type
must not require edits to motor.

| Owner | Components in [Components.hpp](../src/ecs/Components.hpp), using current names |
| --- | --- |
| motor — identity and lifetime | `CName`, `CParent`, `CChild`, `CLifespan` |
| motor — spatial and physics | `CTransform`, `CVelocity`, `CPhysicsBody`, `CCollider`, `CStatic` |
| motor — presentation | `CSprite`, `CAnimation`, `CText`, `CAudio` |
| Heaven-Hell — characters | `CInput`, `CState`, `CAIAgent`, `CAllegiance`, `CPossessable`, `CSwimming`, `CShadow` |
| Heaven-Hell — combat | `CHealth`, `CDamage`, `CDamageFlash`, `CKnockback`, `CAttackState`, `CAttackHitbox`, `CActiveHitboxLifetime`, `CProjectile`, `CProjectileState` |
| Heaven-Hell — items | `CInventory`, `CItem`, `CWeapon`, `CCurrency` |
| Heaven-Hell — world and story | `CWater`, `CChunk`, `CEvent`, `CEditorPlacement` |

Keep [CInput](../src/ecs/Components.hpp#L148-L166) game-side because it expresses
actions such as shooting and possession. motor supplies raw input. For
[colliders](../src/ecs/Components.hpp#L250-L353), move shapes and bitmask
filtering into motor; resolve Heaven-Hell's JSON layer names in the game.
Keep `ColliderShape` and `ChildLink` with their respective motor components.
Verify the [mixed-query check](#completion-checks) in milestone 3.

Share [sparse pools](../src/ecs/ComponentPool.hpp) and [ECS](../src/ecs/ECS.hpp)
views, entity IDs and deferred removal. Both headers include
[Components.hpp](../src/ecs/Components.hpp), pulling inventory and story events
into storage. Isolate `EntityID` and the `CParent`/`CChild` links used by
[hierarchy operations](../src/ecs/ECS.hpp#L420-L511). Move
[name-aware diagnostics](../src/ecs/ECS.hpp#L689-L703) out of storage.
Keep possession, weapons, inventory, story events and named layers game-side.
[ScriptableEntity](../src/ecs/ScriptableEntity.hpp) also includes `Scene_Play`.

[Scene's removal observer](../src/scenes/Scene.cpp#L20-L25) is a working seam:
the ECS reports an ID and the scene queues renderer cleanup without the ECS
knowing about rendering.

## Physics and world content

- **Engine:** reuse [Vec2](../src/physics/Vec2.hpp), [quadtree bounds queries](../src/physics/Quadtree.hpp)
  and [collision filtering, pair deduplication and overlap tests](../src/physics/CollisionManager.cpp#L383-L435).
  Return solid and trigger contacts to the game for dispatch.
- **Game:** remove the need for `Scene_Play*` by moving [projectile, possession
  and loot registrations](../src/physics/CollisionManager.cpp#L437-L490) into
  Heaven-Hell. Also move [swimming updates](../src/physics/CollisionManager.cpp#L535-L559):
  the scene must receive an empty contact set even when no quadtree exists.
- **Content:** stop engine image loading at [PixelImage](../src/render/RenderTypes.hpp#L15-L20).
  [LevelLoader](../src/physics/Level_Loader.cpp#L235-L281) interprets colors as
  terrain and [spawns tiles and colliders](../src/physics/Level_Loader.cpp#L430-L471).
  Keep those rules in the game alongside [layouts](../src/world/WorldLayout.cpp),
  [mob and entity templates](../src/scenes/Scene_Play_World.cpp#L435-L447) and
  [item and story configuration](../src/scenes/Scene_Play.cpp#L40-L41).
