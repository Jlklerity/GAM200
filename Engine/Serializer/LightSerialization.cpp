/**
 * @file   LightSerialization.cpp
 * @author Damian Lee
 * @brief  Reads and writes a LightComponent as JSON.
 */
#include "Serializer/LightSerialization.hpp"
#include "Components/LightComponent.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace
{
    constexpr std::array<std::pair<Light::Type, std::string_view>, 3> LIGHT_TYPE_NAMES{ {
        { Light::Type::Point, "Point" },
        { Light::Type::Spotlight, "Spotlight" },
        { Light::Type::Directional, "Directional" },
    } };

    // The light's radius, if its type has one.
    std::optional<float> RadiusOf(LightComponent const& light)
    {
        if (Light::PointLightData const* point = light.GetPointData())
        {
            return point->radius;
        }
        if (Light::SpotLightData const* spot = light.GetSpotData())
        {
            return spot->radius;
        }
        return std::nullopt;
    }

    // The light's direction, if its type has one.
    std::optional<Vector2> DirectionOf(LightComponent const& light)
    {
        if (Light::SpotLightData const* spot = light.GetSpotData())
        {
            return spot->direction;
        }
        if (Light::DirectionalLightData const* directional = light.GetDirectionalData())
        {
            return directional->direction;
        }
        return std::nullopt;
    }

    // Reads "color": [r, g, b] or [r, g, b, a], whole numbers from 0 to 255. A missing alpha is 255.
    bool ReadColor(nlohmann::json const& in, Light::Color& out, std::string const& path, ErrorList& errors)
    {
        auto const value = in.find("color");
        if (value == in.end())
        {
            return true;
        }
        bool valid = value->is_array() && (value->size() == 3 || value->size() == 4);
        std::array<uint8_t, 4> channels{ 0, 0, 0, 255 };
        for (std::size_t i = 0; valid && i < value->size(); ++i)
        {
            nlohmann::json const& channel = (*value)[i];
            valid = channel.is_number_integer() && channel >= 0 && channel <= 255;
            if (valid)
            {
                channels[i] = channel.get<uint8_t>();
            }
        }
        if (!valid)
        {
            errors.push_back(path + ".color: must be [r, g, b] or [r, g, b, a] with whole numbers from 0 to 255, got " +
                             value->dump());
            return false;
        }
        out = Light::Color{ channels[0], channels[1], channels[2], channels[3] };
        return true;
    }

    // Reads `key` into `out`. It must be in the file unless `out` already has a value.
    template <class ValueType, class Reader>
    bool ReadNeeded(nlohmann::json const& in, char const* key, std::optional<ValueType>& out, Reader read,
                    std::string const& path, ErrorList& errors)
    {
        if (!in.contains(key))
        {
            if (out)
            {
                return true;
            }
            errors.push_back(path + ": missing '" + key + "'");
            return false;
        }
        ValueType value{};
        if (!read(in, key, value, path, errors))
        {
            return false;
        }
        out = value;
        return true;
    }
}

void LightSerialization::Serialize(LightComponent const& light, nlohmann::json& out)
{
    Light::Color const color = light.GetColor();
    out = { { "type", JsonUtils::NameOf(light.GetLightType(), LIGHT_TYPE_NAMES) },
            { "height", light.GetHeight() },
            { "color", nlohmann::json::array({ color.r, color.g, color.b, color.a }) },
            { "intensity", light.GetIntensity() },
            { "castsShadows", light.GetCastsShadows() },
            { "shadowStrength", light.GetShadowStrength() } };
    if (std::optional<float> const radius = RadiusOf(light))
    {
        out["radius"] = *radius;
    }
    if (std::optional<Vector2> const direction = DirectionOf(light))
    {
        out["direction"] = JsonUtils::ToJson(*direction);
    }
}

bool LightSerialization::Deserialize(nlohmann::json const& in, std::string const& path, LightComponent& light,
                                     ErrorList& errors)
{
    if (!JsonUtils::CheckKeys(in,
                              { "type", "height", "radius", "direction", "color", "intensity", "castsShadows",
                                "shadowStrength" },
                              path, errors))
    {
        return false;
    }

    // Read into copies, so a half-valid light changes nothing.
    Light::Type type   = light.GetLightType();
    float       height = light.GetHeight();

    Light::Color color           = light.GetColor();
    float        intensity       = light.GetIntensity();
    bool         casts_shadows   = light.GetCastsShadows();
    float        shadow_strength = light.GetShadowStrength();

    bool        ok     = JsonUtils::ReadEnum(in, "type", type, LIGHT_TYPE_NAMES, path, errors);
    ok                 = JsonUtils::ReadFloat(in, "height", height, path, errors) && ok;
    ok                 = ReadColor(in, color, path, errors) && ok;
    ok                 = JsonUtils::ReadFloat(in, "intensity", intensity, path, errors) && ok;
    ok                 = JsonUtils::ReadBool(in, "castsShadows", casts_shadows, path, errors) && ok;
    ok                 = JsonUtils::ReadFloat(in, "shadowStrength", shadow_strength, path, errors) && ok;
    if (intensity < 0.0f)
    {
        errors.push_back(path + ".intensity: must be 0 or more");
        ok = false;
    }
    if (shadow_strength < 0.0f || shadow_strength > 1.0f)
    {
        errors.push_back(path + ".shadowStrength: must be from 0 to 1");
        ok = false;
    }
    if (!ok)
    {
        return false;
    }

    // Only the values this type uses are needed; a light that changes type has none of them yet.
    bool const               same_type = type == light.GetLightType();
    std::optional<float>     radius    = same_type ? RadiusOf(light) : std::nullopt;
    std::optional<Vector2>   direction = same_type ? DirectionOf(light) : std::nullopt;
    bool const               has_radius    = type == Light::Type::Point || type == Light::Type::Spotlight;
    bool const               has_direction = type == Light::Type::Spotlight || type == Light::Type::Directional;
    if (has_radius)
    {
        ok = ReadNeeded(in, "radius", radius, &JsonUtils::ReadFloat, path, errors) && ok;
        if (radius && *radius <= 0.0f)
        {
            errors.push_back(path + ".radius: must be above 0");
            ok = false;
        }
    }
    else if (in.contains("radius"))
    {
        errors.push_back(path + ".radius: a " + std::string{ JsonUtils::NameOf(type, LIGHT_TYPE_NAMES) } +
                         " light has no radius");
        ok = false;
    }
    if (has_direction)
    {
        ok = ReadNeeded(in, "direction", direction, &JsonUtils::ReadVector2, path, errors) && ok;
    }
    else if (in.contains("direction"))
    {
        errors.push_back(path + ".direction: a " + std::string{ JsonUtils::NameOf(type, LIGHT_TYPE_NAMES) } +
                         " light has no direction");
        ok = false;
    }
    if (!ok)
    {
        return false;
    }

    switch (type)
    {
        case Light::Type::Point:       light.SetAsPointLight(*radius); break;
        case Light::Type::Spotlight:   light.SetAsSpotLight(*direction, *radius); break;
        case Light::Type::Directional: light.SetAsDirectionalLight(*direction); break;
    }
    light.SetHeight(height);
    light.SetColor(color);
    light.SetIntensity(intensity);
    light.SetCastsShadows(casts_shadows);
    light.SetShadowStrength(shadow_strength);
    return true;
}
