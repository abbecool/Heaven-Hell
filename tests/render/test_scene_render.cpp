#include "TestSupport.hpp"
#include "scenes/Scene.hpp"

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace
{

using TestSupport::require;
using motor::Color;
using motor::RectF;
using motor::RenderView;
using motor::TextureHandle;
using motor::TextureSize;
using motor::Vec2;

bool nearlyEqual(float lhs, float rhs)
{
    return std::fabs(lhs - rhs) <= 0.0001f;
}

struct RecordedPoint
{
    float x;
    float y;
};

class RecordingRenderer final : public motor::RenderBackend
{
public:
    void loadTexture(const std::string&, const std::string&) override {}
    TextureSize textureSize(const TextureHandle&) const override { return {}; }
    void loadFont(const std::string&, const std::string&, int) override {}
    void onWindowResized(int, int) override {}
    void beginFrame(Color) override {}
    void endFrame() override {}

    void setWorldView(const RenderView& view) override
    {
        events.push_back("view");
        activeView = view;
        ++viewSetCount;
    }

    void drawSprite(const motor::SpriteDrawCommand&) override
    {
        events.push_back("screen-sprite");
    }

    void drawWorldSprite(const motor::WorldSpriteDrawCommand& command) override
    {
        events.push_back("world-sprite");
        spriteOrigins.push_back(project(command.dst.x, command.dst.y));
        spriteTextures.push_back(command.texture.name);
    }

    void drawRect(const RectF&, Color) override { events.push_back("screen-rect"); }

    void drawWorldRect(const RectF& rect, Color) override
    {
        events.push_back("world-rect");
        worldRects.push_back(rect);
        rectOrigins.push_back(project(rect.x, rect.y));
    }

    void fillRect(const RectF&, Color) override {}
    void fillWorldRect(const RectF&, Color) override {}
    void drawText(const motor::TextDrawCommand&) override {}

    void drawWorldText(const motor::WorldTextDrawCommand& command) override
    {
        events.push_back("world-text");
        textOrigins.push_back(project(command.dst.x, command.dst.y));
    }

    std::size_t viewSetCount = 0;
    RenderView activeView{};
    std::vector<std::string> events;
    std::vector<RecordedPoint> spriteOrigins;
    std::vector<std::string> spriteTextures;
    std::vector<RectF> worldRects;
    std::vector<RecordedPoint> rectOrigins;
    std::vector<RecordedPoint> textOrigins;

private:
    RecordedPoint project(float x, float y) const
    {
        return {activeView.worldToScreenX(x), activeView.worldToScreenY(y)};
    }
};

class RenderScene final : public Scene
{
public:
    explicit RenderScene(RecordingRenderer& renderer) : m_renderer(renderer)
    {
        m_camera.setPosition({10.0f, 20.0f});
        m_camera.setZoom(1);
        m_drawCollision = true;
        m_drawDrawGrid = true;
    }

    void update() override {}
    void sDoAction(const Action&) override {}
    void setTexturesEnabled(bool enabled) { m_drawTextures = enabled; }

    void addVisibleAndHiddenSprites()
    {
        const EntityID visible = m_ECS.addEntity();
        m_ECS.addComponent<motor::CTransform>(visible, Vec2{53.0f, 53.0f});
        auto& visibleSprite = m_ECS.addComponent<motor::CSprite>(visible);
        visibleSprite.texture = TextureHandle{"visible"};
        visibleSprite.src = RectF{0.0f, 0.0f, 10.0f, 10.0f};
        m_rendererManager.addEntityToLayer(visible, 0);
        m_ECS.addComponent<motor::CCollider>(visible, Vec2{10.0f, 10.0f});

        const EntityID hidden = m_ECS.addEntity();
        m_ECS.addComponent<motor::CTransform>(hidden, Vec2{200.0f, 200.0f});
        auto& hiddenSprite = m_ECS.addComponent<motor::CSprite>(hidden);
        hiddenSprite.texture = TextureHandle{"hidden"};
        hiddenSprite.src = RectF{0.0f, 0.0f, 10.0f, 10.0f};
        hiddenSprite.visible = false;
        m_rendererManager.addEntityToLayer(hidden, 1);
    }

    int width() const override { return 640; }
    int height() const override { return 360; }

protected:
    void onEnd() override {}
    motor::RenderBackend& renderBackend() override { return m_renderer; }
    int renderScale() const override { return 4; }
    Vec2 renderViewportPixels() const override { return {1280.0f, 720.0f}; }

private:
    RecordingRenderer& m_renderer;
};

void checkProjectedPoint(const RecordedPoint& point, float x, float y)
{
    require(nearlyEqual(point.x, x), "world x used a different projection");
    require(nearlyEqual(point.y, y), "world y used a different projection");
}

void testOneViewForTexturedCollisionAndGridPath()
{
    RecordingRenderer renderer;
    RenderScene scene(renderer);
    scene.addVisibleAndHiddenSprites();
    scene.setTexturesEnabled(true);

    scene.sRenderBasic();

    require(renderer.viewSetCount == 1,
            "textured path set the world view more than once");
    require(nearlyEqual(renderer.activeView.cameraX, 10.0f) &&
                nearlyEqual(renderer.activeView.cameraY, 20.0f) &&
                nearlyEqual(renderer.activeView.scale, 3.0f) &&
                nearlyEqual(renderer.activeView.originX, 320.0f) &&
                nearlyEqual(renderer.activeView.originY, 180.0f),
            "textured path did not use the configured camera and scale");
    require(!renderer.events.empty() && renderer.events.front() == "view",
            "textured path drew before setting its world view");
    require(renderer.spriteTextures == std::vector<std::string>{"visible"},
            "sprite visibility or layer order changed");
    require(renderer.spriteOrigins.size() == 1,
            "textured path did not draw exactly one visible sprite");

    const float projectedX = renderer.activeView.worldToScreenX(48.0f);
    const float projectedY = renderer.activeView.worldToScreenY(48.0f);
    checkProjectedPoint(renderer.spriteOrigins.front(), projectedX, projectedY);

    bool foundCollider = false;
    bool foundGridCell = false;
    for (std::size_t index = 0; index < renderer.worldRects.size(); ++index)
    {
        const RectF& rect = renderer.worldRects[index];
        if (nearlyEqual(rect.x, 48.0f) && nearlyEqual(rect.y, 48.0f) &&
            nearlyEqual(rect.w, 10.0f) && nearlyEqual(rect.h, 10.0f))
        {
            foundCollider = true;
            checkProjectedPoint(renderer.rectOrigins[index], projectedX,
                                projectedY);
        }
        if (nearlyEqual(rect.x, 48.0f) && nearlyEqual(rect.y, 48.0f) &&
            nearlyEqual(rect.w, 16.0f) && nearlyEqual(rect.h, 16.0f))
        {
            foundGridCell = true;
            checkProjectedPoint(renderer.rectOrigins[index], projectedX,
                                projectedY);
        }
    }
    require(foundCollider, "collider outline was not rendered");
    require(foundGridCell, "grid cell was not rendered");
}

void testOneViewForTextureDisabledCollisionAndGridPath()
{
    RecordingRenderer renderer;
    RenderScene scene(renderer);
    scene.addVisibleAndHiddenSprites();
    scene.setTexturesEnabled(false);

    scene.sRenderBasic();

    require(renderer.viewSetCount == 1,
            "debug-only path set the world view more than once");
    require(!renderer.events.empty() && renderer.events.front() == "view",
            "debug-only path drew before setting its world view");
    require(renderer.spriteOrigins.empty(),
            "texture-disabled path drew a sprite");

    const float projectedX = renderer.activeView.worldToScreenX(48.0f);
    const float projectedY = renderer.activeView.worldToScreenY(48.0f);
    bool foundCollider = false;
    bool foundGridCell = false;
    for (std::size_t index = 0; index < renderer.worldRects.size(); ++index)
    {
        const RectF& rect = renderer.worldRects[index];
        if (nearlyEqual(rect.x, 48.0f) && nearlyEqual(rect.y, 48.0f) &&
            nearlyEqual(rect.w, 10.0f) && nearlyEqual(rect.h, 10.0f))
        {
            foundCollider = true;
            checkProjectedPoint(renderer.rectOrigins[index], projectedX,
                                projectedY);
        }
        if (nearlyEqual(rect.x, 48.0f) && nearlyEqual(rect.y, 48.0f) &&
            nearlyEqual(rect.w, 16.0f) && nearlyEqual(rect.h, 16.0f))
        {
            foundGridCell = true;
            checkProjectedPoint(renderer.rectOrigins[index], projectedX,
                                projectedY);
        }
    }
    require(foundCollider, "debug-only collider outline was not rendered");
    require(foundGridCell, "debug-only grid cell was not rendered");
}

constexpr std::array Tests = {
    TestSupport::TestCase{"textured_collision_grid", testOneViewForTexturedCollisionAndGridPath},
    TestSupport::TestCase{"debug_only_collision_grid", testOneViewForTextureDisabledCollisionAndGridPath}};

} // namespace

int main(int argc, char* argv[])
{
    return TestSupport::runNamedTest(argc, argv, Tests);
}

// The test compiles Scene.cpp without constructing SDL's Engine. These
// fallbacks satisfy Scene's production adapters; RenderScene overrides every
// adapter exercised by sRenderBasic().
motor::RenderBackend& Game::render()
{
    throw std::logic_error("test Scene unexpectedly requested Game renderer");
}

int Game::getScale() { return 1; }
int Game::getWidth() { return 640; }
int Game::getHeight() { return 360; }
int Game::getVirtualWidth() { return 640; }
int Game::getVirtualHeight() { return 360; }
