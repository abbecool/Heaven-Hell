#pragma once

#include "ecs/ECS.hpp"
#include "assets/Assets.hpp"
#include "render/RenderTypes.hpp"
#include "motor/RenderBackend.hpp"
#include "motor/RenderDriver.hpp"

#include <motor/Audio.hpp>
#include <chrono>
#include <ctime>
#include <memory>
#include <map>

using seconds = std::chrono::seconds;
using milliseconds = std::chrono::milliseconds;
using nanoseconds = std::chrono::nanoseconds;
using steady_clock = std::chrono::steady_clock;

class Scene;
class SDLPlatform;
typedef std::map<std::string, std::shared_ptr<Scene>> SceneMap;
class Game
{
protected:
    const int VIRTUAL_WIDTH = 640;
    const int VIRTUAL_HEIGHT = 360;
    int m_width = VIRTUAL_WIDTH;
    int m_height = VIRTUAL_HEIGHT;

    std::unique_ptr<SDLPlatform> m_platform;
    motor::Audio m_audio;
    std::unique_ptr<motor::RenderBackend> m_renderBackend;
    motor::RenderDriver m_renderDriver = motor::RenderDriver::OpenGL;
    SceneMap m_sceneMap;
    Assets m_assets;
    std::string m_currentScene;
    bool m_running = true;
    bool m_renderFPS = true;

    int m_currentFrame;
    bool m_paused;
    int m_framerate = 60;
    int m_scale = 1;

    std::chrono::steady_clock::time_point current_frame;
    std::chrono::steady_clock::time_point next_frame;
    std::chrono::steady_clock::time_point last_fps_update;

    int frame_count = 0;
    int accumulated_frame_time = 0;
    int average_fps = 0;

    RectF m_fpsRect = {static_cast<float>(m_width - 100),
                       static_cast<float>(m_height - 20), 100.0f, 20.0f};

    void update();
    void setPaused(bool paused);
    void sUserInput();
    void FrametimeHandler();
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
    SceneMap& sceneMap();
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
