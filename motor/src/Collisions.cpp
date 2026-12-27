#include "motor/Collisions.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace motor
{
namespace
{

float dot(const Vec2& a, const Vec2& b)
{
    return a.x * b.x + a.y * b.y;
}

float inverseMass(ECS<Vec2>& world, EntityID entity)
{
    if (!world.hasComponent<CPhysicsBody>(entity) ||
        world.getComponent<CPhysicsBody>(entity).mass <= 0.0f)
    {
        return 0.0f;
    }
    return 1.0f / world.getComponent<CPhysicsBody>(entity).mass;
}

void removeInwardVelocity(ECS<Vec2>& world, EntityID entity,
                          const Vec2& outwardNormal)
{
    if (outwardNormal.isNull() || !world.hasComponent<CVelocity>(entity))
    {
        return;
    }

    CVelocity& velocity = world.getComponent<CVelocity>(entity);
    const float normalVelocity = dot(velocity.vel, outwardNormal);
    if (normalVelocity < 0.0f)
    {
        velocity.vel -= outwardNormal * normalVelocity;
    }
}

uint64_t hashCombine(uint64_t seed, uint64_t value)
{
    return seed ^ (value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2));
}

} // namespace

std::uint8_t layerIndex(CollisionMask layer)
{
    const auto value = layer.to_ulong();
    if (value == 0)
    {
        return 0;
    }
    return static_cast<uint8_t>(std::log2(static_cast<double>(value)));
}

void Collisions::forEachLeafBounds(const std::function<void(Vec2, Vec2)>& visit) const
{
    if (m_quadRoot)
    {
        for (const auto& leaf : m_quadRoot->createQuadtreeVector())
        {
            visit(leaf->getPos(), leaf->getSize());
        }
    }
}

void resolveBodyCollision(ECS<Vec2>& world, EntityID entityA, EntityID entityB,
                          const Vec2& overlap)
{
    if (overlap.isNull())
    {
        return;
    }

    const float inverseMassA = inverseMass(world, entityA);
    const float inverseMassB = inverseMass(world, entityB);
    const float inverseMassTotal = inverseMassA + inverseMassB;
    if (inverseMassTotal == 0.0f)
    {
        return;
    }

    CTransform& transformA = world.getComponent<CTransform>(entityA);
    CTransform& transformB = world.getComponent<CTransform>(entityB);
    const Vec2 outwardNormalA = overlap.norm();

    transformA.pos += overlap * (inverseMassA / inverseMassTotal);
    transformB.pos -= overlap * (inverseMassB / inverseMassTotal);

    removeInwardVelocity(world, entityA, outwardNormalA);
    removeInwardVelocity(world, entityB, outwardNormalA * -1.0f);
}

uint64_t Collisions::pairKey(size_t first, size_t second)
{
    if (first > second)
    {
        std::swap(first, second);
    }
    return (static_cast<uint64_t>(first) << 32) | static_cast<uint64_t>(second);
}

uint64_t Collisions::triggerPairKey(const ColliderProxy& first,
                                          const ColliderProxy& second)
{
    EntityID entityA = first.entity;
    EntityID entityB = second.entity;
    uint8_t layerA = layerIndex(first.layer);
    uint8_t layerB = layerIndex(second.layer);

    if (entityA > entityB || (entityA == entityB && layerA > layerB))
    {
        std::swap(entityA, entityB);
        std::swap(layerA, layerB);
    }

    uint64_t key = 1469598103934665603ULL;
    key = hashCombine(key, entityA);
    key = hashCombine(key, entityB);
    key = hashCombine(key, layerA);
    key = hashCombine(key, layerB);
    return key;
}

bool Collisions::layersMatch(const ColliderProxy& first,
                                   const ColliderProxy& second)
{
    const bool firstTargetsSecond =
        (second.layer & first.targetMask) == second.layer;
    const bool secondTargetsFirst =
        (first.layer & second.targetMask) == first.layer;
    return firstTargetsSecond || secondTargetsFirst;
}

bool Collisions::aabbIntersects(const ColliderProxy& first,
                                      const ColliderProxy& second)
{
    const Vec2 firstMin = first.center - first.halfSize;
    const Vec2 secondMin = second.center - second.halfSize;

    const bool xOverlap = (firstMin.x + first.size.x > secondMin.x) &&
                          (secondMin.x + second.size.x > firstMin.x);
    const bool yOverlap = (firstMin.y + first.size.y > secondMin.y) &&
                          (secondMin.y + second.size.y > firstMin.y);

    return xOverlap && yOverlap;
}

bool Collisions::hasValidWorldBounds() const
{
    return m_worldSize.x > 0.0f && m_worldSize.y > 0.0f;
}

void Collisions::insertColliderProxy(EntityID entityID, size_t shapeIndex,
                                           const ColliderShape& shape,
                                           const CTransform& transform,
                                           bool isStatic,
                                           std::vector<ColliderProxy>& proxies,
                                           Quadtree& tree)
{
    if (shape.size.x <= 0.0f || shape.size.y <= 0.0f ||
        shape.layer == EMPTY_MASK)
    {
        return;
    }

    ColliderProxy proxy;
    proxy.entity = entityID;
    proxy.shapeIndex = shapeIndex;
    proxy.center = transform.pos + shape.offset;
    proxy.prevCenter = transform.prevPos + shape.offset;
    proxy.size = shape.size;
    proxy.halfSize = shape.halfSize;
    proxy.layer = shape.layer;
    proxy.targetMask = shape.targetMask;
    proxy.isTrigger = shape.isTrigger;
    proxy.isStatic = isStatic;

    const size_t proxyIndex = proxies.size();
    proxies.push_back(proxy);
    tree.insert(proxyIndex, proxy.center, proxy.size);
}

Vec2 Collisions::calculateDelta(Vec2 aPos, Vec2 aSize, Vec2 bPos,
                                      Vec2 bSize) const
{
    return ((aPos + aSize) - (bPos + bSize)).abs_elem();
}

Vec2 Collisions::calculateHorizontalMovement(
    const Vec2& aPos, const Vec2& aSize, const Vec2& bPos, const Vec2& bSize,
    const Vec2& overlap, const Vec2& prevOverlap) const
{
    Vec2 move = {0, 0};
    if (prevOverlap.y <= 0)
    {
        return move;
    }

    if ((aPos.x + aSize.x) > (bPos.x + bSize.x))
    {
        move += Vec2{overlap.x, 0.0f};
    }
    if ((aPos.x + aSize.x) < (bPos.x + bSize.x))
    {
        move -= Vec2{overlap.x, 0.0f};
    }
    return move;
}

Vec2 Collisions::calculateVerticalMovement(
    const Vec2& aPos, const Vec2& aSize, const Vec2& bPos, const Vec2& bSize,
    const Vec2& overlap, const Vec2& prevOverlap) const
{
    Vec2 move = {0, 0};
    if (prevOverlap.x <= 0)
    {
        return move;
    }

    if ((aPos.y + aSize.y / 2) > (bPos.y + bSize.y / 2))
    {
        move += Vec2{0.0f, overlap.y};
    }
    if ((aPos.y + aSize.y / 2) < (bPos.y + bSize.y / 2))
    {
        move -= Vec2{0.0f, overlap.y};
    }
    return move;
}

Vec2 Collisions::collisionOverlap(const ColliderProxy& first,
                                        const ColliderProxy& second) const
{
    const Vec2 firstTopLeft = first.center - first.halfSize;
    const Vec2 secondTopLeft = second.center - second.halfSize;
    const Vec2 firstPrevTopLeft = first.prevCenter - first.halfSize;
    const Vec2 secondPrevTopLeft = second.prevCenter - second.halfSize;

    const Vec2 delta = calculateDelta(firstTopLeft, first.halfSize,
                                      secondTopLeft, second.halfSize);
    const Vec2 prevDelta = calculateDelta(firstPrevTopLeft, first.halfSize,
                                          secondPrevTopLeft, second.halfSize);
    const Vec2 overlap = first.halfSize + second.halfSize - delta;
    const Vec2 prevOverlap = first.halfSize + second.halfSize - prevDelta;

    const Vec2 horizontalMove =
        calculateHorizontalMovement(firstTopLeft, first.halfSize, secondTopLeft,
                                    second.halfSize, overlap, prevOverlap);
    const Vec2 verticalMove =
        calculateVerticalMovement(firstTopLeft, first.halfSize, secondTopLeft,
                                  second.halfSize, overlap, prevOverlap);

    return horizontalMove + verticalMove;
}

void Collisions::buildQuadtree()
{
    m_proxies = m_staticProxies;
    m_processedShapePairs.clear();
    m_processedTriggerPairs.clear();

    if (!hasValidWorldBounds())
    {
        m_quadRoot = nullptr;
        m_proxies.clear();
        return;
    }

    if (m_staticQuadRoot)
    {
        m_quadRoot = m_staticQuadRoot->clone();
    }
    else
    {
        m_quadRoot = std::make_unique<Quadtree>(m_worldCenter, m_worldSize);
    }

    for (auto [entityID, collider, transform] :
         m_world.constView<CCollider, CTransform>(ecs::Exclude<CStatic>{}))
    {
        for (size_t shapeIndex = 0; shapeIndex < collider.shapes.size();
             ++shapeIndex)
        {
            const ColliderShape& shape = collider.shapes[shapeIndex];
            insertColliderProxy(entityID, shapeIndex, shape, transform, false,
                                m_proxies, *m_quadRoot);
        }
    }
}

void Collisions::processQuadtreeLeaf(
    const std::vector<size_t>& proxyIndices, const ContactHandler& respond)
{
    for (size_t a = 0; a < proxyIndices.size(); ++a)
    {
        const size_t proxyIndexA = proxyIndices[a];
        const ColliderProxy& proxyA = m_proxies[proxyIndexA];

        for (size_t b = a + 1; b < proxyIndices.size(); ++b)
        {
            const size_t proxyIndexB = proxyIndices[b];
            const ColliderProxy& proxyB = m_proxies[proxyIndexB];

            if (proxyA.entity == proxyB.entity)
            {
                continue;
            }

            if (proxyA.isStatic && proxyB.isStatic)
            {
                continue;
            }

            const uint64_t shapePair = pairKey(proxyIndexA, proxyIndexB);
            if (!m_processedShapePairs.insert(shapePair).second)
            {
                continue;
            }

            if (!layersMatch(proxyA, proxyB) || !aabbIntersects(proxyA, proxyB))
            {
                continue;
            }

            if (proxyA.isTrigger || proxyB.isTrigger)
            {
                const uint64_t triggerPair = triggerPairKey(proxyA, proxyB);
                if (m_processedTriggerPairs.insert(triggerPair).second)
                {
                    respond({proxyA.entity, proxyB.entity, proxyA.layer,
                             proxyB.layer, {0, 0}, true});
                }
                continue;
            }

            const Vec2 overlap = collisionOverlap(proxyA, proxyB);
            resolveBodyCollision(m_world, proxyA.entity, proxyB.entity, overlap);
            respond({proxyA.entity, proxyB.entity, proxyA.layer, proxyB.layer,
                     overlap, false});
        }
    }
}

void Collisions::setWorldBounds(Vec2 center, Vec2 size)
{
    m_worldCenter = center;
    m_worldSize = size;
    if (!hasValidWorldBounds())
    {
        m_quadRoot = nullptr;
        m_staticQuadRoot = nullptr;
        m_staticProxies.clear();
        return;
    }
    m_staticProxies.clear();
    m_staticQuadRoot = std::make_unique<Quadtree>(m_worldCenter, m_worldSize);
    m_quadRoot = m_staticQuadRoot->clone();
}

void Collisions::rebuildStaticQuadtree()
{
    m_staticProxies.clear();
    if (!hasValidWorldBounds())
    {
        m_staticQuadRoot = nullptr;
        m_quadRoot = nullptr;
        return;
    }

    m_staticQuadRoot = std::make_unique<Quadtree>(m_worldCenter, m_worldSize);
    for (auto [entityID, collider, transform, staticMarker] :
         m_world.constView<CCollider, CTransform, CStatic>())
    {
        for (size_t shapeIndex = 0; shapeIndex < collider.shapes.size();
             ++shapeIndex)
        {
            const ColliderShape& shape = collider.shapes[shapeIndex];
            insertColliderProxy(entityID, shapeIndex, shape, transform, true,
                                m_staticProxies, *m_staticQuadRoot);
        }
    }

    m_quadRoot = m_staticQuadRoot->clone();
    m_proxies = m_staticProxies;
}

void Collisions::step(const ContactHandler& respond)
{
    buildQuadtree();
    if (!m_quadRoot)
    {
        return;
    }

    auto quadVector = m_quadRoot->createQuadtreeVector();

    for (const auto& quadleaf : quadVector)
    {
        processQuadtreeLeaf(quadleaf->getObjects(), respond);
    }
}
} // namespace motor
