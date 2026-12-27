#pragma once

#include <array>
#include <functional>
#include <memory>
#include <unordered_set>
#include <vector>

#include "ecs/Components.hpp"
#include "ecs/ECS.hpp"
#include "ecs/Entity.hpp"
#include "motor/Collisions.hpp"
#include "render/RenderBackend.hpp"

class Scene_Play;

using Handler = std::function<void(Entity, Entity, Vec2)>;
using CollisionMatrix = std::array<std::array<Handler, MAX_LAYERS>, MAX_LAYERS>;

class CollisionManager
{
private:
    ECS* m_ECS = nullptr;
    Scene_Play* m_scene = nullptr;
    CollisionMatrix m_solidHandlers{};
    CollisionMatrix m_triggerHandlers{};
    motor::Collisions m_collisions;
    std::unordered_set<EntityID> m_entitiesInWater;

    static uint8_t layerIndex(CollisionMask layer);

    void registerSolidHandler(CollisionMask layerA, CollisionMask layerB,
                              Handler handler);
    void registerTriggerHandler(CollisionMask layerA, CollisionMask layerB,
                                Handler handler);
    void dispatch(CollisionMatrix& matrix, EntityID entityA,
                  CollisionMask layerA, EntityID entityB, CollisionMask layerB,
                  Vec2 overlap);

    bool talkToNPC(Entity player, Entity friendly);
    bool addItemToInventory(Entity player, const Item& item);
    void showLootLabel(Entity loot, const std::string& name);
    void handleDamageHitbox(Entity entityA, Entity entityB, Vec2 overlap);
    void handlePlayerFriendly(Entity player, Entity friendly, Vec2 overlap);
    void handlePlayerLoot(Entity player, Entity loot, Vec2 overlap);
    void handlePlayerArea(Entity player, Entity area, Vec2 overlap);
    void handleMobWater(Entity mob, Entity water, Vec2 overlap);

public:
    CollisionManager(ECS* ecs, Scene_Play* scene);

    void setWorldBounds(Vec2 center, Vec2 size)
    {
        m_collisions.setWorldBounds(center, size);
    }
    void rebuildStaticQuadtree() { m_collisions.rebuildStaticQuadtree(); }
    void doCollisions();
    void renderQuadtree(RenderBackend& renderer);
};
