#include "TestSupport.hpp"
#include "motor/SceneManager.hpp"

#include <array>
#include <memory>
#include <string>
#include <utility>

namespace
{

using TestSupport::require;

struct TestScene
{
    explicit TestScene(std::string value) : name(std::move(value)) {}
    std::string name;
};

void testNamedSelectionAndReuse()
{
    motor::SceneManager<TestScene> scenes;
    auto menu = std::make_shared<TestScene>("menu");
    scenes.changeScene("MENU", menu);
    require(scenes.currentName() == "MENU", "named Scene was not selected");
    require(scenes.currentScene() == menu,
            "current Scene did not return the selected object");

    auto play = std::make_shared<TestScene>("play");
    scenes.changeScene("PLAY", play);
    auto replacement = std::make_shared<TestScene>("replacement");
    scenes.changeScene("MENU", replacement, true);
    require(scenes.currentScene() == menu,
            "returning to an existing name did not reuse its Scene");
    require(!scenes.contains("PLAY"),
            "returning with disposal retained the previous Scene");
}

void testOptionalDisposal()
{
    motor::SceneManager<TestScene> scenes;
    auto menu = std::make_shared<TestScene>("menu");
    auto play = std::make_shared<TestScene>("play");
    scenes.changeScene("MENU", menu);
    scenes.changeScene("PLAY", play);
    require(scenes.contains("MENU"), "previous Scene was disposed by default");

    scenes.changeScene("SETTINGS", std::make_shared<TestScene>("settings"),
                       true);
    require(!scenes.contains("PLAY"), "requested current Scene was retained");
    require(scenes.contains("MENU"), "unrelated Scene was disposed");
    require(scenes.currentName() == "SETTINGS",
            "Scene selection failed after disposal");
}

constexpr std::array Tests = {
    TestSupport::TestCase{"named_selection_and_reuse", testNamedSelectionAndReuse},
    TestSupport::TestCase{"optional_disposal", testOptionalDisposal}};

} // namespace

int main(int argc, char* argv[])
{
    return TestSupport::runNamedTest(argc, argv, Tests);
}
