#include <motor/Image.hpp>

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <cstdint>
#include <memory>
#include <stdexcept>

namespace motor
{
PixelImage loadImagePixels(const std::string& path)
{
    SDL_Surface* loadedSurface = IMG_Load(path.c_str());
    if (loadedSurface == nullptr)
    {
        throw std::runtime_error(path +
                                 " not loaded! SDL_Error: " + SDL_GetError());
    }

    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> convertedSurface(
        SDL_ConvertSurface(loadedSurface, SDL_PIXELFORMAT_RGBA32),
        SDL_DestroySurface);
    SDL_DestroySurface(loadedSurface);
    if (convertedSurface == nullptr)
    {
        throw std::runtime_error(
            path + " could not be converted! SDL_Error: " + SDL_GetError());
    }

    PixelImage image;
    image.width = convertedSurface->w;
    image.height = convertedSurface->h;
    image.pixels.resize(static_cast<std::size_t>(image.width) * image.height);

    if (!SDL_LockSurface(convertedSurface.get()))
    {
        throw std::runtime_error(path + " could not be locked! SDL_Error: " +
                                 SDL_GetError());
    }

    const std::uint8_t* pixels =
        static_cast<const std::uint8_t*>(convertedSurface->pixels);
    for (int y = 0; y < image.height; ++y)
    {
        const std::uint8_t* row = pixels + y * convertedSurface->pitch;
        for (int x = 0; x < image.width; ++x)
        {
            const int offset = x * 4;
            image.pixels[static_cast<std::size_t>(y) * image.width + x] = Color{
                row[offset], row[offset + 1], row[offset + 2], row[offset + 3]};
        }
    }

    SDL_UnlockSurface(convertedSurface.get());
    return image;
}
} // namespace motor
