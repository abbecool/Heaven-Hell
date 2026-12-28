#include <motor/Engine.hpp>
#include <motor/OpenGLRenderBackend.hpp>
#include <motor/SDLRenderBackend.hpp>

#include <stdexcept>
#include <thread>

namespace motor
{
Engine::Engine(const EngineConfig& config)
    : m_window(config.title.c_str(), config.width, config.height,
               config.driver == RenderDriver::OpenGL ? Window::Graphics::OpenGL
                                                     : Window::Graphics::Default),
      m_framerate(config.framerate)
{
    auto* handle = static_cast<SDL_Window*>(m_window.nativeHandle());
    switch (config.driver)
    {
    case RenderDriver::SDLRenderer:
        m_renderer = std::make_unique<SDLRenderBackend>(handle);
        break;
    case RenderDriver::OpenGL:
        m_renderer = std::make_unique<OpenGLRenderBackend>(handle);
        break;
    default:
        throw std::invalid_argument("Unknown render driver.");
    }
}

void Engine::beginFrame(Color clear)
{
    m_renderer->beginFrame(clear);
}

void Engine::endFrame(const std::function<void(int)>& drawFps)
{
    using namespace std::chrono;
    const auto now = Clock::now();
    const auto duration = now - m_frameStart;
    if (drawFps)
    {
        m_elapsed += duration_cast<nanoseconds>(duration);
        ++m_samples;
        if (now - m_lastFpsUpdate >= seconds(1))
        {
            const auto average = m_elapsed / m_samples;
            m_fps = average.count() > 0 ? seconds(1) / average : 0;
            m_elapsed = {};
            m_samples = 0;
            m_lastFpsUpdate = now;
        }
        drawFps(m_fps);
    }

    if (m_framerate > 0)
    {
        const auto target = milliseconds(1000 / m_framerate);
        if (duration < target)
        {
            std::this_thread::sleep_for(target - duration);
        }
    }
    // Presentation time belongs to the next frame.
    m_frameStart = Clock::now();
    m_renderer->endFrame();
}
} // namespace motor
