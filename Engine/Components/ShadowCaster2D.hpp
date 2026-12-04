/**
 * @file  ShadowCaster2D.hpp
 * @author Jeremy Lim
 * @brief ShadowCaster2D component: blocks light 
 */
#pragma once
#include "Core/Vector.hpp"
#include <vector>


class ShadowCaster2D
{
public:
    bool castsShadows = true;  

    // corners in the object's local space, where the sprite is the unit
    // square from (-0.5, -0.5) to (0.5, 0.5); Transform2D's position, rotation and scale apply.
    std::vector<Vector2> shapePath;
};
