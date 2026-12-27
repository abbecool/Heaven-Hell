#include "core/SDLPlatform.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <cstdint>
#include <stdexcept>

SDLPlatform::SDLPlatform(const char* title, int width, int height,
                         motor::RenderDriver renderDriver)
    : m_window(title, width, height,
               renderDriver == motor::RenderDriver::OpenGL
                                        ? motor::Window::Graphics::OpenGL
                                        : motor::Window::Graphics::Default)
{
    SDL_Surface* icon = IMG_Load("assets/images/wizard_profile_pic.png");
    if (icon)
    {
        SDL_SetWindowIcon(window(), icon);
        SDL_DestroySurface(icon);
    }
    SDL_SetWindowPosition(window(), 0, 30);
}

SDLPlatform::~SDLPlatform() = default;

SDL_Window* SDLPlatform::window()
{
    return static_cast<SDL_Window*>(m_window.nativeHandle());
}

PixelImage SDLPlatform::loadImagePixels(const std::string& path) const
{
    SDL_Surface* loadedSurface = IMG_Load(path.c_str());
    if (loadedSurface == nullptr)
    {
        throw std::runtime_error(path +
                                 " not loaded! SDL_Error: " + SDL_GetError());
    }

    SDL_Surface* convertedSurface =
        SDL_ConvertSurface(loadedSurface, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loadedSurface);
    if (convertedSurface == nullptr)
    {
        throw std::runtime_error(
            path + " could not be converted! SDL_Error: " + SDL_GetError());
    }

    if (!SDL_LockSurface(convertedSurface))
    {
        std::string error = SDL_GetError();
        SDL_DestroySurface(convertedSurface);
        throw std::runtime_error(path +
                                 " could not be locked! SDL_Error: " + error);
    }

    PixelImage image;
    image.width = convertedSurface->w;
    image.height = convertedSurface->h;
    image.pixels.resize(image.width * image.height);

    const std::uint8_t* pixels =
        static_cast<const std::uint8_t*>(convertedSurface->pixels);
    for (int y = 0; y < image.height; ++y)
    {
        const std::uint8_t* row = pixels + y * convertedSurface->pitch;
        for (int x = 0; x < image.width; ++x)
        {
            const int offset = x * 4;
            image.pixels[y * image.width + x] = Color{
                row[offset], row[offset + 1], row[offset + 2], row[offset + 3]};
        }
    }

    SDL_UnlockSurface(convertedSurface);
    SDL_DestroySurface(convertedSurface);
    return image;
}
