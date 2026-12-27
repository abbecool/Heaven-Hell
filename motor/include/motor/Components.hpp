#pragma once

#include "motor/Hierarchy.hpp"
#include "motor/SpriteDefinition.hpp"

#include <algorithm>
#include <bitset>
#include <string>
#include <utility>

namespace motor
{
constexpr uint8_t MAX_LAYERS = 16;

using CollisionMask = std::bitset<MAX_LAYERS>;
constexpr CollisionMask EMPTY_MASK = 0;            // 000000000, No bits set

struct CTransform
{
    Vec2 pos = {0, 0};
    Vec2 prevPos = {0, 0};
    Vec2 scale = {1, 1};
    float angle = 0;
    CTransform() {}
    explicit CTransform(const Vec2& p) : pos(p), prevPos(p) {}
    CTransform(const Vec2& p, float a) : pos(p), prevPos(p), angle(a) {}
    CTransform(const Vec2& p, float a, Vec2 s)
        : pos(p), prevPos(p), scale(s), angle(a)
    {
    }
    CTransform(const Vec2& p, Vec2 s) : pos(p), prevPos(p), scale(s) {}
    explicit CTransform(const nlohmann::json j) : pos(j["pos"]), prevPos(j["pos"]) {}
};

struct CVelocity
{
    // World-space linear velocity in pixels per second.
    Vec2 vel = {0, 0};
    CVelocity() {}
    explicit CVelocity(const Vec2& v) : vel(v) {}
};

struct CPhysicsBody
{
    float mass = 1.0f;
    float moveForce = 2400.0f;
    float maxSpeed = 100.0f;
    float linearDamping = 24.0f;
    Vec2 accumulatedForce = {0, 0};

    CPhysicsBody() = default;

    CPhysicsBody(float bodyMass, float force, float speed, float damping)
        : mass(bodyMass), moveForce(force), maxSpeed(speed),
          linearDamping(damping)
    {
        validate();
    }

    explicit CPhysicsBody(const nlohmann::json& j)
        : mass(j.at("mass").get<float>()),
          moveForce(j.at("moveForce").get<float>()),
          maxSpeed(j.at("maxSpeed").get<float>()),
          linearDamping(j.at("linearDamping").get<float>())
    {
        validate();
    }

private:
    void validate() const
    {
        if (mass <= 0.0f || moveForce < 0.0f || maxSpeed < 0.0f ||
            linearDamping < 0.0f)
        {
            throw std::invalid_argument("CPhysicsBody requires positive mass "
                                        "and non-negative tuning values");
        }
    }
};

struct ColliderShape
{
    Vec2 offset = {0, 0};
    Vec2 size = {0, 0};
    Vec2 halfSize = {0, 0};
    CollisionMask layer = EMPTY_MASK;
    CollisionMask targetMask = EMPTY_MASK;
    Color debugColor = {255, 255, 255, 255};
    bool isTrigger = false;

    ColliderShape() = default;
    explicit ColliderShape(const Vec2& s) : size(s), halfSize(s / 2.0f) {}
    ColliderShape(const Vec2& s, CollisionMask l, CollisionMask targets,
                  bool trigger = false)
        : size(s), halfSize(s / 2.0f), layer(l), targetMask(targets),
          isTrigger(trigger)
    {
    }
    ColliderShape(const Vec2& shapeOffset, const Vec2& shapeSize,
                  CollisionMask shapeLayer, CollisionMask shapeTargets,
                  Color shapeDebugColor, bool trigger)
        : offset(shapeOffset), size(shapeSize), halfSize(shapeSize / 2.0f),
          layer(shapeLayer), targetMask(shapeTargets),
          debugColor(shapeDebugColor), isTrigger(trigger)
    {
    }
};

struct CCollider
{
    std::vector<ColliderShape> shapes;

    CCollider() = default;
    explicit CCollider(const Vec2& size) : shapes{ColliderShape(size)} {}
    CCollider(const Vec2& size, CollisionMask layer, CollisionMask targetMask,
              bool isTrigger = false)
        : shapes{ColliderShape(size, layer, targetMask, isTrigger)}
    {
    }
    CCollider(const Vec2& size, CollisionMask layer, CollisionMask targetMask,
              Color debugColor, bool isTrigger = false)
        : shapes{ColliderShape(Vec2{0, 0}, size, layer, targetMask, debugColor,
                               isTrigger)}
    {
    }
    explicit CCollider(std::vector<ColliderShape> colliderShapes)
        : shapes(std::move(colliderShapes))
    {
    }

    void addShape(const ColliderShape& shape)
    {
        shapes.push_back(shape);
    }
};

struct CLifespan
{
    int lifespan = 0;
    CLifespan() {}
    explicit CLifespan(int lf) : lifespan(lf) {}
};

struct CSprite
{
    TextureHandle texture;
    RectF src;
    int layer = 0;
    bool visible = true;

    CSprite() {}
    CSprite(const SpriteDefinition& sprite, int l)
        : texture(sprite.texture()), src(sprite.firstFrame()), layer(l)
    {
    }

    Vec2 size() const
    {
        return Vec2{src.w, src.h};
    }
};

struct CAnimation
{
    size_t frameCount = 1;
    size_t currentFrame = 0;
    size_t frameDuration = 1;
    Vec2 frameSize = {1, 1};
    Vec2 sourceOrigin = {0, 0};
    int cols = 1;
    int currentRow = 0;
    int currentCol = 0;
    bool repeat = true;

    CAnimation() {}
    explicit CAnimation(const SpriteDefinition& sprite, bool r = true)
        : frameCount(std::max<size_t>(1, sprite.frameCount())),
          frameDuration(std::max<size_t>(1, sprite.frameDuration())),
          frameSize(sprite.frameSize()),
          sourceOrigin(Vec2{sprite.sourceRegion().x, sprite.sourceRegion().y}),
          cols(std::max(1, sprite.cols())), repeat(r)
    {
    }

    bool hasEnded() const
    {
        return (currentFrame / frameDuration) % frameCount == frameCount - 1;
    }

    RectF sourceRect() const
    {
        const size_t frame = (currentFrame / frameDuration) % frameCount;
        int step = static_cast<int>(cols / static_cast<int>(frameCount));
        step = std::max(1, step);
        const int col =
            std::min(cols - 1, currentCol + static_cast<int>(frame) * step);
        return RectF{sourceOrigin.x + static_cast<float>(col) * frameSize.x,
                     sourceOrigin.y +
                         static_cast<float>(currentRow) * frameSize.y,
                     frameSize.x, frameSize.y};
    }
};

struct CAudio
{
    std::string audioName;
    int loops = 0;
    CAudio(std::string a, int l) : audioName(a), loops(l) {}
    explicit CAudio(std::string a) : audioName(a) {}
};

struct CName
{
    std::string name;
    CName() {}
    explicit CName(const std::string nm) : name(nm) {}
};

struct CText
{
    Vec2 size;
    std::string text;
    std::string font_name;

    CText() {}
    CText(std::string txt, const float sz, std::string fnt)
        : size(Vec2{sz * static_cast<float>(txt.length()) / 4.0f, sz}),
          text(std::move(txt)), font_name(std::move(fnt))
    {
    }
};

struct CStatic
{
};
} // namespace motor
