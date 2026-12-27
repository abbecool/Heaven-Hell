#pragma once

#include "motor/Components.hpp"
#include "motor/ECS.hpp"
#include "motor/RenderBackend.hpp"

namespace motor
{

template <typename Offset, typename EntityRange, typename TintForEntity>
void renderEcsPresentation(ECS<Offset>& ecs, RenderBackend& renderer,
                           const RenderView& view,
                           const EntityRange& orderedEntities,
                           TintForEntity&& tintForEntity)
{
    renderer.setWorldView(view);
    for (const EntityID entity : orderedEntities)
    {
        if (!ecs.template hasComponent<CTransform>(entity) ||
            !ecs.template hasComponent<CSprite>(entity))
        {
            continue;
        }

        const auto& transform = ecs.template getComponent<CTransform>(entity);
        const auto& sprite = ecs.template getComponent<CSprite>(entity);
        if (!sprite.visible)
        {
            continue;
        }

        const Vec2 destinationSize = sprite.size() * transform.scale;
        const RectF destination{transform.pos.x - destinationSize.x / 2.0f,
                                transform.pos.y - destinationSize.y / 2.0f,
                                destinationSize.x, destinationSize.y};
        renderer.drawWorldSprite(WorldSpriteDrawCommand{
            sprite.texture, sprite.src, destination, transform.angle,
            tintForEntity(entity)});
    }

    for (auto [entity, text, transform] :
         ecs.template constView<CText, CTransform>())
    {
        (void)entity;
        renderer.drawWorldText(WorldTextDrawCommand{
            text.text, text.font_name,
            RectF{transform.pos.x - text.size.x / 2.0f,
                  transform.pos.y - text.size.y / 2.0f, text.size.x,
                  text.size.y},
            {255, 255, 255, 255}});
    }
}

template <typename Offset, typename EntityRange>
void renderEcsPresentation(ECS<Offset>& ecs, RenderBackend& renderer,
                           const RenderView& view,
                           const EntityRange& orderedEntities)
{
    renderEcsPresentation(ecs, renderer, view, orderedEntities,
                          [](EntityID) { return 0.0f; });
}

} // namespace motor
