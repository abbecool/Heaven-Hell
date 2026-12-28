#include "physics/Camera.hpp"
#include "TestSupport.hpp"
#include "motor/RenderTypes.hpp"

#include <array>
#include <cmath>

using motor::RectF;
using motor::RenderView;

namespace
{

using TestSupport::require;

bool nearlyEqual(float lhs, float rhs, float epsilon = 0.0001f)
{
    return std::fabs(lhs - rhs) <= epsilon;
}

void requireRect(const RectF& rect, float x, float y, float width, float height)
{
    require(nearlyEqual(rect.x, x), "unexpected rectangle x");
    require(nearlyEqual(rect.y, y), "unexpected rectangle y");
    require(nearlyEqual(rect.w, width), "unexpected rectangle width");
    require(nearlyEqual(rect.h, height), "unexpected rectangle height");
}

void testPointConversion()
{
    const RenderView view{100.0f, 50.0f, 2.0f, 320.0f, 180.0f};

    require(nearlyEqual(view.worldToScreenX(100.0f), 320.0f),
            "camera x did not map to origin");
    require(nearlyEqual(view.worldToScreenY(50.0f), 180.0f),
            "camera y did not map to origin");
    require(nearlyEqual(view.worldToScreenX(112.5f), 345.0f),
            "world x conversion was incorrect");
    require(nearlyEqual(view.worldToScreenY(65.0f), 210.0f),
            "world y conversion was incorrect");
}

void testRectConversion()
{
    const RenderView view{10.0f, 20.0f, 1.5f, 100.0f, 80.0f};
    const RectF screenRect =
        view.worldToScreen(RectF{14.0f, 24.0f, 8.0f, 6.0f});

    requireRect(screenRect, 106.0f, 86.0f, 12.0f, 9.0f);
}

void testCameraZoomOrigin()
{
    Camera camera;
    camera.setPosition({80, 45});
    camera.stepCameraZoom(1, 3);
    camera.stepCameraZoom(2, 3);
    const auto view = camera.view(3, {640, 360});
    require(view.scale == 2, "zoom must stop before zero scale");

    require(nearlyEqual(view.worldToScreenX(80.0f), 320.0f),
            "legacy zoom origin changed on x");
    require(nearlyEqual(view.worldToScreenY(45.0f), 180.0f),
            "legacy zoom origin changed on y");
}

void testLevelFraming()
{
    Camera camera;
    camera.calibrate({640, 360}, {100, 50}, {16, 16});
    camera.update({0, 0}, false);
    require(camera.position() == Vec2{0, 0}, "top left edge moved");
    camera.update({1600, 800}, false);
    require(camera.position() == Vec2{960, 440}, "bottom right edge moved");
    camera.toggleCameraFollow();
    camera.update({900, 600}, false);
    require(camera.position() == Vec2{512, 512}, "room framing changed");
}

void testPanPause()
{
    Camera camera;
    camera.calibrate({640, 360}, {100, 50}, {16, 16});
    for (bool paused : {false, true})
    {
        camera.update({420, 180}, paused);
        bool pause = camera.startPan(2048, 32, {0, 0}, paused);
        require(pause, "pan must pause gameplay");
        for (int tick = 0; tick < 8; ++tick)
        {
            pause = camera.update({420, 180}, pause);
            require(pause || tick == 7, "pan released pause early");
        }
        require(pause == paused && camera.position() == Vec2{100, 0},
                "pan must restore framing and prior pause state");
    }
}

void testShakeReset()
{
    Camera camera;
    camera.calibrate({640, 360}, {100, 50}, {16, 16});
    camera.startShake(2, 32);
    camera.update({420, 280}, false);
    camera.update({420, 280}, false);
    require(camera.position() == Vec2{100, 100}, "shake shifted player framing");
}

constexpr std::array Tests = {
    TestSupport::TestCase{"shake_reset", testShakeReset},
    TestSupport::TestCase{"level_framing", testLevelFraming},
    TestSupport::TestCase{"pan_pause", testPanPause},
    TestSupport::TestCase{"point_conversion", testPointConversion},
    TestSupport::TestCase{"rect_conversion", testRectConversion},
    TestSupport::TestCase{"camera_zoom_origin", testCameraZoomOrigin}};

} // namespace

int main(int argc, char* argv[])
{
    return TestSupport::runNamedTest(argc, argv, Tests);
}
