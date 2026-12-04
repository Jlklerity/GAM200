/**
 * @file  Camera2D.hpp
 * @author Jeremy Lim
 * @brief Camera2D: which part of the world is shown, and where on screen it is drawn.
 */
#pragma once
#include "Components/Transform.hpp"

// Shows a region of the world 2 units tall at zoom 1, centred on the camera's position.
// The width follows the shape of the camera's screen area, so sprites never stretch.
// Create them with Scene::CreateCamera; the engine draws the scene through each one.
class Camera2D
{
public:
    // Where the camera is and how it is turned. Scale is ignored: use SetZoom instead.
    [[nodiscard]] constexpr Transform2D& GetTransform() noexcept
    {
        return m_transform;
    }

    [[nodiscard]] constexpr Transform2D const& GetTransform() const noexcept
    {
        return m_transform;
    }

    // 2 = everything twice as big, 0.5 = twice as much of the world on screen.
    constexpr void SetZoom(float zoom) noexcept
    {
        if (zoom < MinZoom)
            zoom = MinZoom;
        if (zoom > MaxZoom)
            zoom = MaxZoom;
        m_zoom = zoom;
    }

    [[nodiscard]] constexpr float GetZoom() const noexcept
    {
        return m_zoom;
    }

    // The part of the window this camera draws into, as fractions of the window from the
    // bottom-left: (0, 0, 1, 1) is the whole window, (0.5, 0, 0.5, 1) is the right half.
    constexpr void SetViewportRect(float x, float y, float width, float height) noexcept
    {
        m_viewportRect = glm::vec4{ x, y, width, height };
    }

    // The camera's screen area in pixels (x, y, width, height) for a window of this size. Used by Renderer2D.
    [[nodiscard]] glm::ivec4 GetViewportPixels(int window_width, int window_height) const noexcept;
    // The matrix Renderer2D draws with, for a window of this size.
    [[nodiscard]] glm::mat4 GetViewProjection(int window_width, int window_height) const noexcept;

private:

    static constexpr float MinZoom = 0.1f;
    static constexpr float MaxZoom = 10.0f;

    Transform2D m_transform;
    float       m_zoom = 1.0f;
    glm::vec4   m_viewportRect{ 0.0f, 0.0f, 1.0f, 1.0f }; // x, y, width, height as fractions
};
