#pragma once

#include "ecs/ECS.hpp"
#include "assets/Assets.hpp"
#include "motor/RenderTypes.hpp"
#include "motor/Engine.hpp"
#include "motor/SceneManager.hpp"

#include <memory>
#include <string>

namespace motor
{
class RenderBackend;
}

using motor::PixelImage;
using motor::RectF;

class Scene;
class Game
{
protected:
    const int VIRTUAL_WIDTH = 640;
    const int VIRTUAL_HEIGHT = 360;
    int m_width = VIRTUAL_WIDTH;
    int m_height = VIRTUAL_HEIGHT;

    std::unique_ptr<motor::Engine> m_engine;
    motor::SceneManager<Scene> m_sceneManager;
    Assets m_assets;
    bool m_running = true;
    bool m_renderFPS = true;

    bool m_paused;
    int m_scale = 1;

    RectF m_fpsRect = {static_cast<float>(m_width - 100),
                       static_cast<float>(m_height - 20), 100.0f, 20.0f};

    void update();
    void setPaused(bool paused);
    void sUserInput();
    void drawFps(int fps);
    int displayScale(bool fullscreen) const;

public:
    explicit Game(const std::string& pathImages);
    ~Game();
    void changeScene(const std::string& sceneName, std::shared_ptr<Scene> scene,
                     bool endCurrentScene = false);
    std::shared_ptr<Scene> currentScene();
    void quit();
    void run();
    bool isRunning();
    int framerate();
    motor::RenderBackend& render();
    Assets& assets();
    void playAudio(const std::string& name);
    void playMusic(const std::string& name, int loops = -1);
    PixelImage loadImagePixels(const std::string& path) const;
    motor::SceneManager<Scene>& sceneManager();
    int getVirtualWidth();
    int getVirtualHeight();
    int getWidth();
    int getHeight();
    void setWidth(int width);
    void setHeight(int height);
    void updateResolution(int scale);
    void ToggleFullscreen();
    void setScale(int scale);
    int getScale();
    void toggleRenderFPS();
};
