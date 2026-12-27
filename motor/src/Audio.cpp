#include <motor/Audio.hpp>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include <iostream>
#include <stdexcept>

namespace motor
{
Audio::~Audio()
{
    for (auto& [name, track] : m_musicTracks)
    {
        MIX_DestroyTrack(track);
    }
    m_musicTracks.clear();

    for (auto& [name, audio] : m_audio)
    {
        MIX_DestroyAudio(audio);
    }
    m_audio.clear();

    for (auto& [name, music] : m_music)
    {
        MIX_DestroyAudio(music);
    }
    m_music.clear();

    if (m_mixer)
    {
        MIX_DestroyMixer(m_mixer);
        m_mixer = nullptr;
    }
    if (m_mixerInitialized)
    {
        MIX_Quit();
        m_mixerInitialized = false;
    }
    if (m_audioSubsystemInitialized)
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        m_audioSubsystemInitialized = false;
    }
}

bool Audio::ensureMixer()
{
    if (m_mixer)
    {
        return true;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        std::cerr << "Failed to initialize SDL audio! SDL_Error: "
                  << SDL_GetError() << std::endl;
        return false;
    }
    m_audioSubsystemInitialized = true;

    if (!MIX_Init())
    {
        std::cerr << "Failed to initialize SDL_mixer! SDL_Error: "
                  << SDL_GetError() << std::endl;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        m_audioSubsystemInitialized = false;
        return false;
    }
    m_mixerInitialized = true;

    m_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!m_mixer)
    {
        std::cerr << "Failed to create audio mixer! SDL_Error: "
                  << SDL_GetError() << std::endl;
        MIX_Quit();
        m_mixerInitialized = false;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        m_audioSubsystemInitialized = false;
        return false;
    }
    return true;
}

MIX_Audio* Audio::findAudio(const std::string& name) const
{
    try
    {
        return m_audio.at(name);
    }
    catch (const std::out_of_range&)
    {
        std::cerr << "Audio not found: " << name << std::endl;
        throw;
    }
}

MIX_Audio* Audio::findMusic(const std::string& name) const
{
    try
    {
        return m_music.at(name);
    }
    catch (const std::out_of_range&)
    {
        std::cerr << "Music not found: " << name << std::endl;
        throw;
    }
}

void Audio::loadAudio(const std::string& name, const std::string& path)
{
    if (!ensureMixer())
    {
        return;
    }
    MIX_Audio* audio = MIX_LoadAudio(m_mixer, path.c_str(), true);
    if (!audio)
    {
        std::cerr << "Failed to load audio '" << name << "' from " << path
                  << "! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    if (auto it = m_audio.find(name); it != m_audio.end())
    {
        MIX_DestroyAudio(it->second);
    }
    m_audio[name] = audio;
}

void Audio::loadMusic(const std::string& name, const std::string& path)
{
    if (!ensureMixer())
    {
        return;
    }
    MIX_Audio* music = MIX_LoadAudio(m_mixer, path.c_str(), true);
    if (!music)
    {
        std::cerr << "Failed to load music '" << name << "' from " << path
                  << "! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    if (auto track = m_musicTracks.find(name); track != m_musicTracks.end())
    {
        MIX_DestroyTrack(track->second);
        m_musicTracks.erase(track);
    }
    if (auto it = m_music.find(name); it != m_music.end())
    {
        MIX_DestroyAudio(it->second);
    }
    m_music[name] = music;
}

void Audio::playAudio(const std::string& name)
{
    if (!ensureMixer())
    {
        return;
    }
    MIX_Audio* audio = findAudio(name);
    if (!MIX_PlayAudio(m_mixer, audio))
    {
        std::cerr << "Failed to play audio: " << name
                  << ", SDL_Error: " << SDL_GetError() << std::endl;
    }
}

void Audio::playMusic(const std::string& name, int loops)
{
    if (!ensureMixer())
    {
        return;
    }
    MIX_Audio* music = findMusic(name);
    MIX_Track*& track = m_musicTracks[name];
    if (!track)
    {
        track = MIX_CreateTrack(m_mixer);
        if (!track)
        {
            std::cerr << "Failed to create music track: " << name
                      << ", SDL_Error: " << SDL_GetError() << std::endl;
            return;
        }
    }
    if (!MIX_SetTrackAudio(track, music))
    {
        std::cerr << "Failed to set music track: " << name
                  << ", SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

    SDL_PropertiesID options = SDL_CreateProperties();
    if (!options)
    {
        std::cerr << "Failed to create music playback options: " << name
                  << ", SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }
    const bool loopCountSet =
        SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOPS_NUMBER, loops);
    const bool played = loopCountSet && MIX_PlayTrack(track, options);
    SDL_DestroyProperties(options);
    if (!played)
    {
        std::cerr << "Failed to play music: " << name
                  << ", SDL_Error: " << SDL_GetError() << std::endl;
    }
}
} // namespace motor
