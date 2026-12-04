/**
 * @file  DevTools.hpp
 * @author Damian Lee
 * @brief In-game developer tools drawn with Dear ImGui. Press F1 to show or hide them.
 */
#pragma once
#include "DevTools/DevPanel.hpp"
#include <memory>

class Scene;
union SDL_Event;

// The DevTools overlay: a menu bar and dockable panels drawn on top of the game.
// Only built when ENGINE_DEVTOOLS is defined (desktop, non-Release builds; see ImportDependencies.cmake).
// Otherwise every function here does nothing, so callers never need their own #ifdef.
//
// Per frame, in this order:
//   DevTools::BeginFrame();        after the window events were polled
//   ...update and draw the game...
//   DevTools::Draw(scene);         builds the menu and panels
//   DevTools::Render();            draws them on top of the game, before the buffers are swapped
namespace DevTools
{
#ifdef ENGINE_DEVTOOLS
    // Creates the ImGui context for the current SDL window and GL context. Call after Window::Create.
    void Init();
    // Destroys the panels and the ImGui context. Call before Window::Destroy. Safe to call twice.
    void Shutdown();

    // Passes one SDL event to ImGui. Call for every event Window::PollEvents receives.
    void ProcessEvent(SDL_Event const& event);
    // Starts a new ImGui frame.
    void BeginFrame();
    // Builds the menu bar and every open panel. Does nothing while the overlay is hidden.
    void Draw(Scene& scene);
    // Draws what Draw built on top of the current frame.
    void Render();

    // Adds a panel to the Tools menu. DevTools owns it until Shutdown.
    void AddPanel(std::unique_ptr<DevPanel> panel);

    // True while the overlay is shown (F1 toggles it).
    [[nodiscard]] bool IsVisible() noexcept;
    // True when ImGui is using the mouse (it is over a panel), so the game should ignore clicks.
    [[nodiscard]] bool WantsMouse() noexcept;
    // True when ImGui is using the keyboard (a text box is active), so the game should ignore keys.
    [[nodiscard]] bool WantsKeyboard() noexcept;

    // Asks for the scene to be rebuilt from its files, after a panel saved one of them.
    void RequestSceneReload() noexcept;
    // True once after RequestSceneReload. Application checks it at the start of each frame and,
    // if set, runs the scene's CleanUp and Init again so it reads the saved files.
    [[nodiscard]] bool TakeSceneReloadRequest() noexcept;
#else
    inline void Init() {}
    inline void Shutdown() {}
    inline void ProcessEvent(SDL_Event const& /*event*/) {}
    inline void BeginFrame() {}
    inline void Draw(Scene& /*scene*/) {}
    inline void Render() {}
    inline void AddPanel(std::unique_ptr<DevPanel> /*panel*/) {}
    [[nodiscard]] inline bool IsVisible() noexcept { return false; }
    [[nodiscard]] inline bool WantsMouse() noexcept { return false; }
    [[nodiscard]] inline bool WantsKeyboard() noexcept { return false; }
    inline void RequestSceneReload() noexcept {}
    [[nodiscard]] inline bool TakeSceneReloadRequest() noexcept { return false; }
#endif
}
