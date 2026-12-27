#pragma once

#include "motor/RenderTypes.hpp"

namespace motor
{

class RenderBackend
{
public:
    virtual ~RenderBackend() = default;

    virtual void loadTexture(const std::string& name,
                             const std::string& path) = 0;
    virtual TextureSize textureSize(const TextureHandle& texture) const = 0;
    virtual void loadFont(const std::string& name, const std::string& path,
                          int size) = 0;
    virtual void onWindowResized(int width, int height) = 0;
    virtual void beginFrame(Color clearColor) = 0;
    virtual void endFrame() = 0;
    virtual void setWorldView(const RenderView& view) = 0;
    virtual void drawSprite(const SpriteDrawCommand& command) = 0;
    virtual void drawWorldSprite(const WorldSpriteDrawCommand& command) = 0;
    virtual void drawRect(const RectF& rect, Color color) = 0;
    virtual void drawWorldRect(const RectF& rect, Color color) = 0;
    virtual void fillRect(const RectF& rect, Color color) = 0;
    virtual void fillWorldRect(const RectF& rect, Color color) = 0;
    virtual void drawText(const TextDrawCommand& command) = 0;
    virtual void drawWorldText(const WorldTextDrawCommand& command) = 0;
    virtual void drawScreenRadialGradient(Color color, float centerAlpha,
                                          float edgeAlpha, float pulse,
                                          float centerXRatio,
                                          float centerYRatio)
    {
        (void)color;
        (void)centerAlpha;
        (void)edgeAlpha;
        (void)pulse;
        (void)centerXRatio;
        (void)centerYRatio;
    }
};

} // namespace motor
