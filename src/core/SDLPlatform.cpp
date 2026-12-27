#include "core/SDLPlatform.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>

#include <cstdint>
#include <iostream>
#include <stdexcept>

SDLPlatform::SDLPlatform(const char* title, int width, int height,
                         motor::RenderDriver renderDriver)
    : m_window(title, width, height,
               renderDriver == motor::RenderDriver::OpenGL
                                        ? motor::Window::Graphics::OpenGL
                                        : motor::Window::Graphics::Default)
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        throw std::runtime_error(std::string("SDL_Init failed: ") +
                                 SDL_GetError());
    }

    SDL_Surface* icon = IMG_Load("assets/images/wizard_profile_pic.png");
    if (icon)
    {
        SDL_SetWindowIcon(window(), icon);
        SDL_DestroySurface(icon);
    }
    SDL_SetWindowPosition(window(), 0, 30);
}

SDLPlatform::~SDLPlatform()
{
    for (auto& [name, audio] : m_audios)
    {
        MIX_DestroyAudio(audio);
    }
    m_audios.clear();

    for (auto& [name, music] : m_music)
    {
        MIX_DestroyAudio(music);
    }
    m_music.clear();

    if (m_mixer)
    {
        MIX_DestroyMixer(m_mixer);
        m_mixer = nullptr;
        MIX_Quit();
    }

    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

SDL_Window* SDLPlatform::window()
{
    return static_cast<SDL_Window*>(m_window.nativeHandle());
}

bool SDLPlatform::ensureMixer()
{
    if (m_mixer)
    {
        return true;
    }
    if (!MIX_Init())
    {
        std::cerr << "Failed to initialize SDL_mixer! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return false;
    }
    m_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!m_mixer)
    {
        std::cerr << "Failed to create audio mixer! SDL_Error: "
                  << SDL_GetError() << std::endl;
        MIX_Quit();
        return false;
    }
    return true;
}

void SDLPlatform::loadAudio(const std::string& name, const std::string& path)
{
    if (!ensureMixer())
    {
        return;
    }
    std::string audioPath = "assets/audio/" + path;
    MIX_Audio* audio = MIX_LoadAudio(m_mixer, audioPath.c_str(), true);
    if (audio == nullptr)
    {
        std::cerr << "Failed to load audio! SDL_Error: " << SDL_GetError()
                  << std::endl;
        return;
    }
    if (auto it = m_audios.find(name); it != m_audios.end())
    {
        MIX_DestroyAudio(it->second);
    }
    m_audios[name] = audio;
}

void SDLPlatform::loadMusic(const std::string& name, const std::string& path)
{
    if (!ensureMixer())
    {
        return;
    }
    std::string musicPath = "assets/music/" + path;
    MIX_Audio* music = MIX_LoadAudio(m_mixer, musicPath.c_str(), true);
    if (music == nullptr)
    {
        std::cerr << "Failed to load music! SDL_Error: " << SDL_GetError()
                  << std::endl;
        return;
    }
    if (auto it = m_music.find(name); it != m_music.end())
    {
        MIX_DestroyAudio(it->second);
    }
    m_music[name] = music;
}

MIX_Audio* SDLPlatform::getAudio(const std::string& name) const
{
    try
    {
        return m_audios.at(name);
    }
    catch (const std::out_of_range&)
    {
        std::cerr << "Audio not found: " << name << std::endl;
        throw;
    }
}

void SDLPlatform::playAudio(const std::string& name)
{
    if (!ensureMixer())
    {
        return;
    }
    MIX_Audio* audio = getAudio(name);
    if (!MIX_PlayAudio(m_mixer, audio))
    {
        std::cerr << "Failed to play audio: " << name
                  << ", SDL_Error: " << SDL_GetError() << std::endl;
    }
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
