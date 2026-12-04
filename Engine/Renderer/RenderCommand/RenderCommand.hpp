/**
 * @file  RenderCommand.hpp
 * @author Jeremy Lim
 * @brief Thin wrappers for global GL state: viewport, clear, blending.
 */
#pragma once

namespace RenderCommand
{
    // Sets global GL state for 2D: no depth test, alpha blending on.
    void Init() noexcept;

    // Area of the framebuffer to draw into, in pixels.
    void SetViewport(int x, int y, int width, int height) noexcept;
    // Colour that Clear() fills the screen with.
    void SetClearColor(float r, float g, float b, float a) noexcept;
    // Fills the screen with the clear colour.
    void Clear() noexcept;
}