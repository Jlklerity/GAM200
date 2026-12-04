/**
 * @file   LightSerialization.hpp
 * @author Damian Lee
 * @brief  Reads and writes a LightComponent as JSON.
 */
#pragma once
#include "Serializer/JsonUtils.hpp"
#include <string>

class LightComponent;

// A light is saved as its type, height, the values that type uses and how it looks:
//
//     { "type": "Point",       "height": 10, "radius": 2 }
//     { "type": "Spotlight",   "height": 10, "radius": 3, "direction": [0, 1] }
//     { "type": "Directional", "height": 10, "direction": [1, 0] }
//
// Every type also has these:
//
//     "color": [255, 255, 255, 255]   red, green, blue and alpha from 0 to 255; alpha can be left out
//     "intensity": 0.5                brightness, 0 or more
//     "castsShadows": true
//     "shadowStrength": 1             how dark its shadows are, from 0 (none) to 1
//
// Kept outside LightComponent so the component itself has no JSON code.
namespace LightSerialization
{
    void Serialize(LightComponent const& light, nlohmann::json& out);

    // Reads what Serialize writes. Missing keys keep the light's current values, and a light that
    // changes type takes its radius or direction from the file. If anything is malformed, adds
    // messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, LightComponent& light, ErrorList& errors);
}
