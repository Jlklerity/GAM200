/**
 * @file  LightComponent.hpp
 * @author Jeremy Lim
 * @brief LightComponent class for 2D lighting (Point, Directional, and Spotlight).
 */

#pragma once

#include <cstdint>
#include <variant>
#include <Core/Vector.hpp>

namespace Light
{
    struct Color 
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
        uint8_t a;
    };

    struct PointLightData
    {
        float radius;
    };

    struct DirectionalLightData
    {
         Vector2 direction;
    };

    struct SpotLightData
    {
        Vector2 direction;
        float   radius;
    };

    enum class Type : uint8_t
    {
        Directional = 0,
        Point,
        Spotlight
    };
}

class LightComponent
{
public:
    LightComponent() = default;

    constexpr float GetIntensity() const noexcept
    {
        return m_intensity; 
    }
    
    constexpr void SetIntensity(float intensity) noexcept
    {
        m_intensity = intensity;
    }

    constexpr float GetHeight() const noexcept 
    {
        return m_height; 
    }

    constexpr void SetHeight(float height) noexcept 
    {
        m_height = height;
    }

    constexpr bool GetCastsShadows() const noexcept
    {
        return m_castsShadows;
    }

    constexpr void SetCastsShadows(bool castsShadows) noexcept
    {
        m_castsShadows = castsShadows;
    }

    constexpr float GetShadowStrength() const noexcept
    {
        return m_shadowStrength;
    }

    constexpr void SetShadowStrength(float strength) noexcept
    {
        m_shadowStrength = strength < 0.0f ? 0.0f : (strength > 1.0f ? 1.0f : strength);
    }

    constexpr Light::Color GetColor() const noexcept
    {
        return m_colorRGBA8; 
    }

    constexpr void SetColor(Light::Color color) noexcept
    {
        m_colorRGBA8 = color; 
    }

    constexpr void SetColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) noexcept
    {
        m_colorRGBA8 = {r, g, b, a};
    }

    constexpr Light::Type GetLightType() const 
    {
        return m_lighttype; 
    }

    const std::variant<Light::PointLightData, Light::DirectionalLightData, Light::SpotLightData>& GetData() const 
    {
        return m_selected_data; 
    }

    void SetAsDirectionalLight(Vector2 direction)
    {
        m_lighttype     = Light::Type::Directional;
        m_selected_data = Light::DirectionalLightData{direction};
    }

    void SetAsPointLight(float radius)
    {
        m_lighttype     = Light::Type::Point;
        m_selected_data = Light::PointLightData{radius};
    }

    void SetAsSpotLight(Vector2 direction, float radius)
    {
        m_lighttype     = Light::Type::Spotlight;
        m_selected_data = Light::SpotLightData{direction, radius};
    }

    const Light::DirectionalLightData* GetDirectionalData() const
    {
        return std::get_if<Light::DirectionalLightData>(&m_selected_data);
    }

    const Light::PointLightData* GetPointData() const 
    { 
        return std::get_if<Light::PointLightData>(&m_selected_data);
    }

    const Light::SpotLightData* GetSpotData() const 
    { 
        return std::get_if<Light::SpotLightData>(&m_selected_data);
    }

private:
    float m_intensity  = 1.0f;
    float        m_height     = 1.0f;
    bool         m_castsShadows   = false;
    float        m_shadowStrength = 1.0f;
    Light::Color m_colorRGBA8 = {255, 255, 255, 255};
    Light::Type  m_lighttype  = Light::Type::Point;

    std::variant<Light::PointLightData, Light::DirectionalLightData, Light::SpotLightData> m_selected_data =
        Light::PointLightData{10.0f};
};