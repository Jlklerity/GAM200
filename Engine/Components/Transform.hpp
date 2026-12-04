/**
 * @file  Transform.hpp
 * @author Jeremy Lim
 * @brief Transform2D component: position, rotation and scale in 2D.
 */
#pragma once

#include "Core/Vector.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

// Position, rotation and size of an object in the 2D world.
class Transform2D
{
public:
    Transform2D() = default;

    [[nodiscard]] constexpr Vector2 GetPosition() const noexcept
    {
        return m_position;
    }

    // Rotation in radians, counter-clockwise.
    [[nodiscard]] constexpr float GetRotation() const noexcept
    {
        return m_rotation;
    }

    // World size (shapes are unit-sized, so this is also the drawn size).
    [[nodiscard]] constexpr Vector2 GetScale() const noexcept
    {
        return m_scale;
    }

    [[nodiscard]] constexpr float GetRadius() const noexcept { return m_radius; }

    constexpr void SetPosition(Vector2 position) noexcept
    {
        m_position = position;
    }

    constexpr void SetRotation(float radians) noexcept
    {
        m_rotation = radians;
    }

    constexpr void SetScale(Vector2 scale) noexcept
    {
        m_scale = scale;
    }

    // Moves by this offset.
    constexpr void Translate(Vector2 offset) noexcept
    {
        m_position += offset;
    }

    // Rotates by this many radians.
    constexpr void Rotate(float radians) noexcept
    {
        m_rotation += radians;
    }

    constexpr void SetRadius(float radius) noexcept { m_radius = radius; }

    // Scale, then rotate, then move to position.
    [[nodiscard]] Matrix4x4 GetModelMatrix() const noexcept;

    // Writes { "position": [x, y], "rotation": radians, "scale": [x, y], "radius": r }.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes. Missing keys keep their current value. If anything is malformed,
    // adds messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

private:
    Vector2   m_position{ 0.0f };
    float     m_rotation = 0.0f;
    Vector2   m_scale{ 1.0f };
    float     m_radius{0.0f};
};
