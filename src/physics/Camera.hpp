#pragma once

#include "motor/Vec2.hpp"
#include "ecs/Entity.hpp"

using motor::Vec2;

class Camera
{

    bool m_cameraFollow = false;
    int m_cameraZoom = 0;
    Vec2 m_screenSize = {1920, 1080};
    Vec2 m_levelSize;
    Vec2 m_gridSize;

    float shakeMagnitude = 0.0f;
    int shakeDuration = 0;
    int shakeTimeElapsed = 0;
    float panSpeed = 0.0f;
    int panTimeElapsed = 0;
    int panStepCount = 0;
    bool panInitPause = false;
    bool m_cameraPause = false;
    Vec2 panPos = Vec2{0, 0};
    Vec2 panStartPos = Vec2{0, 0};

public:
    int panDuration = 0;
    Camera();
    void calibrate(Vec2 screenSize, Vec2 levelSize, Vec2 gridSize);
    Vec2 position = Vec2{0, 0}; // Current camera position
    Vec2 originalPosition =
        Vec2{0, 0}; // Original camera position (before shake)

    void reset();

    void movement(Vec2 playerPos);

    void startShake(float magnitude, int duration);
    void screenShake();

    void toggleCameraFollow();
    bool getCameraFollow();

    int stepCameraZoom(int zoom, int windowZoom);
    int getCameraZoom();

    bool startPan(float speed, int duration, Vec2 pos, bool pause);
    void panCamera();

    bool update(Vec2 playerPos, bool pause);
    Vec2 getScreenSize();
};
