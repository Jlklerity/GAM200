#include "Components/Camera2D.hpp"
#include <cmath>

glm::ivec4 Camera2D::GetViewportPixels(int window_width, int window_height) const noexcept
{
    float const width  = static_cast<float>(window_width);
    float const height = static_cast<float>(window_height);
    return glm::ivec4{ static_cast<int>(std::lround(m_viewportRect.x * width)),
                       static_cast<int>(std::lround(m_viewportRect.y * height)),
                       static_cast<int>(std::lround(m_viewportRect.z * width)),
                       static_cast<int>(std::lround(m_viewportRect.w * height)) };
}

glm::mat4 Camera2D::GetViewProjection(int window_width, int window_height) const noexcept
{
    glm::ivec4 const pixels = GetViewportPixels(window_width, window_height);
    float const      aspect = static_cast<float>(pixels.z) / static_cast<float>(pixels.w > 0 ? pixels.w : 1);

    float const half_height = 1.0f / m_zoom;
    float const half_width  = half_height * aspect;
    glm::mat4 const projection = glm::ortho(-half_width, half_width, -half_height, half_height);

    // The view is the opposite of the camera's placement: undo its position, then its rotation.
    glm::mat4 view = glm::rotate(glm::mat4{ 1.0f }, -m_transform.GetRotation(), glm::vec3{ 0.0f, 0.0f, 1.0f });
    view           = glm::translate(view, glm::vec3{ -m_transform.GetPosition(), 0.0f });

    // Snap the view-space translation to whole screen pixels to prevent sub-pixel tile shimmer.
    /*if (pixels.w > 0)
    {
        float const worldPerPixel = (2.0f * halfHeight) / static_cast<float>(pixels.w);
        view[3].x                 = std::round(view[3].x / worldPerPixel) * worldPerPixel;
        view[3].y                 = std::round(view[3].y / worldPerPixel) * worldPerPixel;
    }*/

    return projection * view;
}
