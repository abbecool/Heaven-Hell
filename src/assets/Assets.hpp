#pragma once

#include <map>
#include <string>
#include "motor/SpriteDefinition.hpp"

using motor::SpriteDefinition;

namespace motor
{
class RenderBackend;
class Audio;
}

class Assets
{
    std::map<std::string, SpriteDefinition> m_sprites;

public:
    Assets();
    ~Assets();

    void addSprite(const std::string& name, SpriteDefinition sprite);

    const SpriteDefinition& getSprite(const std::string& name) const;
    void shutdown();

    void loadFromFile(const std::string& pathImages,
                      motor::RenderBackend& renderBackend,
                      motor::Audio& audio);
};
