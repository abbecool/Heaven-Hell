#pragma once

#include "motor/EntityID.hpp"

#include <variant>
#include <vector>

namespace motor
{
template<typename Offset = std::monostate> struct CParent
{
    EntityID parent;
    Offset relativePos{};
};

struct ChildLink
{
    EntityID child = 0;
    bool removeOnDeath = true;

    ChildLink() {}
    ChildLink(EntityID childID, bool remove)
        : child(childID), removeOnDeath(remove)
    {
    }
};

struct CChild
{
    std::vector<ChildLink> children;

    CChild() {}
    explicit CChild(EntityID cID) : children{{cID, true}} {}
    CChild(EntityID cID, bool remove) : children{{cID, remove}} {}
};
} // namespace motor
