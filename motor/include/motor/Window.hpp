#pragma once

#include <motor/InputCode.hpp>
#include <optional>

namespace motor
{
struct DisplaySize
{
    int w, h;
};

struct InputEvent
{
    enum class Type { Press, Release, PointerMove, Wheel, Quit };
    Type type;
    InputCode code{};
    float x = 0, y = 0;
    int scroll = 0;
};

class Window
{
    friend class Engine;
    void* m_handle;

public:
    enum class Graphics { Default, OpenGL };
    Window(const char* title, int width, int height,
           Graphics graphics = Graphics::Default);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    DisplaySize currentDisplaySize(int fallbackWidth, int fallbackHeight) const;
    void setWindowSize(int width, int height);
    void setFullscreen(bool enabled);
    bool isFullscreen() const;
    std::optional<InputEvent> pollEvent();
    void setIcon(const char* path);
    void setPosition(int x, int y);
};
} // namespace motor
