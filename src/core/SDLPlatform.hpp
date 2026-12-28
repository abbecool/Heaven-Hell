#pragma once

#include "render/RenderTypes.hpp"
#include <motor/Window.hpp>

namespace SDLPlatform
{
void configureWindow(motor::Window& window);
PixelImage loadImagePixels(const std::string& path);
} // namespace SDLPlatform
