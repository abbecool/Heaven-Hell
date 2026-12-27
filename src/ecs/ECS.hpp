#pragma once

#include "ecs/Components.hpp"
#include "motor/ECS.hpp"

using ECS = motor::ECS<Vec2>;
using motor::ComponentPool;
using motor::ECSView;
using motor::ECSConstView;
namespace ecs = motor::ecs;
