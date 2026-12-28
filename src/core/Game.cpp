#include "Game.hpp"
#include <motor/Image.hpp>
#include "scenes/Scene_Menu.hpp"

#include <algorithm>
#include <exception>
#include <iostream>
#include <utility>

using motor::TextDrawCommand;

Game::Game(const std::string& pathImages)
{
    try
    {
        m_engine = std::make_unique<motor::Engine>(motor::EngineConfig{
            "Heaven & Hell", m_width, m_height, motor::RenderDriver::OpenGL, 60});
        m_engine->window().setIcon("assets/images/wizard_profile_pic.png");
        m_engine->window().setPosition(0, 30);
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        m_running = false;
        return;
    }

    m_assets.loadFromFile(pathImages, render(), m_engine->audio());

    updateResolution(displayScale(false));
    changeScene("MENU", std::make_shared<Scene_Menu>(this));
}

Game::~Game() = default;

void Game::updateResolution(int scale)
{
    const int width = scale * VIRTUAL_WIDTH;
    const int height = scale * VIRTUAL_HEIGHT;
    setScale(scale);
    setWidth(width);
    setHeight(height);
    m_engine->window().setWindowSize(width, height);
    render().onWindowResized(width, height);
    m_fpsRect = {static_cast<float>(width - 100),
                 static_cast<float>(height - 20), 100.0f, 20.0f};
}

void Game::ToggleFullscreen()
{
    if (m_engine->window().isFullscreen())
    {
        m_engine->window().setFullscreen(false);
        updateResolution(displayScale(false));
    }
    else
    {
        m_engine->window().setFullscreen(true);
        updateResolution(displayScale(true));
    }
}

int Game::displayScale(bool fullscreen) const
{
    const int displayHeight =
        m_engine->window().currentDisplaySize(VIRTUAL_WIDTH, VIRTUAL_HEIGHT).h;
    const int scale = displayHeight / VIRTUAL_HEIGHT;
    return std::max(1, fullscreen ? scale : scale - 1);
}

std::shared_ptr<Scene> Game::currentScene()
{
    return m_sceneManager.currentScene();
}

void Game::changeScene(const std::string& sceneName,
                       std::shared_ptr<Scene> scene, bool endCurrentScene)
{
    m_sceneManager.changeScene(sceneName, std::move(scene), endCurrentScene);
}

bool Game::isRunning()
{
    return m_running;
}

int Game::framerate()
{
    return m_engine->framerate();
}

void Game::run()
{
    while (isRunning())
    {
        m_engine->beginFrame();
        update();
        sUserInput();
        if (m_renderFPS)
        {
            m_engine->endFrame([this](int fps) { drawFps(fps); });
        }
        else
        {
            m_engine->endFrame();
        }
    }
    m_assets.shutdown();
}

void Game::drawFps(int fps)
{
    render().drawText(TextDrawCommand{"FPS: " + std::to_string(fps),
                                      "Minecraft",
                                      m_fpsRect,
                                      {255, 255, 255, 255}});
}

void Game::quit()
{
    m_running = false;
}

void Game::update()
{
    if (m_sceneManager.currentName() == "PLAY")
    {
        currentScene()->update();
        return;
    }

    // Pause is the only overlay that intentionally keeps the play scene alive
    // beneath it. Tools such as Scene_Editor must never advance gameplay.
    if (m_sceneManager.currentName() == "SETTINGS")
    {
        if (auto playScene = m_sceneManager.get("PLAY"))
        {
            playScene->update();
        }
    }
    currentScene()->update();
}

motor::SceneManager<Scene>& Game::sceneManager()
{
    return m_sceneManager;
}

motor::RenderBackend& Game::render()
{
    return m_engine->renderer();
}

int Game::getVirtualWidth()
{
    return VIRTUAL_WIDTH;
}

int Game::getVirtualHeight()
{
    return VIRTUAL_HEIGHT;
}

int Game::getWidth()
{
    return m_width;
}

int Game::getHeight()
{
    return m_height;
}

void Game::setWidth(int width)
{
    m_width = width;
}

void Game::setHeight(int height)
{
    m_height = height;
}

void Game::sUserInput()
{
    currentScene()->updateMouseScroll(0);
    while (auto event = m_engine->window().pollEvent())
    {
        using Type = motor::InputEvent::Type;
        if (event->type == Type::Quit)
        {
            quit();
            continue;
        }
        auto scene = currentScene();
        if (event->type == Type::PointerMove)
        {
            scene->updateMousePosition(Vec2{event->x, event->y} / getScale());
            continue;
        }
        if (event->type == Type::Wheel)
        {
            scene->updateMouseScroll(event->scroll);
        }
        const auto& actions = scene->getActionMap();
        if (auto it = actions.find(event->code); it != actions.end())
        {
            const char* phase = event->type == Type::Press ? "START" :
                                event->type == Type::Release ? "END" : "";
            scene->doAction(Action(it->second, phase));
        }
    }
}

Assets& Game::assets()
{
    return m_assets;
}

void Game::playAudio(const std::string& name)
{
    m_engine->audio().playAudio(name);
}

void Game::playMusic(const std::string& name, int loops)
{
    m_engine->audio().playMusic(name, loops);
}

PixelImage Game::loadImagePixels(const std::string& path) const
{
    try
    {
        return motor::loadImagePixels(path);
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return {};
    }
}

void Game::setPaused(bool paused)
{
    m_paused = paused;
}

void Game::setScale(int scale)
{
    m_scale = scale;
}

int Game::getScale()
{
    return m_scale;
}

void Game::toggleRenderFPS()
{
    m_renderFPS = !m_renderFPS;
    std::cout << m_renderFPS << std::endl;
}
