#include <motor/Components.hpp>
#include <motor/Engine.hpp>
#include <motor/ECS.hpp>
#include <motor/Presentation.hpp>
#include <motor/SpriteDefinition.hpp>

#include <chrono>
#include <unordered_set>
#include <vector>

int main()
{
    constexpr int width = 640;
    constexpr int height = 360;
    motor::Engine game({"motor minimal Game", width, height});

    game.renderer().loadTexture("player", "assets/player.png");
    const motor::SpriteDefinition playerSprite(
        "player", motor::TextureHandle{"player"}, 1, 1, 1, 1,
        game.renderer().textureSize(motor::TextureHandle{"player"}));

    motor::ECS<> world;
    const motor::EntityID player = world.addEntity();
    world.addComponent<motor::CTransform>(
        player, motor::Vec2{width / 2.0f, height / 2.0f});
    world.addComponent<motor::CSprite>(player, playerSprite, 0);

    std::unordered_set<motor::InputCode> held;
    using Clock = std::chrono::steady_clock;
    auto previousFrame = Clock::now();
    bool running = true;

    while (running)
    {
        const auto frameStart = Clock::now();
        const float deltaSeconds =
            std::chrono::duration<float>(frameStart - previousFrame).count();
        previousFrame = frameStart;

        while (const auto event = game.window().pollEvent())
        {
            switch (event->type)
            {
            case motor::InputEvent::Type::Quit:
                running = false;
                break;
            case motor::InputEvent::Type::Press:
                held.insert(event->code);
                break;
            case motor::InputEvent::Type::Release:
                held.erase(event->code);
                break;
            case motor::InputEvent::Type::PointerMove:
            case motor::InputEvent::Type::Wheel:
                break;
            }
        }

        motor::Vec2 movement{};
        if (held.contains(motor::InputCode::A) ||
            held.contains(motor::InputCode::Left))
            movement.x -= 1.0f;
        if (held.contains(motor::InputCode::D) ||
            held.contains(motor::InputCode::Right))
            movement.x += 1.0f;
        if (held.contains(motor::InputCode::W) ||
            held.contains(motor::InputCode::Up))
            movement.y -= 1.0f;
        if (held.contains(motor::InputCode::S) ||
            held.contains(motor::InputCode::Down))
            movement.y += 1.0f;

        auto& transform = world.getComponent<motor::CTransform>(player);
        transform.pos += movement.norm() * (180.0f * deltaSeconds);

        game.beginFrame({24, 28, 38, 255});
        const std::vector<motor::EntityID> drawOrder{player};
        motor::renderEcsPresentation(world, game.renderer(), {}, drawOrder);
        game.endFrame();
    }
}
