#pragma once

#include "motor/RenderTypes.hpp"
#include "motor/Vec2.hpp"

#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <vector>

#include "motor/EntityID.hpp"

using motor::PixelImage;
using motor::Vec2;
using motor::EntityID;

enum struct TileType
{
    OBSTACLE = 0,
    DIRT = 1,
    GRASS = 2,
    WATER = 3,
    UNKNOWN = 4
};

using PixelMatrix = std::vector<TileType>;

class Scene;
namespace motor
{
class RenderBackend;
}
class LevelLoader
{
private:
    Scene* m_scene = nullptr;
    bool m_buildColliders = true;
    int m_width = 0;
    int m_height = 0;
    Vec2 m_gridSize = {0, 0};

    Vec2 m_currentChunk = Vec2{1, 0};
    Vec2 m_chunkSize = Vec2{12, 12};
    Vec2 m_levelSize;
    std::vector<Vec2> m_loadedChunks;
    std::deque<Vec2> m_chunkQueue;
    std::vector<Vec2> m_neighboringChunks;
    std::vector<EntityID> m_loadedChunkIDs;

public:
    LevelLoader() {}
    LevelLoader(Scene* scene, Vec2 gridSize, const PixelImage& levelImage,
                bool buildColliders = true);
    std::vector<TileType> m_pixelMatrix;
    std::array<bool, 4> neighborCheck(int x, int y, int width, int height);
    std::array<TileType, 4> neighborTag(int x, int y, int width, int height);
    int getObstacleTextureIndex(const std::array<bool, 4>& neighbors);
    void createPixelMatrix(const PixelImage& levelImage);
    std::array<int, 5> createDualGrid(int x, int y);
    EntityID loadChunk(Vec2 chunk);
    void renderChunkGrid(motor::RenderBackend& renderer) const;
    void removeChunk(Vec2 chunk);
    void update(Vec2);
    Vec2 getLevelSize() const;
    Vec2 getWorldSize() const;
};
