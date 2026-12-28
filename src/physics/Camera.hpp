#pragma once

#include "motor/Camera2D.hpp"

using motor::Vec2;

class Camera : public motor::Camera2D
{
    bool m_cameraFollow = false;
    bool m_pauseBeforePan = false;
    Vec2 m_screenSize = {1920, 1080};
    Vec2 m_levelSize;
    Vec2 m_gridSize;

public:
    void calibrate(Vec2 screenSize, Vec2 levelSize, Vec2 gridSize);
    void setLevelPosition(Vec2 pos, Vec2 worldSize, Vec2 visibleSize);
    void toggleCameraFollow() { m_cameraFollow = !m_cameraFollow; }
    void stepCameraZoom(int steps, int windowZoom);
    bool startPan(float speed, int duration, Vec2 pos, bool pause);
    bool update(Vec2 playerPos, bool pause);
    Vec2 getScreenSize() const { return m_screenSize; }
};
