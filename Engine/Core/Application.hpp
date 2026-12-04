/**
 * @file  Application.hpp
 * @author Jeremy Lim
 * @brief Owns the window and main loop; runs one Scene.
 */
#pragma once

class Scene;

class Application {
public:

    // Stores the window settings. Only one Application may exist at a time.
    explicit Application(char const* title, int width, int height); 
    // Clears the single-instance pointer.
    ~Application();
    // Non-copyable and non-movable: there is exactly one engine.
    Application(Application const&) = delete;
    Application& operator=(Application const&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    // Creates the window, GL context and renderers, then starts the scene. Returns false on failure.
    bool Initialize(Scene& scene);
    // Runs the main loop until the scene stops or the window closes (the browser drives it on web).
    void Run();
    // Shuts down the scene, renderers and window. Safe to call more than once.
    void CleanUp();

    // Current framebuffer width in pixels.
    constexpr int GetScreenWidth() const noexcept
    {
        return m_screenWidth;
    }
    // Current framebuffer height in pixels.
    constexpr int GetScreenHeight() const noexcept
    {
        return m_screenHeight;
    }

private:
    // One frame: update timing and events, update the scene, then draw it.
    void Frame();
    // Computes delta time, polls window events and tells the scene about size changes.
    void Update();
    // Draws every GameObject in the scene through each of its cameras.
    void DrawScene();
    // Sets the viewport and clears the screen.
    void BeginDraw() const noexcept;
    // Presents the finished frame.
    void EndDraw() noexcept;
    // True while the scene wants to run and the window is still open.
    bool IsRunning() const noexcept;

    static Application* s_instance;
    static bool         s_initialized;

    Scene* m_scene;
    char const* m_title;
    int           m_screenWidth;
    int           m_screenHeight;
    float         m_deltaTime;
    double        m_lastFrameTime;
    bool          m_warnedNoCamera = false; // report a scene without cameras once
    float         m_reloadTimer    = 0.0f;  // seconds since tile map files were last checked
};