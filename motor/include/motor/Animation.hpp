#pragma once

#include "motor/ECS.hpp"
#include "motor/Components.hpp"

namespace motor
{

// Advances sprite animation components once and queues completed one-shot
// animations for removal during the ECS's normal cleanup phase.
template <typename Offset>
void advanceAnimationPlayback(ECS<Offset>& ecs)
{
    for (auto [entity, animation, sprite] :
         ecs.template View<CAnimation, CSprite>())
    {
        const size_t totalFrames = animation.frameCount * animation.frameDuration;
        if (animation.currentFrame + 1 >= totalFrames)
        {
            if (!animation.repeat)
            {
                ecs.queueRemoveEntity(entity);
                continue;
            }
            animation.currentFrame = 0;
        }
        else
        {
            ++animation.currentFrame;
        }
        sprite.src = animation.sourceRect();
    }
}

} // namespace motor
