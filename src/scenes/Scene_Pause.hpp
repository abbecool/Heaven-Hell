#pragma once

#include "ecs/Components.hpp"
#include "motor/Physics.hpp"
#include "scenes/Scene.hpp"

#include <memory>
#include <string>

class Scene_Pause : public Scene
{

protected:
    EntityID m_player;
    std::string m_levelPath;
    bool m_hold_CTRL = false;
    bool m_hold_CLICK = false;

    void sAnimation();
    void sRender();
    void sDragButton();
    void resumePlayScene();

    void saveLayout(const std::string& path);
    void loadLayout(const std::string& path);
    void setPaused(bool);

    void onEnd() override {};

public:
    explicit Scene_Pause(Game* game);
    void update() override;
    void sDoAction(const Action&) override;
};
