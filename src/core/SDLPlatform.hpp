#pragma once

#include "render/RenderTypes.hpp"
#include "motor/RenderDriver.hpp"

#include <motor/Window.hpp>
#include <map>
#include <string>

struct MIX_Audio;
struct MIX_Mixer;
struct SDL_Window;

class SDLPlatform
{
    motor::Window m_window;
    MIX_Mixer* m_mixer = nullptr;
    std::map<std::string, MIX_Audio*> m_audios;
    std::map<std::string, MIX_Audio*> m_music;

    bool ensureMixer();
    MIX_Audio* getAudio(const std::string& name) const;

public:
    SDLPlatform(const char* title, int width, int height,
                motor::RenderDriver renderDriver =
                    motor::RenderDriver::SDLRenderer);
    ~SDLPlatform();

    SDL_Window* window();
    motor::Window& display() { return m_window; }
    void loadAudio(const std::string& name, const std::string& path);
    void loadMusic(const std::string& name, const std::string& path);
    void playAudio(const std::string& name);
    PixelImage loadImagePixels(const std::string& path) const;
};
