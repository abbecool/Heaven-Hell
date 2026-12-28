#pragma once

#include "ecs/Components.hpp"
#include "scenes/Scene.hpp"

#include <memory>
#include <string>

class Scene_Menu : public Scene
{
    struct PlayerConfig
    {
        float X = 0.0f;
        float Y = 0.0f;
        float CX = 0.0f;
        float CY = 0.0f;
        float SPEED = 0.0f;
        float MAXSPEED = 0.0f;
        float JUMP = 0.0f;
        float GRAVITY = 0.0f;
        std::string WEAPON;
    };

protected:
    EntityID m_player;
    std::string m_levelPath;
    PlayerConfig m_playerConfig;
    Vec2 levelSize;

    void loadMenu();
    void spawnLevel(const Vec2 pos, const std::string tile);

    void sAnimation();
    void sRender();

    void sDoAction(const Action&) override;
    void onEnd() override;
    void setPaused(bool);

public:
    explicit Scene_Menu(Game* game);
    void update() override;
};
