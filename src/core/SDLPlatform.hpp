#pragma once

#include "render/RenderTypes.hpp"
#include "motor/RenderDriver.hpp"

#include <motor/Window.hpp>

struct SDL_Window;

class SDLPlatform
{
    motor::Window m_window;

public:
    SDLPlatform(const char* title, int width, int height,
                motor::RenderDriver renderDriver =
                    motor::RenderDriver::SDLRenderer);
    ~SDLPlatform();

    SDL_Window* window();
    motor::Window& display() { return m_window; }
    PixelImage loadImagePixels(const std::string& path) const;
};
