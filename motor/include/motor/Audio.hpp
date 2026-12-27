#pragma once

#include <map>
#include <string>

struct MIX_Audio;
struct MIX_Mixer;
struct MIX_Track;

namespace motor
{
class Audio
{
    MIX_Mixer* m_mixer = nullptr;
    std::map<std::string, MIX_Audio*> m_audio;
    std::map<std::string, MIX_Audio*> m_music;
    std::map<std::string, MIX_Track*> m_musicTracks;
    bool m_audioSubsystemInitialized = false;
    bool m_mixerInitialized = false;

    bool ensureMixer();
    MIX_Audio* findAudio(const std::string& name) const;
    MIX_Audio* findMusic(const std::string& name) const;

public:
    Audio() = default;
    ~Audio();

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Paths are supplied by the Game and are passed directly to SDL_mixer.
    void loadAudio(const std::string& name, const std::string& path);
    void loadMusic(const std::string& name, const std::string& path);
    void playAudio(const std::string& name);
    // loops is the number of repeats; -1 repeats indefinitely (the default).
    void playMusic(const std::string& name, int loops = -1);
};
} // namespace motor
