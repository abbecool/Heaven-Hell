#pragma once

#include "core/Action.hpp"
#include "ecs/ECS.hpp"
#include "physics/Renderer.hpp"
#include "core/Game.hpp"
#include "physics/Camera.hpp"
#include "motor/RenderBackend.hpp"
#include "motor/RenderTypes.hpp"
#include "motor/SpriteDefinition.hpp"
#include "motor/Vec2.hpp"
#include "motor/Physics.hpp"
#include "motor/InputCode.hpp"

#include <cstddef>
#include <array>
#include <map>
#include <string>
#include <vector>

using motor::InputCode;
using motor::RectF;
using motor::RenderView;
using motor::SpriteDefinition;
using motor::Vec2;

class Game;

typedef std::map<InputCode, std::string> ActionMap;

struct MouseState
{
    Vec2 pos = {0, 0};
    int scroll = 0;
    bool hold_left_click = false;
    bool hold_right_click = false;
};

class Scene
{
protected:
    friend class LevelLoader;

    Game* m_game = nullptr;
    ActionMap m_actionMap;
    bool m_pause = false;
    bool m_hasEnded = false;
    std::size_t m_currentFrame = 0;
    bool m_restart = false;
    motor::Physics m_physics;

    Camera m_camera;
    Vec2 m_mousePosition;
    MouseState m_mouseState;
    bool m_drawTextures = true;
    bool m_drawCollision = false;
    bool m_drawDrawGrid = false;
    Vec2 m_gridSize = {16, 16};
    void bindEcsRemovalObserver();
    virtual void onEnd() = 0;
    virtual void onTerrainChanged() {}
    virtual motor::RenderBackend& renderBackend();
    virtual int renderScale() const;
    virtual Vec2 renderViewportPixels() const;
    Vec2 gridToMidPixel(Vec2 grid, EntityID);
    RenderView worldRenderView();
    void drawWorldSprite(const CSprite& sprite, const RectF& dst,
                         float angle = 0.0f, float whiteTint = 0.0f);
    void drawWorldSprite(const SpriteDefinition& sprite, const RectF& dst,
                         float angle = 0.0f);
    void drawWorldSprite(const SpriteDefinition& sprite, const RectF& src,
                         const RectF& dst, float angle = 0.0f);
    std::vector<EntityID> spawnDualTiles(Vec2 pos,
                                         std::array<int, 5> tileTextures);

public:
    ECS m_ECS;
    RendererManager m_rendererManager;

    Scene();
    Scene(Game* game);
    virtual ~Scene();

    virtual void update() = 0;
    virtual void sDoAction(const Action& action) = 0;
    EntityID SpawnDialog(std::string dialog, int size, std::string font,
                         EntityID parentID);
    EntityID SpawnTextBox(const std::string& text, int size,
                          const std::string& font, EntityID parentID,
                          const Vec2& relativePosition, int lifespan);

    CSprite& addSprite(EntityID entity, const std::string& spriteName,
                       int layer);
    void addVisual(EntityID entity, const std::string& spriteName, int layer,
                   bool repeat = true);
    void setSprite(EntityID entity, const std::string& spriteName);
    void setAnimation(EntityID entity, const std::string& spriteName,
                      bool repeat = true);
    void drawSprite(const CSprite& sprite, const RectF& dst, float angle = 0.0f,
                    float whiteTint = 0.0f);
    void drawSprite(const SpriteDefinition& sprite, const RectF& dst,
                    float angle = 0.0f);
    void drawSprite(const SpriteDefinition& sprite, const RectF& src,
                    const RectF& dst, float angle = 0.0f);
    void updateAnimations();
    void sRenderBasic();
    void renderTextures(const RenderView& view);
    void renderColliderShapes();
    void renderGrid(const RenderView& view);

    virtual void doAction(const Action& action);
    void registerAction(InputCode inputKey, const std::string& actionName);

    virtual int width() const;
    virtual int height() const;
    std::size_t currentFrame() const;

    bool hasEnded() const;
    ActionMap& getActionMap();

    void updateMousePosition(Vec2 pos);
    void updateMouseScroll(int scroll);

    MouseState getMouseState();
    Vec2 getMousePosition();
    virtual Vec2 getCameraPosition();
    const SpriteDefinition& getSprite(const std::string& name) const;

    void spawnButton(const Vec2 pos, const std::string& button_name,
                     const std::string& name, const std::string& dialog);
};
