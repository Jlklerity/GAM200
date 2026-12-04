/**
 * @file  LightObject.hpp
 * @author Jeremy Lim
 * @brief  LightObject class for 2D lighting (Point, Directional, and Spotlight).
 */

#pragma once

#include "Components/Transform.hpp"
#include "Components/LightComponent.hpp"
#include "Core/Vector.hpp"
#include "Components/Scene.hpp"

class LightObject
{

public:

    LightObject(Vector2 position = Vector2{0.0f, 0.0f}, Vector2 scale = Vector2{1.0f, 1.0f})
    {
        m_transform.SetPosition(position);
        m_transform.SetScale(scale);

        m_lightcomponent.SetIntensity(1.0f);
        m_lightcomponent.SetColor(255, 255, 255, 255);
        m_lightcomponent.SetAsPointLight(10.0f);
    }

    Transform2D& GetTransform() 
    {
        return m_transform; 
    }

    Transform2D const& GetTransform() const 
    {
        return m_transform; 
    }

    LightComponent& GetLight() 
    { 
        return m_lightcomponent; 
    }

    LightComponent const& GetLight() const 
    {
        return m_lightcomponent; 
    }

private:
    friend class Scene;

    Transform2D    m_transform;
    LightComponent m_lightcomponent;
};