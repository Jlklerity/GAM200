/**
 * @file  DevPanel.hpp
 * @author Damian Lee
 * @brief Base class for one DevTools window (level editor, JSON editor, asset browser, ...).
 */
#pragma once

class Scene;

// One window in the DevTools overlay. Subclass it, implement GetName and Draw, and register it with
// DevTools::AddPanel. Draw is only called while the panel is open and the overlay is shown.
class DevPanel
{
public:
    virtual ~DevPanel() = default;

    // Window title, also shown in the Tools menu. Must stay the same for the panel's lifetime,
    // because ImGui remembers window positions by title.
    [[nodiscard]] virtual char const* GetName() const = 0;
    // Draws the panel's contents. Called between ImGui::Begin and ImGui::End for this panel's window.
    virtual void Draw(Scene& scene) = 0;

    // Whether the window is shown. The Tools menu and the window's close button change it.
    bool IsOpen = true;
};
