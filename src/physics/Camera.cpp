#include "Camera.hpp"

#include <algorithm>
#include <cmath>

void Camera::calibrate(Vec2 screenSize, Vec2 levelSize, Vec2 gridSize)
{
    m_screenSize = screenSize;
    m_levelSize = levelSize;
    m_gridSize = gridSize;
    setPosition({0, 0});
}

void Camera::setLevelPosition(Vec2 pos, Vec2 worldSize, Vec2 visibleSize)
{
    const Vec2 limit = worldSize - visibleSize;
    setPosition({std::clamp(pos.x, 0.0f, std::max(0.0f, limit.x)),
                 std::clamp(pos.y, 0.0f, std::max(0.0f, limit.y))});
}

void Camera::stepCameraZoom(int steps, int windowZoom)
{
    if (zoom() + steps < windowZoom)
    {
        setZoom(zoom() + steps);
    }
}

bool Camera::startPan(float speed, int duration, Vec2 pos, bool pause)
{
    if (!panning())
    {
        m_pauseBeforePan = pause;
    }
    Camera2D::startPan(pos, speed, duration);
    return panning() || m_pauseBeforePan;
}

bool Camera::update(Vec2 playerPos, bool pause)
{
    const bool wasPanning = panning();
    if (m_cameraFollow)
    {
        const Vec2 cell = m_gridSize * 32.0f;
        setPosition({std::floor(playerPos.x / cell.x) * cell.x,
                     std::floor(playerPos.y / cell.y) * cell.y});
    }
    else
    {
        setLevelPosition(playerPos - m_screenSize / 2.0f,
                         m_gridSize * m_levelSize, m_screenSize);
    }
    tick();
    return wasPanning && !panning() ? m_pauseBeforePan : pause;
}
