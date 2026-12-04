#include "Application.hpp"
#include "Components/Scene.hpp"
#include "Logging/Logger.hpp"
#include "Core/Platform/Platform.hpp"
#include "Renderer/RenderCommand/RenderCommand.hpp"
#include "Core/Platform/Input/InputManager.hpp"
#include "Core/Time/Time.hpp"
#include "Core/Platform/Window/Window.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Audio/AudioSystem.hpp"
#include "DevTools/DevTools.hpp"
#include <cstdio>
#include <cstdlib>

Application* Application::s_instance = nullptr;
bool         Application::s_initialized = false;

Application::Application(char const* title, int width, int height)
    : m_scene{ nullptr }, m_title{ title }, m_screenWidth{ width }, m_screenHeight{ height },
    m_deltaTime{ 0.0f }, m_lastFrameTime{ 0.0 }
{
    if (s_instance != nullptr)
    {
        LOG_CRITICAL(LogCategory::General ,"Application: only one Application can exist");
        std::fflush(stdout);   
        std::abort();
    }
    s_instance = this;
}

Application::~Application()
{
    s_instance = nullptr;
}

bool Application::Initialize(Scene& scene)
{
    if (s_initialized)
    {
        LOG_ERROR(LogCategory::General, "Application::Initialize: the engine was already initialized");
        return false;
    }
    s_initialized = true;
    
    m_scene = &scene;

    if (!Window::Create(m_title, m_screenWidth, m_screenHeight))
    {
        return false;
    }
    Window::GetFramebufferSize(&m_screenWidth, &m_screenHeight);

    RenderCommand::Init();
    if (!Renderer2D::Init())
    {
        LOG_ERROR(LogCategory::Render, "Application: sprite renderer unavailable; continuing without sprites");
    }
    else
    {
        LOG_INFO(LogCategory::Render, "Renderer2D Initialized.");
    }
    Renderer2D::SetWindowSize(m_screenWidth, m_screenHeight);

    DevTools::Init(); // ImGui overlay, before Scene::Init so scenes can add panels

    m_scene->Init();
    m_scene->Resize(m_screenWidth, m_screenHeight);

    m_lastFrameTime = Time::GetTime();

    return true;
}

void Application::Run()
{
#ifdef PLATFORM_EMSCRIPTEN
    emscripten_set_main_loop_arg([](void* arg)
        {
            Application* app = static_cast<Application*>(arg);
            if (!app->IsRunning())
            {
                app->CleanUp();
                emscripten_cancel_main_loop();
                return;
            }
            app->Frame();
        }, this, 0, 1);   
#else
    while (IsRunning())
    {
        Frame();
    }
#endif
}

void Application::CleanUp()
{
    if (m_scene == nullptr)
    {
        return;
    }
    
    m_scene->CleanUp();
    m_scene->DestroyAll(); // release GameObjects and their textures while the GL context still exists
    m_scene = nullptr;
    DevTools::Shutdown(); // while the GL context still exists
    Renderer2D::Shutdown();
    Window::Destroy();
}

void Application::Frame()
{
    // DevTools panel saved data/ file last frame, so rebuild the scene from its files 
    // before this frame runs (DestroyAll also clears tile maps, lights, text and cameras).
    if (DevTools::TakeSceneReloadRequest())
    {
        LOG_INFO(LogCategory::General, "Application: reloading the scene from its files");
        m_scene->CleanUp();
        m_scene->DestroyAll();
        m_scene->Init();
        m_scene->Resize(m_screenWidth, m_screenHeight);
        m_warnedNoCamera = false;
        m_lastFrameTime = Time::GetTime(); // the reload's time is not game time
    }

    Update();
    DevTools::BeginFrame(); // after events were polled in Update

    // Twice a second, reload any tile map whose CSV was saved (debug builds only, see FileSystem).
    m_reloadTimer += m_deltaTime;
    if (m_reloadTimer >= 0.5f)
    {
        m_reloadTimer = 0.0f;
        m_scene->ReloadChangedTileMaps();
    }

    m_scene->Update(m_deltaTime);
    InputManager::Instance().EndFrame(); // remember this frame's keys so IsKeyPressed fires once per press

    BeginDraw();
    DrawScene();
    DevTools::Draw(*m_scene); // overlay on top of the game, before the frame is shown
    DevTools::Render();
    EndDraw();

    //audio, not sure if this is in here or in update though
    AudioSystem::getInstance()->Update();
}

void Application::Update()
{
    double const now = Time::GetTime();
    m_deltaTime = static_cast<float>(now - m_lastFrameTime);
    m_lastFrameTime = now;

    Window::PollEvents();

    int width = 0, height = 0;
    Window::GetFramebufferSize(&width, &height);
    if (width != m_screenWidth || height != m_screenHeight)
    {
        m_screenWidth = width;
        m_screenHeight = height;
        Renderer2D::SetWindowSize(m_screenWidth, m_screenHeight);
        m_scene->Resize(m_screenWidth, m_screenHeight);
    }
}

void Application::DrawScene()
{
    if (m_scene->GetCameras().empty())
    {
        if (!m_warnedNoCamera)
        {
            LOG_ERROR(LogCategory::General, "Application: the scene has no cameras, so nothing is drawn; call CreateCamera() in InitModel");
            m_warnedNoCamera = true;
        }
        return;
    }

    Renderer2D::ClearScene();

    if (!m_scene->GetTileMaps().empty())
    {
        m_scene->GetTileMaps().front().Grid().Submit(m_scene->GetCameras().front());
    }

    // Tile maps first, so an GameObject on the same sorting layer as a map is drawn on top of it.
    for (TileMapObject const& tile_map : m_scene->GetTileMaps())
    {
        tile_map.Submit();
    }
    for (GameObject const& game_object : m_scene->GetGameObjects())
    {
        game_object.Submit();
    }
    for (TextObject const& text: m_scene->GetText())
    {
        text.Submit();  
    }
    Renderer2D::SetAmbientLight(m_scene->GetAmbientLight());
    for (LightObject const& light : m_scene->GetLights())
    {
        Renderer2D::SubmitLight(light.GetTransform(), light.GetLight());
    }
    for (Camera2D const& camera : m_scene->GetCameras())
    {
        Renderer2D::RenderScene(camera); // Floor -> FloorDecals -> Objects -> Overhead -> UI
    }
    Renderer2D::RenderScreen();
    Renderer2D::ClearScene();
}

void Application::BeginDraw() const noexcept
{
    RenderCommand::SetViewport(0, 0, m_screenWidth, m_screenHeight);
    RenderCommand::SetClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    RenderCommand::Clear();
}

void Application::EndDraw() noexcept
{
    Window::SwapBuffers();
}

bool Application::IsRunning() const noexcept 
{
    return m_scene->IsRunning() && !Window::ShouldClose();
}
