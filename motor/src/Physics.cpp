#include "motor/Physics.hpp"
#include <cmath>

namespace motor
{
bool Physics::PointInRect(const Vec2& point, const Vec2& rectPos,
                          const Vec2& rectSize)
{
    return (point.x >= rectPos.x - rectSize.x / 2 &&
            point.x <= rectPos.x + rectSize.x / 2 &&
            point.y >= rectPos.y - rectSize.y / 2 &&
            point.y <= rectPos.y + rectSize.y / 2);
}

bool Physics::PointInCollider(const Vec2& point, const CTransform& transform,
                              const CCollider& collider, bool includeTriggers)
{
    for (const auto& shape : collider.shapes)
    {
        if (!includeTriggers && shape.isTrigger)
        {
            continue;
        }
        if (PointInRect(point, transform.pos + shape.offset, shape.size))
        {
            return true;
        }
    }
    return false;
}

void integrateBody(CVelocity& velocity, CPhysicsBody& body, float dt,
                   float maxSpeed, float stopSpeed)
{
    const Vec2 acceleration = body.accumulatedForce / body.mass;

    if (body.linearDamping > 0.0f)
    {
        const float decay = std::exp(-body.linearDamping * dt);
        velocity.vel = velocity.vel * decay +
                       acceleration * ((1.0f - decay) / body.linearDamping);
    }
    else
    {
        velocity.vel += acceleration * dt;
    }

    if (velocity.vel.length() > maxSpeed)
    {
        velocity.vel = velocity.vel.norm(maxSpeed);
    }
    if (velocity.vel.length() < stopSpeed)
    {
        velocity.vel = {0, 0};
    }

    body.accumulatedForce = {0, 0};
}

void moveBodies(ECS<Vec2>& world, float dt)
{
    for (auto [e, transform, velocity] : world.View<CTransform, CVelocity>())
    {
        transform.prevPos = transform.pos;
        transform.pos += velocity.vel * dt;
    }
}
} // namespace motor
