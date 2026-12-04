/**
 * @file  DevTools.cpp
 * @author Damian Lee
 * @brief Dear ImGui setup for the DevTools overlay: context, SDL2 + OpenGL ES 3.0 backends, menu and panels.
 */
#include "DevTools/DevTools.hpp"

#ifdef ENGINE_DEVTOOLS
#include "Core/Platform/Platform.hpp"
#include "DevTools/JsonEditorPanel.hpp"
#include "DevTools/LevelEditorPanel.hpp"
#include "Logging/Logger.hpp"
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl2.h>
#include <vector>

namespace
{
    // Layout of the panels, saved next to the executable's working directory.
    constexpr char const* G_INI_FILE_NAME = "devtools.ini";
    // Shaders for OpenGL ES 3.0, the context Window::Create makes.
    constexpr char const* G_GLSL_VERSION = "#version 300 es";

    std::vector<std::unique_ptr<DevPanel>> g_panels;
    bool g_initialized = false;
    bool g_visible = true;
    bool g_show_demo_window = false;
    bool g_scene_reload_requested = false;

    void DrawMainMenuBar()
    {
        if (!ImGui::BeginMainMenuBar())
        {
            return;
        }

        if (ImGui::BeginMenu("Tools"))
        {
            for (std::unique_ptr<DevPanel> const& panel : g_panels)
            {
                ImGui::MenuItem(panel->GetName(), nullptr, &panel->IsOpen);
            }
            if (!g_panels.empty())
            {
                ImGui::Separator();
            }
            ImGui::MenuItem("ImGui Demo", nullptr, &g_show_demo_window);
            ImGui::EndMenu();
        }

        ImGui::TextDisabled("F1: hide DevTools");
        ImGui::EndMainMenuBar();
    }
}

void DevTools::Init()
{
    if (g_initialized)
    {
        return;
    }

    // Window::Create made this window and context current, so there is no need to pass them in.
    SDL_Window* const window = SDL_GL_GetCurrentWindow();
    SDL_GLContext const context = SDL_GL_GetCurrentContext();
    if (window == nullptr || context == nullptr)
    {
        LOG_ERROR(LogCategory::General, "DevTools::Init: no current SDL window or GL context; call it after Window::Create");
        return;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
    io.IniFilename = G_INI_FILE_NAME;
    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL2_InitForOpenGL(window, context) || !ImGui_ImplOpenGL3_Init(G_GLSL_VERSION))
    {
        LOG_ERROR(LogCategory::General, "DevTools::Init: could not start the ImGui SDL2/OpenGL3 backends");
        ImGui::DestroyContext();
        return;
    }

    g_initialized = true;

    // Built-in engine panels. Scenes can add their own with AddPanel.
    AddPanel(std::make_unique<JsonEditorPanel>());
    AddPanel(std::make_unique<LevelEditorPanel>());

    LOG_INFO(LogCategory::General, "DevTools initialized (F1 to toggle).");
}

void DevTools::Shutdown()
{
    if (!g_initialized)
    {
        return;
    }

    g_panels.clear(); // panels may own GL textures, so release them while the context still exists
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    g_initialized = false;
}

void DevTools::ProcessEvent(SDL_Event const& event)
{
    if (!g_initialized)
    {
        return;
    }
    ImGui_ImplSDL2_ProcessEvent(&event);
}

void DevTools::BeginFrame()
{
    if (!g_initialized)
    {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void DevTools::Draw(Scene& scene)
{
    if (!g_initialized)
    {
        return;
    }

    // Checked even while hidden, so F1 can bring the overlay back.
    if (ImGui::IsKeyPressed(ImGuiKey_F1, false))
    {
        g_visible = !g_visible;
    }
    if (!g_visible)
    {
        return;
    }

    // Panels can dock to the window edges; the middle stays see-through so the game shows behind it.
    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
    DrawMainMenuBar();

    for (std::unique_ptr<DevPanel> const& panel : g_panels)
    {
        if (!panel->IsOpen)
        {
            continue;
        }
        ImGui::SetNextWindowSize(ImVec2(760.0f, 480.0f), ImGuiCond_FirstUseEver); // until the user resizes it
        if (ImGui::Begin(panel->GetName(), &panel->IsOpen))
        {
            panel->Draw(scene);
        }
        ImGui::End();
    }

    if (g_show_demo_window)
    {
        ImGui::ShowDemoWindow(&g_show_demo_window);
    }
}

void DevTools::Render()
{
    if (!g_initialized)
    {
        return;
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void DevTools::AddPanel(std::unique_ptr<DevPanel> panel)
{
    if (panel)
    {
        g_panels.push_back(std::move(panel));
    }
}

bool DevTools::IsVisible() noexcept
{
    return g_initialized && g_visible;
}

bool DevTools::WantsMouse() noexcept
{
    return IsVisible() && ImGui::GetIO().WantCaptureMouse;
}

bool DevTools::WantsKeyboard() noexcept
{
    return IsVisible() && ImGui::GetIO().WantCaptureKeyboard;
}

void DevTools::RequestSceneReload() noexcept
{
    g_scene_reload_requested = true;
}

bool DevTools::TakeSceneReloadRequest() noexcept
{
    bool const requested = g_scene_reload_requested;
    g_scene_reload_requested = false;
    return requested;
}

#endif // ENGINE_DEVTOOLS
