/**
 * @file  Window.hpp
 * @author Jeremy Lim
 * @brief SDL window and OpenGL ES 3.0 context.
 */
#pragma once

namespace Window
{
    // Starts SDL, opens a window with an OpenGL ES 3.0 context and loads GL functions. Returns false on failure.
    bool Create(char const* title, int width, int height) noexcept;
    // Destroys the GL context and window and shuts SDL down.
    void Destroy() noexcept;

    // Processes pending OS events and records a quit request.
    void PollEvents() noexcept;
    // True once the user has asked to close the window.
    bool ShouldClose() noexcept;

    // Shows the frame that was just drawn (vsync is on).
    void SwapBuffers() noexcept;
    // Drawable size in pixels; can differ from the window size on high-DPI screens.
    void GetFramebufferSize(int* width, int* height) noexcept;
}