#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_set>
#include <vector>

#include "motor/Components.hpp"
#include "motor/ECS.hpp"
#include "motor/Quadtree.hpp"

namespace motor
{
std::uint8_t layerIndex(CollisionMask layer);

struct Contact
{
    EntityID first, second;
    CollisionMask firstLayer, secondLayer;
    Vec2 overlap;
    bool trigger;
};

using ContactHandler = std::function<void(const Contact&)>;

void resolveBodyCollision(ECS<Vec2>& world, EntityID entityA, EntityID entityB,
                          const Vec2& overlap);

struct ColliderProxy
{
    EntityID entity = 0;
    std::size_t shapeIndex = 0;
    Vec2 center = {0, 0};
    Vec2 prevCenter = {0, 0};
    Vec2 size = {0, 0};
    Vec2 halfSize = {0, 0};
    CollisionMask layer = EMPTY_MASK;
    CollisionMask targetMask = EMPTY_MASK;
    bool isTrigger = false;
    bool isStatic = false;
};

class Collisions
{
    ECS<Vec2>& m_world;
    std::unique_ptr<Quadtree> m_quadRoot;
    std::unique_ptr<Quadtree> m_staticQuadRoot;
    Vec2 m_worldCenter = {0, 0};
    Vec2 m_worldSize = {0, 0};
    std::vector<ColliderProxy> m_proxies;
    std::vector<ColliderProxy> m_staticProxies;
    std::unordered_set<std::uint64_t> m_processedShapePairs;
    std::unordered_set<std::uint64_t> m_processedTriggerPairs;

    static std::uint64_t pairKey(std::size_t first, std::size_t second);
    static std::uint64_t triggerPairKey(const ColliderProxy& first,
                                   const ColliderProxy& second);
    static bool layersMatch(const ColliderProxy& first,
                            const ColliderProxy& second);
    static bool aabbIntersects(const ColliderProxy& first,
                               const ColliderProxy& second);

    bool hasValidWorldBounds() const;
    void insertColliderProxy(EntityID entityID, std::size_t shapeIndex,
                             const ColliderShape& shape,
                             const CTransform& transform, bool isStatic,
                             std::vector<ColliderProxy>& proxies,
                             Quadtree& tree);
    Vec2 calculateDelta(Vec2 aPos, Vec2 aSize, Vec2 bPos, Vec2 bSize) const;
    Vec2 calculateHorizontalMovement(const Vec2& aPos, const Vec2& aSize,
                                     const Vec2& bPos, const Vec2& bSize,
                                     const Vec2& overlap,
                                     const Vec2& prevOverlap) const;
    Vec2 calculateVerticalMovement(const Vec2& aPos, const Vec2& aSize,
                                   const Vec2& bPos, const Vec2& bSize,
                                   const Vec2& overlap,
                                   const Vec2& prevOverlap) const;
    Vec2 collisionOverlap(const ColliderProxy& first,
                          const ColliderProxy& second) const;

    void buildQuadtree();
    void processQuadtreeLeaf(const std::vector<std::size_t>& proxyIndices,
                             const ContactHandler& respond);

public:
    explicit Collisions(ECS<Vec2>& world) : m_world(world) {}
    void setWorldBounds(Vec2 center, Vec2 size);
    void rebuildStaticQuadtree();
    // Respond immediately after each trigger or resolved solid. Later
    // resolutions see ECS changes, while shape bounds stay fixed for the step.
    void step(const ContactHandler& respond);
    void forEachLeafBounds(const std::function<void(Vec2, Vec2)>& visit) const;
};
} // namespace motor
