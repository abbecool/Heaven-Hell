#pragma once

#include "motor/Components.hpp"
#include "motor/ECS.hpp"

namespace motor
{
class Physics
{
public:
    bool PointInRect(const Vec2& point, const Vec2& rectPos,
                     const Vec2& rectSize);
    bool PointInCollider(const Vec2& point, const CTransform& transform,
                         const CCollider& collider,
                         bool includeTriggers = true);
};

void integrateBody(CVelocity& velocity, CPhysicsBody& body, float dt,
                   float maxSpeed, float stopSpeed);
void moveBodies(ECS<Vec2>& world, float dt);
} // namespace motor
