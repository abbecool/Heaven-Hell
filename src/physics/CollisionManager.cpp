#include "physics/CollisionManager.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "ecs/ScriptableEntity.hpp"
#include "scenes/Scene_Play.hpp"

namespace
{

bool isFlyingProjectile(Entity projectile)
{
    return projectile.hasComponent<CProjectileState>() &&
           projectile.getComponent<CProjectileState>().phase ==
               ProjectilePhase::Flying;
}

void flashDamage(Entity target)
{
    constexpr int DamageFlashFrames = 8;
    if (target.hasComponent<CDamageFlash>())
    {
        target.getComponent<CDamageFlash>().reset();
        return;
    }
    target.addComponent<CDamageFlash>(DamageFlashFrames);
}

void applyDamage(Entity target, int damage)
{
    target.getComponent<CHealth>().HP -= damage;
    flashDamage(target);
}

void handleProjectileHit(Scene_Play* scene, Entity target, Entity projectile)
{
    if (!isFlyingProjectile(projectile) ||
        !projectile.hasComponent<CProjectile>() ||
        !projectile.hasComponent<CDamage>() || !target.hasComponent<CHealth>())
    {
        return;
    }

    if (target.getID() == projectile.getComponent<CProjectile>().owner)
    {
        return;
    }

    applyDamage(target, projectile.getComponent<CDamage>().damage);
    scene->destroyProjectile(projectile.getID());
}

} // namespace

uint8_t CollisionManager::layerIndex(CollisionMask layer)
{
    const auto value = layer.to_ulong();
    if (value == 0)
    {
        return 0;
    }
    return static_cast<uint8_t>(std::log2(static_cast<double>(value)));
}

void CollisionManager::registerSolidHandler(CollisionMask layerA,
                                            CollisionMask layerB,
                                            Handler handler)
{
    uint8_t indexA = layerIndex(layerA);
    uint8_t indexB = layerIndex(layerB);

    if (indexA > indexB)
    {
        std::swap(indexA, indexB);
    }
    m_solidHandlers[indexA][indexB] = handler;
}

void CollisionManager::registerTriggerHandler(CollisionMask layerA,
                                              CollisionMask layerB,
                                              Handler handler)
{
    uint8_t indexA = layerIndex(layerA);
    uint8_t indexB = layerIndex(layerB);

    if (indexA > indexB)
    {
        std::swap(indexA, indexB);
    }
    m_triggerHandlers[indexA][indexB] = handler;
}

void CollisionManager::dispatch(CollisionMatrix& matrix, EntityID entityIDA,
                                CollisionMask layerA, EntityID entityIDB,
                                CollisionMask layerB, Vec2 overlap)
{
    uint8_t indexA = layerIndex(layerA);
    uint8_t indexB = layerIndex(layerB);

    if (indexA > indexB)
    {
        std::swap(entityIDA, entityIDB);
        std::swap(indexA, indexB);
        overlap *= -1.0f;
    }

    Entity entityA = {entityIDA, m_ECS};
    Entity entityB = {entityIDB, m_ECS};

    if (matrix[indexA][indexB])
    {
        matrix[indexA][indexB](entityA, entityB, overlap);
    }
}

CollisionManager::CollisionManager(ECS* ecs, Scene_Play* scene)
    : m_ECS(ecs), m_scene(scene), m_collisions(*ecs)
{
    registerSolidHandler(ENEMY_LAYER, PROJECTILE_LAYER,
                         [this](Entity enemy, Entity projectile, Vec2)
                         { handleProjectileHit(m_scene, enemy, projectile); });
    registerSolidHandler(PLAYER_LAYER, PROJECTILE_LAYER,
                         [this](Entity player, Entity projectile, Vec2)
                         { handleProjectileHit(m_scene, player, projectile); });
    registerSolidHandler(
        FRIENDLY_LAYER, PROJECTILE_LAYER,
        [this](Entity projectile, Entity friendly, Vec2)
        { handleProjectileHit(m_scene, friendly, projectile); });
    registerSolidHandler(PROJECTILE_LAYER, OBSTACLE_LAYER,
                         [this](Entity projectile, Entity, Vec2)
                         {
                             if (!isFlyingProjectile(projectile))
                             {
                                 return;
                             }
                             m_scene->destroyProjectile(projectile.getID());
                         });

    registerTriggerHandler(PLAYER_LAYER, FRIENDLY_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handlePlayerFriendly(a, b, overlap); });
    registerTriggerHandler(PLAYER_LAYER, ENEMY_LAYER,
                           [this](Entity a, Entity b, Vec2)
                           { m_scene->tryPossess(a.getID(), b.getID()); });
    registerTriggerHandler(PLAYER_LAYER, LOOT_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handlePlayerLoot(a, b, overlap); });
    registerTriggerHandler(PLAYER_LAYER, AREA_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handlePlayerArea(a, b, overlap); });
    registerTriggerHandler(FRIENDLY_LAYER, WATER_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleMobWater(a, b, overlap); });
    registerTriggerHandler(ENEMY_LAYER, WATER_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleMobWater(a, b, overlap); });
    registerTriggerHandler(PLAYER_LAYER, WATER_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleMobWater(a, b, overlap); });
    registerTriggerHandler(DAMAGE_LAYER, ENEMY_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleDamageHitbox(a, b, overlap); });
    registerTriggerHandler(DAMAGE_LAYER, PLAYER_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleDamageHitbox(a, b, overlap); });
    registerTriggerHandler(DAMAGE_LAYER, FRIENDLY_LAYER,
                           [this](Entity a, Entity b, Vec2 overlap)
                           { handleDamageHitbox(a, b, overlap); });
}

void CollisionManager::doCollisions()
{
    m_entitiesInWater.clear();
    m_collisions.step([this](const motor::Contact& contact)
    {
        dispatch(contact.trigger ? m_triggerHandlers : m_solidHandlers,
                 contact.first, contact.firstLayer, contact.second,
                 contact.secondLayer, contact.overlap);
    });

    if (m_scene)
    {
        m_scene->updateSwimmingState(m_entitiesInWater);
    }
}

void CollisionManager::renderQuadtree(RenderBackend& renderer)
{
    auto* tree = m_collisions.tree();
    if (!tree)
    {
        return;
    }
    for (const auto& leaf : tree->createQuadtreeVector())
    {
        const auto size = leaf->getSize();
        const auto corner = leaf->getPos() - size / 2;
        renderer.drawWorldRect({corner.x, corner.y, size.x, size.y},
                               {255, 0, 0, 255});
    }
}

void CollisionManager::handleDamageHitbox(Entity entityA, Entity entityB, Vec2)
{
    Entity hitbox = entityA;
    Entity target = entityB;
    if (!hitbox.hasComponent<CAttackHitbox>())
    {
        std::swap(hitbox, target);
    }

    if (!hitbox.hasComponent<CAttackHitbox>() ||
        !hitbox.hasComponent<CDamage>() || !target.hasComponent<CHealth>())
    {
        return;
    }

    CAttackHitbox& attackHitbox = hitbox.getComponent<CAttackHitbox>();
    const EntityID targetID = target.getID();
    if (targetID == attackHitbox.owner ||
        attackHitbox.hitEntities.find(targetID) !=
            attackHitbox.hitEntities.end())
    {
        return;
    }

    attackHitbox.hitEntities.insert(targetID);
    applyDamage(target, hitbox.getComponent<CDamage>().damage);
}

bool CollisionManager::talkToNPC(Entity player, Entity friendly)
{
    if (!player.hasComponent<CInput>())
    {
        return false;
    }
    if (!player.getComponent<CInput>().interact)
    {
        return false;
    }

    std::string name = friendly.getComponent<CName>().name;
    std::string currentDialog = m_scene->getStoryManager().getDialog(name);

    bool hasDialog = false;
    if (friendly.hasComponent<CChild>())
    {
        for (const auto& childLink : friendly.getComponent<CChild>().children)
        {
            if (m_ECS->isAlive(childLink.child) &&
                m_ECS->hasComponent<CText>(childLink.child))
            {
                hasDialog = true;
                break;
            }
        }
    }

    if (!hasDialog)
    {
        m_scene->SpawnDialog(currentDialog, 16, "Minecraft", friendly.getID());
    }
    m_scene->Emit(Event{EventType::DialogueFinished, name});
    return true;
}

void CollisionManager::handlePlayerFriendly(Entity player, Entity friendly,
                                            Vec2)
{
    if (talkToNPC(player, friendly))
    {
        return;
    }
    m_scene->tryPossess(player.getID(), friendly.getID());
}

bool CollisionManager::addItemToInventory(Entity player, const Item& item)
{
    if (!player.hasComponent<CInventory>())
    {
        return false;
    }

    auto& inventory = player.getComponent<CInventory>();
    auto& activeItem = inventory.activeItem;
    for (int i = 0; i < inventory.size(); ++i)
    {
        auto& slot = inventory.items[i];
        if (slot.id != -1)
        {
            continue;
        }

        int index = slot.index;
        slot = item;
        slot.index = index;
        if (index == activeItem.index)
        {
            m_scene->updateActiveItem(index);
        }
        return true;
    }

    if (!player.hasComponent<CTransform>())
    {
        return false;
    }

    const int activeIndex = activeItem.index;
    if (activeIndex < 0 || activeIndex >= inventory.size())
    {
        return false;
    }

    Item droppedItem = inventory.items[activeIndex];
    if (droppedItem.id == -1)
    {
        return false;
    }

    EntityID droppedID =
        m_scene->DropItem(droppedItem, player.getComponent<CTransform>().pos);
    if (droppedID == static_cast<EntityID>(-1))
    {
        return false;
    }

    inventory.items[activeIndex] = item;
    inventory.items[activeIndex].index = activeIndex;
    m_scene->updateActiveItem(activeIndex);
    return true;
}

void CollisionManager::showLootLabel(Entity loot, const std::string& name)
{
    constexpr int LabelLifespan = 16;

    if (loot.hasComponent<CChild>())
    {
        for (const auto& childLink : loot.getComponent<CChild>().children)
        {
            if (!m_ECS->isAlive(childLink.child) ||
                !m_ECS->hasComponent<CText>(childLink.child))
            {
                continue;
            }

            CText& label = m_ECS->getComponent<CText>(childLink.child);
            label.text = name;
            if (m_ECS->hasComponent<CLifespan>(childLink.child))
            {
                m_ECS->getComponent<CLifespan>(childLink.child).lifespan =
                    LabelLifespan;
            }
            else
            {
                m_ECS->addComponent<CLifespan>(childLink.child, LabelLifespan);
            }
            return;
        }
    }

    m_scene->SpawnTextBox(name, 12, "Minecraft", loot.getID(), Vec2{0, -24},
                          LabelLifespan);
}

void CollisionManager::handlePlayerLoot(Entity player, Entity loot, Vec2)
{
    if (!loot.hasComponent<CName>() || !loot.hasComponent<CItem>())
    {
        return;
    }

    std::string name = loot.getComponent<CName>().name;
    int itemID = loot.getComponent<CItem>().itemID;
    Item item = m_scene->getInventoryManager().getItem(itemID);
    CItem& lootItem = loot.getComponent<CItem>();
    const PickupMode pickupMode = lootItem.hasPickupModeOverride
                                      ? lootItem.pickupModeOverride
                                      : item.pickupMode;
    const bool isCurrency = item.type == ItemType::Currency;

    if (!isCurrency || pickupMode == PickupMode::Manual)
    {
        showLootLabel(loot, item.name);
    }

    if (pickupMode == PickupMode::Manual)
    {
        if (!player.hasComponent<CInput>() ||
            !player.getComponent<CInput>().interact)
        {
            return;
        }
    }

    if (isCurrency)
    {
        if (!m_scene->addCurrencyToPlayer(item))
        {
            return;
        }
        loot.removeEntity();
        loot.addComponent<CAudio>("loot_pickup");
        if (pickupMode == PickupMode::Manual && player.hasComponent<CInput>())
        {
            player.getComponent<CInput>().interact = false;
        }
        return;
    }

    if (!addItemToInventory(player, item))
    {
        return;
    }
    loot.removeEntity();
    loot.addComponent<CAudio>("loot_pickup");
    if (player.hasComponent<CInput>())
    {
        player.getComponent<CInput>().interact = false;
    }
    m_scene->Emit(Event{EventType::ItemPickedUp, name});
    return;
}

void CollisionManager::handlePlayerArea(Entity, Entity area, Vec2)
{
    if (!area.hasComponent<CEvent>())
    {
        return;
    }
    Event event = area.getComponent<CEvent>().event;
    m_scene->Emit(event);
    return;
}

void CollisionManager::handleMobWater(Entity mob, Entity, Vec2)
{
    m_entitiesInWater.insert(mob.getID());
    if (m_scene)
    {
        m_scene->spawnSwimming(mob.getID());
    }

    if (mob.hasComponent<CVelocity>())
    {
        mob.getComponent<CVelocity>().vel /= 2;
    }
    return;
}
