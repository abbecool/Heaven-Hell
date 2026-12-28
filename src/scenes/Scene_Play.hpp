#pragma once

#include "ecs/Components.hpp"
#include "physics/CollisionManager.hpp"
#include "physics/InventoryManager.hpp"
#include "story/StoryManager.hpp"
#include "physics/Camera.hpp"
#include "scenes/Scene.hpp"
#include "scenes/Scene_Pause.hpp"
#include "scenes/Scene_Finish.hpp"
#include "physics/Level_Loader.hpp"
#include "story/EventBus.hpp"
#include "story/GameSave.hpp"
#include "world/WorldLayout.hpp"

#include <memory>
#include <cstddef>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <unordered_set>

class Scene_Play : public Scene
{
protected:
    friend class LevelLoader;
    EntityID m_player;
    std::string m_playerDefinition = "player";
    std::string m_levelPath;

    CollisionManager m_collisionManager;
    InventoryManager m_inventoryManager;
    StoryManager m_storyManager;
    LevelLoader m_levelLoader;
    EventBus m_eventBus;
    GameSave m_saveRepository;
    nlohmann::json m_loadedSave;
    std::unordered_map<EntityID, std::size_t> m_placedEntities;
    std::unordered_set<std::size_t> m_removedPlacements;
    std::unordered_map<std::size_t, nlohmann::json> m_restoredEntities;
    std::size_t m_playerPlacement = static_cast<std::size_t>(-1);

    float m_zoomStep = 2;
    Vec2 m_levelSize;
    bool m_newGame;
    bool m_playerHealthCritical = false;

    struct LowHealthOverlayConfig
    {
        Color color{100, 0, 0, 255};
        float centerTransparency = 0.15f;
        float edgeTransparency = 0.75f;
        float pulseSpeed = 0.04f;
        float pulseMin = 0.35f;
        float pulseMax = 0.95f;
    } m_lowHealthOverlayConfig;

    std::unordered_map<std::string, std::unordered_set<std::string>>
        m_damageToEnemyMap = {{"fire", {"grass"}},
                              {"water", {"fire"}},
                              {"ice", {"water"}},
                              {"explosive", {"rock"}},
                              {"piercing", {"shielded"}}};

    void loadActiveLayout();
    void saveGame();
    void restoreSavedWorld();

    EntityID spawnPlayer();
    EntityID spawnShadow(EntityID parentID,
                         const CShadow& shadowConfig = CShadow{});
    void sLoader();
    void sAttack();
    void sAI();
    void sMovement();
    void sCollision();
    void sStatus();
    void sAnimation();
    void sRender();
    void sRenderHealth();
    void sRenderCurrency();
    void sRenderInventory();
    void sRenderUI();
    void sAudio();
    void printHoveredEntityComponents();
    void onTerrainChanged() override;

    void sDoAction(const Action&) override;
    void onEnd() override;
    void togglePause();
    const Item* findItemFromJson(const json& itemRef) const;
    void loadInventoryFromJson(EntityID entity, const json& inventoryJson);
    float activeItemUseRange(EntityID entity);
    bool useActiveConsumable(EntityID entity);
    void updateActiveItem(EntityID entity, int newActiveItem);
    void changePlayerState(EntityID entity, PlayerState s);
    void startAttack(EntityID attackerID, Vec2 direction, CWeapon& weapon);
    void finishAttack(EntityID attackerID, CAttackState& attackState,
                      const CWeapon* weapon);
    bool hasLineOfSight(Vec2 origin, Vec2 target);
    bool rayIntersectsAABB(Vec2 origin, Vec2 dir, float maxDist, Vec2 boxMin,
                           Vec2 boxMax);
    void tickPatrol(CAIAgent& agent, Vec2 pos, CInput& intent);

public:
    Scene_Play(Game* game, std::string path, bool newGame);
    Vec2 getCameraPosition() override;

    EntityID spawnProjectile(EntityID attackerID, Vec2 direction,
                             const CWeapon& weapon);
    EntityID spawnHitbox(EntityID attackerID, Vec2 direction,
                         const CWeapon& weapon);
    void destroyProjectile(EntityID projectileID);
    void updateSwimmingState(
        const std::unordered_set<EntityID>& activeWaterEntities);
    EntityID spawnSwimming(EntityID entityID);
    bool tryPossess(EntityID playerID, EntityID mobID);
    bool addItemToInventory(EntityID player, const Item& item);

    bool addCurrencyToPlayer(int amount);
    bool addCurrencyToPlayer(const Item& item);
    void updateActiveItem(int newActiveItem);
    void update() override;
    void setPaused(bool);

    StoryManager& getStoryManager()
    {
        return m_storyManager;
    }

    InventoryManager& getInventoryManager()
    {
        return m_inventoryManager;
    }

    EntityID SpawnFromJSON(std::string name, Vec2 pos);
    EntityID Spawn(std::string name, Vec2 pos);
    EntityID DropItem(const Item& item, Vec2 position);

    // Story events are always delivered to StoryManager before optional listeners.
    void onItemPickedUp(const std::string& itemName)
    {
        Emit(Event{EventType::ItemPickedUp, itemName});
    }

    void onEnemyKilled(const std::string& itemName)
    {
        Emit(Event{EventType::EntityKilled, itemName});
    }

    void Emit(const Event& e)
    {
        m_storyManager.onEvent(e);
        m_eventBus.emit(e);
    }

    void onFinish();
    void OnPlayerDeath();
    EntityID changePlayerID(EntityID otherID);
};
