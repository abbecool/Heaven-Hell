#pragma once

#include "motor/Components.hpp"
#include "motor/EntityID.hpp"
#include "motor/Hierarchy.hpp"
#include "motor/Vec2.hpp"
#include "motor/SpriteDefinition.hpp"
#include "physics/InventoryManager.hpp"
#include "motor/RenderTypes.hpp"
#include "story/EventBus.hpp"

#include <memory>
#include <cstddef>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <unordered_set>
#include <unordered_map>
#include <functional>
#include <bitset>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>
#include <string>

using motor::Color;
using motor::Vec2;

using json = nlohmann::json;

using motor::EntityID;
using motor::CChild;
using motor::ChildLink;
using motor::MAX_LAYERS;
using motor::CollisionMask;
using motor::EMPTY_MASK;
using motor::CTransform;
using motor::CVelocity;
using motor::CPhysicsBody;
using motor::ColliderShape;
using motor::CCollider;
using motor::CLifespan;
using motor::CSprite;
using motor::CAnimation;
using motor::CAudio;
using motor::CName;
using motor::CText;
using motor::CStatic;
using CParent = motor::CParent<Vec2>;

namespace RenderLayer
{
constexpr int ReservedBelowTerrain = 1;
constexpr int TerrainTilesLow = 2;
constexpr int TerrainTilesHigh = 3;
constexpr int GroundShadow = 4;
constexpr int CharacterShadow = 5;
constexpr int PropShadow = 6;
constexpr int Character = 7;
constexpr int GroundItem = 8;
constexpr int WorldProp = 9;
constexpr int Projectile = 10;
constexpr int AttackEffect = 11;
constexpr int Dialog = 12;

constexpr int MenuBackground = 1;
constexpr int MenuTitle = 2;
constexpr int MenuControl = 3;
} // namespace RenderLayer

inline const std::unordered_map<std::string, int> renderLayerMap = {
    {"RESERVED_BELOW_TERRAIN_RENDER_LAYER", RenderLayer::ReservedBelowTerrain},
    {"TERRAIN_TILE_LOW_RENDER_LAYER", RenderLayer::TerrainTilesLow},
    {"TERRAIN_TILE_HIGH_RENDER_LAYER", RenderLayer::TerrainTilesHigh},
    {"GROUND_SHADOW_RENDER_LAYER", RenderLayer::GroundShadow},
    {"GROUND_ITEM_RENDER_LAYER", RenderLayer::GroundItem},
    {"PROP_SHADOW_RENDER_LAYER", RenderLayer::PropShadow},
    {"WORLD_PROP_RENDER_LAYER", RenderLayer::WorldProp},
    {"CHARACTER_SHADOW_RENDER_LAYER", RenderLayer::CharacterShadow},
    {"CHARACTER_RENDER_LAYER", RenderLayer::Character},
    {"PROJECTILE_RENDER_LAYER", RenderLayer::Projectile},
    {"ATTACK_EFFECT_RENDER_LAYER", RenderLayer::AttackEffect},
    {"DIALOG_RENDER_LAYER", RenderLayer::Dialog},
    {"MENU_BACKGROUND_RENDER_LAYER", RenderLayer::MenuBackground},
    {"MENU_TITLE_RENDER_LAYER", RenderLayer::MenuTitle},
    {"MENU_CONTROL_RENDER_LAYER", RenderLayer::MenuControl},
};

inline int renderLayerFromJson(const json& value)
{
    if (value.is_number_integer())
    {
        return value.get<int>();
    }

    if (value.is_string())
    {
        const std::string layerName = value.get<std::string>();
        const auto it = renderLayerMap.find(layerName);
        if (it != renderLayerMap.end())
        {
            return it->second;
        }
        throw std::out_of_range("Unknown render layer: " + layerName);
    }

    throw std::invalid_argument(
        "Render layer must be an integer or render layer name");
}

constexpr CollisionMask PLAYER_LAYER = 1 << 0;     // 000000001, Bit 0
constexpr CollisionMask ENEMY_LAYER = 1 << 1;      // 000000010, Bit 1
constexpr CollisionMask PROJECTILE_LAYER = 1 << 2; // 000000100, Bit 2
constexpr CollisionMask OBSTACLE_LAYER = 1 << 3;   // 000001000, Bit 3
constexpr CollisionMask FRIENDLY_LAYER = 1 << 4;   // 000010000, Bit 4
constexpr CollisionMask DAMAGE_LAYER = 1 << 5;     // 000100000, Bit 5
constexpr CollisionMask WATER_LAYER = 1 << 6;      // 001000000, Bit 6
constexpr CollisionMask LOOT_LAYER = 1 << 7;       // 010000000, Bit 7
constexpr CollisionMask AREA_LAYER = 1 << 8;       // 100000000, Bit 8
constexpr CollisionMask WIZARD_LAYER = 1 << 9;
constexpr CollisionMask DWARF_LAYER = 1 << 10;
constexpr CollisionMask ELF_LAYER = 1 << 11;
constexpr CollisionMask KNIGHT_LAYER = 1 << 12;

inline std::unordered_map<std::string, CollisionMask> componentMaskMap = {
    {"EMPTY_MASK", EMPTY_MASK},         {"PLAYER_LAYER", PLAYER_LAYER},
    {"ENEMY_LAYER", ENEMY_LAYER},       {"PROJECTILE_LAYER", PROJECTILE_LAYER},
    {"OBSTACLE_LAYER", OBSTACLE_LAYER}, {"FRIENDLY_LAYER", FRIENDLY_LAYER},
    {"DAMAGE_LAYER", DAMAGE_LAYER},     {"WATER_LAYER", WATER_LAYER},
    {"LOOT_LAYER", LOOT_LAYER},         {"AREA_LAYER", AREA_LAYER},
};

enum struct PlayerState
{
    STAND = 0,
    RUN_DOWN = 1,
    RUN_RIGHT = 2,
    RUN_UP = 3,
    RUN_LEFT = 4
};

struct CProjectile
{
    EntityID owner = 0;
    Vec2 direction = {1, 0};
    float speed = 200.0f;
    int flightLifetime = 60;
    float createOffset = 12.0f;
    CollisionMask targetMask = ENEMY_LAYER;
    CProjectile() {}
    CProjectile(EntityID projectileOwner, Vec2 projectileDirection)
        : owner(projectileOwner), direction(projectileDirection)
    {
    }
    CProjectile(EntityID projectileOwner, Vec2 projectileDirection,
                float projectileSpeed, int lifetime, float offset,
                CollisionMask targets = ENEMY_LAYER)
        : owner(projectileOwner), direction(projectileDirection),
          speed(projectileSpeed), flightLifetime(lifetime),
          createOffset(offset), targetMask(targets)
    {
    }
};

struct CInput
{
    Vec2 direction = {0, 0};
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool shift = false;
    bool ctrl = false;
    bool interact = false;
    bool use = false;
    bool useHeld = false;

    bool shoot = false;
    bool canShoot = false;
    bool posses = false;
    bool possesHeld = false;
    CInput() {};
};

// Visual-only shadow tuning. Scale is a multiplier of the automatically
// calculated shadow width; offset is expressed in world pixels.
struct CShadow
{
    float scale = 1.0f;
    Vec2 offset = {0, 0};

    CShadow() = default;
    explicit CShadow(const json& j)
        : scale(j.value("scale", 1.0f)),
          offset(j.contains("offset") ? Vec2{j.at("offset")} : Vec2{0, 0})
    {
        if (scale < 0.0f)
        {
            throw std::invalid_argument("CShadow scale cannot be negative");
        }
    }
};

inline CollisionMask collisionMaskFromJson(const json& value)
{
    if (value.is_string())
    {
        return componentMaskMap.at(value.get<std::string>());
    }

    CollisionMask mask = EMPTY_MASK;
    for (const auto& maskStr : value)
    {
        mask |= componentMaskMap.at(maskStr.get<std::string>());
    }
    return mask;
}

inline Color colorFromJson(const json& value)
{
    return Color{static_cast<std::uint8_t>(value.at("r").get<int>()),
                 static_cast<std::uint8_t>(value.at("g").get<int>()),
                 static_cast<std::uint8_t>(value.at("b").get<int>()),
                 static_cast<std::uint8_t>(value.at("a").get<int>())};
}

inline CCollider colliderFromJson(const json& value)
{
    CCollider collider;
    for (const auto& shape : value.at("shapes"))
    {
        collider.shapes.emplace_back(
            shape.value("offset", Vec2{0, 0}), shape.at("size").get<Vec2>(),
            shape.contains("layer") ? collisionMaskFromJson(shape.at("layer")) : EMPTY_MASK,
            shape.contains("targetMask") ? collisionMaskFromJson(shape.at("targetMask")) : EMPTY_MASK,
            shape.contains("debugColor") ? colorFromJson(shape.at("debugColor")) : Color{255, 255, 255, 255},
            shape.value("isTrigger", false));
    }
    return collider;
}

enum class Faction
{
    Demon,
    Enemy,
    Wizard,
    Dwarf,
    Elf,
    Knight,
    Neutral
};

inline Faction factionFromString(const std::string& factionName)
{
    if (factionName == "Demon")
        return Faction::Demon;
    if (factionName == "Enemy")
        return Faction::Enemy;
    if (factionName == "Wizard")
        return Faction::Wizard;
    if (factionName == "Dwarf")
        return Faction::Dwarf;
    if (factionName == "Elf")
        return Faction::Elf;
    if (factionName == "Knight")
        return Faction::Knight;
    if (factionName == "Neutral")
        return Faction::Neutral;
    throw std::invalid_argument("Unknown faction: " + factionName);
}

struct CAllegiance
{
    Faction trueFaction = Faction::Demon;
    Faction perceivedFaction = Faction::Demon;

    CAllegiance() = default;
    explicit CAllegiance(Faction faction)
        : trueFaction(faction), perceivedFaction(faction)
    {
    }
    CAllegiance(Faction actualFaction, Faction currentFaction)
        : trueFaction(actualFaction), perceivedFaction(currentFaction)
    {
    }
    explicit CAllegiance(const json& j)
        : trueFaction(
              factionFromString(j.at("trueFaction").get<std::string>())),
          perceivedFaction(factionFromString(j.value(
              "perceivedFaction", j.at("trueFaction").get<std::string>())))
    {
    }
};

struct CWater
{
    bool isDeep = false; // Differentiates deep vs shallow water
    CWater() {}
    explicit CWater(bool d) : isDeep(d) {}
};

struct CSwimming
{
    EntityID childEntity = 0;

    CSwimming() = default;
    explicit CSwimming(EntityID child) : childEntity(child) {}
};

struct CCurrency
{
    int value = 0;
    CCurrency() {}
    explicit CCurrency(const json& j) : value(j.value("value", 0)) {}
};

struct CHealth
{
    int HP = 6;
    int HP_max = 6;
    int i_frames = 30;
    std::size_t damage_frame = 0;
    std::unordered_set<std::string> HPType;
    CHealth() {}
    CHealth(int hp, int hp_max, int hrt_frms)
        : HP(hp), HP_max(hp_max), i_frames(hrt_frms)
    {
    }
    explicit CHealth(const json& j)
    {
        HP = j["HP"];
        HP_max = j["HP_max"];
        i_frames = j["i_frames"];
        if (j.contains("type"))
            for (auto& t : j["type"])
                HPType.insert(t);
    }
};

struct CDamageFlash
{
    int framesRemaining = 8;
    int totalFrames = 8;

    CDamageFlash() {}
    explicit CDamageFlash(int frames) : framesRemaining(frames), totalFrames(frames) {}

    void reset()
    {
        framesRemaining = totalFrames;
    }

    float whiteTint() const
    {
        if (totalFrames <= 0 || framesRemaining <= 0)
        {
            return 0.0f;
        }
        return std::clamp(static_cast<float>(framesRemaining) /
                              static_cast<float>(totalFrames),
                          0.0f, 1.0f);
    }
};

struct CActiveHitboxLifetime
{
    int framesRemaining = 15;

    CActiveHitboxLifetime() {}
    explicit CActiveHitboxLifetime(int frames) : framesRemaining(frames) {}
};

struct CState
{
    PlayerState state = PlayerState::STAND;
    PlayerState preState = PlayerState::STAND;
    PlayerState facing = PlayerState::RUN_DOWN;
    bool changeAnimate = true;
    CState() {}
    explicit CState(const PlayerState s) : state(s), preState(s), facing(s) {}
};

enum class ProjectilePhase
{
    Flying,
    Destroying
};

struct CProjectileState
{
    ProjectilePhase phase = ProjectilePhase::Flying;
    CProjectileState() {}
    explicit CProjectileState(ProjectilePhase projectilePhase) : phase(projectilePhase)
    {
    }
};
struct CDamage
{
    int damage;
    std::unordered_set<std::string> damageType;
    CDamage() {}
    explicit CDamage(int dmg) : damage(dmg) {}
    CDamage(int dmg, std::unordered_set<std::string> dmgType)
        : damage(dmg), damageType(dmgType)
    {
    }
};

// Editor-only metadata. Preview entities intentionally have no gameplay
// components; this is the information persisted back into a world layout.
struct CEditorPlacement
{
    std::string definition;
    int x = 0;
    int y = 0;

    CEditorPlacement() = default;
    CEditorPlacement(std::string placementDefinition, int gridX, int gridY)
        : definition(std::move(placementDefinition)), x(gridX), y(gridY)
    {
    }
};

struct CAttackHitbox
{
    EntityID owner = 0;
    std::unordered_set<EntityID> hitEntities;

    CAttackHitbox() {}
    explicit CAttackHitbox(EntityID ownerID) : owner(ownerID) {}
};

struct CAttackState
{
    Vec2 direction = {1, 0};
    int attackHitFrame = 0;
    int animationFrameCount = 1;
    int animationFrameDuration = 1;
    int elapsedFrames = 0;
    bool hasFired = false;
    bool hasAnimationOverride = false;
    bool hadAnimation = false;
    CSprite previousSprite;
    CAnimation previousAnimation;

    CAttackState() {}
    explicit CAttackState(Vec2 attackDirection) : direction(attackDirection) {}

    int hitGameFrame() const
    {
        return std::max(0, attackHitFrame * animationFrameDuration);
    }

    int totalGameFrames() const
    {
        return std::max(1, animationFrameCount * animationFrameDuration);
    }

    int finishGameFrame() const
    {
        return std::max(1, totalGameFrames() - 1);
    }
};

enum class PossessState
{
    Drain,
    Possess
};

struct CPossessable
{
    int level = 10;
    int duration = 120;
    int timeLeft = 120;
    int lifeForce = 0;
    PossessState state = PossessState::Drain;

    CPossessable() {}
    explicit CPossessable(int l) : level(l) {}
    explicit CPossessable(const json& j)
    {
        if (j.is_number())
        {
            level = j;
        }
        else if (j.contains("level"))
        {
            level = j["level"];
        }
    }
};

enum class AIStateType
{
    Patrol,
    Chase,
    Investigate
};

struct CAIAgent
{
    // --- Sight ---
    float sightRange = 200.0f;
    bool canSeePlayer = false;

    // --- Memory ---
    Vec2 lastKnownPlayerPos = {0, 0};
    int memoryTimer = 0;
    int memoryDuration = 240; // frames before giving up investigation

    // --- Patrol ---
    Vec2 spawnPos = {0, 0};
    float patrolRadius = 96.0f;
    Vec2 patrolTarget = {0, 0};
    bool hasPatrolTarget = false;
    int patrolWaitTimer = 0;
    int patrolWaitDuration = 90; // frames to stand still between patrol points

    // --- State ---
    AIStateType state = AIStateType::Patrol;

    CAIAgent() {}
    explicit CAIAgent(const json& j)
    {
        sightRange = j.value("sightRange", 200.0f);
        patrolRadius = j.value("patrolRadius", 96.0f);
        memoryDuration = j.value("memoryDuration", 240);
        patrolWaitDuration = j.value("patrolWaitDuration", 90);
    }
};

struct CItem
{
    int itemID;
    bool hasPickupModeOverride = false;
    PickupMode pickupModeOverride = PickupMode::Manual;

    explicit CItem(int id) : itemID(id) {}
    CItem(int id, PickupMode mode)
        : itemID(id), hasPickupModeOverride(true), pickupModeOverride(mode)
    {
    }
};

struct CInventory
{
    static constexpr int DefaultSlotCount = 3;

    Item activeItem;
    std::vector<Item> items;

    int size() const
    {
        return static_cast<int>(items.size());
    }

    explicit CInventory(int slotCount = DefaultSlotCount)
        : items(static_cast<std::size_t>(std::max(1, slotCount)))
    {
        activeItem.index = 0;
        int index = 0;
        for (Item& item : items)
        {
            item.index = index;
            index++;
        }
    }
};

struct CKnockback
{
    int duration = 0;
    int magnitude = 0;
    Vec2 direction = {0, 0};
    int timeElapsed = 0;

    CKnockback() {}
    CKnockback(int dur, int mag, Vec2 dir)
        : duration(dur), magnitude(mag), direction(dir)
    {
    }
};

enum struct WeaponType
{
    Melee,
    Projectile,
    AoE
};

struct CWeapon
{
    int damage = 1;
    int speed = 600;
    int delay = 0;
    int range = 180;
    std::string attackAnimation;
    int attackAnimationRow = -1;
    int attackHitFrame = 0;
    std::string hitboxSprite = "sword";
    std::string hitboxAnimation;
    int hitboxActiveFrames = 15;
    WeaponType weaponType = WeaponType::Projectile;
    CollisionMask targetMask = ENEMY_LAYER;

    CWeapon() {}
    CWeapon(int damage, int speed, int range)
        : damage(damage), speed(speed), range(range)
    {
    }

    CWeapon(int damage, int speed, int range, WeaponType type,
            CollisionMask mask = ENEMY_LAYER)
        : damage(damage), speed(speed), range(range), weaponType(type),
          targetMask(mask)
    {
    }

    explicit CWeapon(const json& j)
    {
        damage = j["damage"];
        speed = j["speed"];
        delay = j["speed"]; // intentional
        range = j["range"];
        attackAnimation = j.value("attackAnimation", "");
        attackAnimationRow = j.value("attackAnimationRow", attackAnimationRow);
        attackHitFrame = j.value("attackHitFrame", attackHitFrame);
        hitboxSprite = j.value("hitboxSprite", hitboxSprite);
        hitboxAnimation = j.value("hitboxAnimation", "");
        hitboxActiveFrames = j.value("hitboxActiveFrames", hitboxActiveFrames);
        static const std::unordered_map<std::string, WeaponType> wMap = {
            {"Melee", WeaponType::Melee},
            {"Projectile", WeaponType::Projectile},
            {"AoE", WeaponType::AoE}};
        weaponType = wMap.at(j["type"]);
        if (j.contains("mask"))
        {
            targetMask = EMPTY_MASK;
            for (const auto& maskStr : j["mask"])
            {
                targetMask = targetMask |
                             componentMaskMap.at(maskStr.get<std::string>());
            }
        }
    }
};

struct CEvent
{
    int questID = 0;
    Event event;

    CEvent() {}
    explicit CEvent(Event e) : event(e) {}
};

struct CChunk
{
};
