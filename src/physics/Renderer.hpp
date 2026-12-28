#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <vector>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>

class RendererManager
{
public:
    using EntityID = std::uint32_t;

    // Adds an entity ID to the specified layer
    void addEntityToLayer(EntityID entityID, std::uint8_t layerIndex)
    {
        if (layerIndex >= layers.size())
        {
            layers.resize(layerIndex + 1);
        }
        layers[layerIndex].push_back(entityID);
    }

    void removeEntityFromLayer(EntityID id, std::uint8_t layerIndex)
    {
        if (layerIndex >= layers.size())
        {
            std::cout << "ERROR: Layer " << static_cast<int>(layerIndex)
                      << " doesn't exist! (max: " << layers.size() << ")"
                      << std::endl;
            return;
        }
        auto& layer = layers[layerIndex];
        std::size_t before = layer.size();
        layer.erase(std::remove(layer.begin(), layer.end(), id), layer.end());
        if (before == layer.size())
        {
            std::cout << "WARNING: Entity " << id << " not found in Layer "
                      << static_cast<int>(layerIndex) << std::endl;
            // Check if it exists in any other layer
            for (std::size_t i = 0; i < layers.size(); ++i)
            {
                if (i == layerIndex)
                    continue;
                auto it = std::find(layers[i].begin(), layers[i].end(), id);
                if (it != layers[i].end())
                {
                    std::cout << "  -> Entity " << id << " found in Layer " << i
                              << std::endl;
                }
            }
        }
    }

    void queueRemoveEntityFromLayer(EntityID entityID,
                                    std::uint8_t layerIndex)
    {
        if (layerIndex >= layers.size())
        {
            return;
        }
        entitiesToRemove.resize(layers.size());
        entitiesToRemove[layerIndex].push_back(entityID);
    }

    void queueRemoveEntity(EntityID entityID)
    {
        entitiesToRemoveFromAllLayers.push_back(entityID);
    }

    void update()
    {
        for (auto entityID : entitiesToRemoveFromAllLayers)
        {
            removeEntityFromLayers(entityID);
        }
        entitiesToRemoveFromAllLayers.clear();

        entitiesToRemove.resize(layers.size());

        for (std::size_t layerIndex = 0;
             layerIndex < entitiesToRemove.size();
             layerIndex++)
        {
            for (auto entityID : entitiesToRemove[layerIndex])
            {
                removeEntityFromLayer(entityID,
                                      static_cast<std::uint8_t>(layerIndex));
            }
        }
        entitiesToRemove.clear();
    }

    std::vector<EntityID> getEntities()
    {
        std::vector<EntityID> entities;
        for (const auto& layer : layers)
        {
            for (const auto& entityID : layer)
            {
                entities.push_back(entityID);
            }
        }
        return entities;
    }

    // Gets the entities in the specified layer
    const std::vector<EntityID>*
    getEntitiesInLayer(std::uint8_t layerIndex) const
    {
        if (layerIndex < layers.size())
        {
            return &layers[layerIndex];
        }
        return nullptr;
    }

    const std::vector<std::vector<EntityID>>& getLayers() const
    {
        return layers;
    }

private:
    void removeEntityFromLayers(EntityID id)
    {
        for (auto& layer : layers)
        {
            layer.erase(std::remove(layer.begin(), layer.end(), id),
                        layer.end());
        }
    }

    std::vector<std::vector<EntityID>> layers;
    std::vector<std::vector<EntityID>>
        entitiesToRemove; // Entities to be removed in the next update
    std::vector<EntityID> entitiesToRemoveFromAllLayers;
};

#endif // RENDERER_HPP
