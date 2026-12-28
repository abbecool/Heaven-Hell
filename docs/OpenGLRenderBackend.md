# OpenGL Render Backend Current State

This document describes the current OpenGL renderer. Older notes described it
as a triangle-only smoke test; that is no longer accurate.

## Summary

The project now has two implementations behind the same `motor::RenderBackend`
interface:

- `SDLRenderBackend`: uses `SDL_Renderer`, `SDL_Texture`, and SDL_ttf surfaces.
- `OpenGLRenderBackend`: uses an SDL-created OpenGL context, GLAD, OpenGL
  textures, a sprite batch, and glyph atlases.

Heaven-Hell explicitly selects OpenGL through `motor::EngineConfig` in
`src/core/Game.cpp`; motor's default driver is SDL. The selection details are
described below.

The OpenGL backend can currently:

- create an OpenGL context for the SDL window supplied by `motor::Engine`
- load OpenGL functions through GLAD
- load textures from image files
- load fonts with SDL_ttf
- build printable ASCII glyph atlases
- draw batched textured sprites
- draw filled rectangles through a 1x1 white texture
- draw rectangle outlines using four filled rectangles
- draw text using glyph atlas quads
- accept world-space draw commands through `RenderView`
- apply camera projection in the OpenGL sprite batch for world sprites, world
  rectangles, and world text
- clear and present frames
- resize the viewport and screen projection

Gameplay camera projection now lives in the renderer path. Scenes build a
`RenderView` from camera state and submit explicit `drawWorld*` commands for
world entities, debug geometry, world dialog, and enemy damage hearts.

## Build Setup

GLAD is vendored in the motor submodule at:

```text
motor/third_party/glad/include/glad/glad.h
motor/third_party/glad/src/glad.c
```

motor's `CMakeLists.txt` builds GLAD with the motor library.

The project also links:

```text
SDL3
SDL3_image
SDL3_mixer
SDL3_ttf
```

## Renderer Selection and Construction

Heaven-Hell selects OpenGL in `src/core/Game.cpp` when it constructs
`motor::Engine`:

```cpp
m_engine = std::make_unique<motor::Engine>(motor::EngineConfig{
    "Heaven & Hell", m_width, m_height, motor::RenderDriver::OpenGL, 60});
```

This setting is distinct from motor's library default:
`motor::EngineConfig::driver` defaults to `motor::RenderDriver::SDLRenderer`
when a caller omits it. To select SDL in Heaven-Hell, pass
`motor::RenderDriver::SDLRenderer` in this `Game.cpp` configuration.

`motor::Engine` owns the window and selected backend. During construction it
creates `motor::Window` using the configured title, size, and graphics mode,
then creates either `SDLRenderBackend` or `OpenGLRenderBackend` for that
window. The OpenGL backend creates the OpenGL context and initializes GLAD;
the SDL backend creates its `SDL_Renderer`. Heaven-Hell uses the engine's
`renderer()` and `window()` accessors, while motor owns construction and native
backend setup. There is no separate Game-side renderer factory or
`SDLPlatform` adapter in this integration.

## What OpenGLRenderBackend Owns

`motor::Engine` owns `motor::Window` and the selected backend. The window owns
the SDL window and outlives the backend. `OpenGLRenderBackend` borrows the SDL
window and owns:

- the SDL OpenGL context
- current window width and height
- an `OpenGLSpriteBatch`
- OpenGL texture IDs and texture sizes
- SDL_ttf font handles
- OpenGL glyph atlases for text rendering
- the active `RenderView` used for world-space drawing

Texture and font loading are part of `RenderBackend`, so `Assets` can remain a
catalog/metadata loader instead of owning renderer-specific objects.

## Constructor Flow

The constructor:

1. Creates the OpenGL context with `SDL_GL_CreateContext`.
2. Makes the context current with `SDL_GL_MakeCurrent`.
3. Loads OpenGL functions through GLAD using `SDL_GL_GetProcAddress`.
4. Enables vsync with `SDL_GL_SetSwapInterval(1)`.
5. Reads the current window size and sets `glViewport`.
6. Initializes the sprite batch screen projection.
7. Initializes SDL_ttf.
8. Creates sprite batch GPU resources.

The debug triangle path has been removed. Rendering now flows through
`OpenGLSpriteBatch`.

## Frame Flow

`Game::run()` delegates frame setup and presentation to the engine:

```cpp
m_engine->beginFrame();
update();
sUserInput();
m_engine->endFrame();
```

In OpenGL mode, `beginFrame`:

- updates the viewport
- clears the color buffer
- updates the screen projection
- starts a new sprite batch

`motor::Engine::endFrame` applies the configured frame cap and calls the
backend's `endFrame`, which flushes the batch and swaps the SDL OpenGL window
buffers.

## Sprite Batch

`OpenGLSpriteBatch` draws quads using instanced rendering.

It owns:

- a shader program
- a static quad vertex buffer
- an index buffer
- an instance buffer
- a VAO
- a 1x1 white texture for solid-color rectangles
- the current screen projection matrix
- the current world projection matrix
- the active render space for queued quads

Each sprite instance stores:

- destination rectangle
- source UVs
- angle
- color
- white-tint amount

The batch flushes when the texture changes, the render space changes, or the
maximum batch size is reached.

The screen projection maps screen pixels to OpenGL clip space:

```text
screen pixel coordinates -> orthographic clip-space coordinates
```

The world projection applies the active `RenderView` transform and maps world
coordinates directly to clip space:

```text
screen = (world - camera) * scale + origin
```

## Texture Loading

`OpenGLRenderBackend::loadTexture`:

1. Loads an image with `IMG_Load`.
2. Converts it to `SDL_PIXELFORMAT_RGBA32`.
3. Locks the surface.
4. Creates an OpenGL texture.
5. Sets nearest filtering and clamp-to-edge wrapping.
6. Uploads pixels with `glTexImage2D`.
7. Stores the texture ID and size by asset name.

Nearest filtering is correct for the current pixel-art style.

## Font And Text Rendering

`OpenGLRenderBackend::loadFont` opens a font with SDL_ttf and builds an
`OpenGLGlyphAtlas`.

`OpenGLGlyphAtlas` currently packs printable ASCII characters from 32 to 126
into a 512x512 atlas, falling back to 1024x1024 if needed. Unsupported
characters map to `?`.

`drawText` lays out glyphs using:

- glyph advance
- glyph metrics
- kerning from SDL_ttf
- the requested destination rectangle

Each glyph becomes a textured quad in the sprite batch.

## Rectangles

`fillRect` draws a tinted quad using the sprite batch white texture.

`drawRect` draws four thin filled rectangles. This is simple and adequate for
debug/collision drawing right now.

`drawWorldRect` and `fillWorldRect` use the same white-texture path in world
space. World rectangle outlines scale their thickness by the active
`RenderView` so debug boxes remain one screen pixel wide.

## Current Limitations

- Heaven-Hell's driver choice is explicitly set in `src/core/Game.cpp`; there
  is no runtime or command-line renderer switch.
- Shaders are embedded C++ strings rather than external assets.
- Text only supports printable ASCII in the OpenGL glyph atlas.
- There are no automated renderer smoke tests.
- There are no built-in OpenGL batch stats yet, so texture-switch and flush
  behavior is still mostly inspected manually.

## Recommended Next Step

If runtime selection becomes useful, a command-line option or runtime config
could expose the existing SDL and OpenGL choices. The current Heaven-Hell
configuration selects OpenGL explicitly; motor's library default remains SDL.

See [WorldSpaceRendering.md](WorldSpaceRendering.md) and
[BackendSetupRoadmap.md](BackendSetupRoadmap.md).
