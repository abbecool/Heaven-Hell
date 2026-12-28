#pragma once

#include <motor/Audio.hpp>
#include <motor/RenderBackend.hpp>
#include <motor/RenderDriver.hpp>
#include <motor/Window.hpp>

#include <chrono>
#include <functional>
#include <memory>
#include <string>

namespace motor
{
struct EngineConfig
{
    std::string title = "motor";
    int width = 800;
    int height = 600;
    RenderDriver driver = RenderDriver::SDLRenderer;
    int framerate = 60; // Zero disables the cap.
};

class Engine
{
    using Clock = std::chrono::steady_clock;

    // The window must outlive the renderer and its graphics context.
    Window m_window;
    Clock::time_point m_frameStart = Clock::now();
    Clock::time_point m_lastFpsUpdate = m_frameStart;
    Audio m_audio;
    std::unique_ptr<RenderBackend> m_renderer;
    int m_framerate;
    std::chrono::nanoseconds m_elapsed{};
    int m_samples = 0;
    int m_fps = 0;

public:
    explicit Engine(const EngineConfig& config = {});

    Window& window() { return m_window; }
    RenderBackend& renderer() { return *m_renderer; }
    Audio& audio() { return m_audio; }
    int framerate() const { return m_framerate; }

    void beginFrame(Color clear = {0, 0, 0, 255});
    // Optionally draw the uncapped FPS after sampling, before waiting and presenting.
    void endFrame(const std::function<void(int)>& drawFps = {});
};
} // namespace motor
