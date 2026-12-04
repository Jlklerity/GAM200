#include "Core/Platform/Window/Window.hpp"
#include "Core/Platform/Platform.hpp"
#include "Core/Platform/Input/InputManager.hpp"
#include "Logging/Logger.hpp"
#include "DevTools/DevTools.hpp"
#include "Logging/ScopedTimer.hpp"

namespace
{
    SDL_Window* g_s_window = nullptr;
    SDL_GLContext g_s_context = nullptr;
    bool          g_s_should_close = false;
}

bool Window::Create(char const* title, int width, int height) noexcept
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        LOG_CRITICAL(LogCategory::General, std::string("Windows::Create: SDL_Init failed: ") + SDL_GetError());
        return false;
    } 

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    g_s_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (g_s_window == nullptr)
    {
        LOG_CRITICAL(LogCategory::General, std::string("Window::Create: could not create the window: ") + SDL_GetError());
        return false;
    }

    g_s_context = SDL_GL_CreateContext(g_s_window);
    if (g_s_context == nullptr)
    {
        LOG_CRITICAL(LogCategory::General, std::string("Window::Create: could not create the OpenGL context: ") + SDL_GetError());
        return false;
    } 

    // GL functions can only be loaded once a context exists.
#ifdef PLATFORM_NEEDS_GL_LOADER
    if (gladLoadGLES2((GLADloadfunc)SDL_GL_GetProcAddress) == 0)
    {
        LOG_CRITICAL(LogCategory::General, "Window:Create: glad could not load the OpenGL functions.");
        return false;
    }
#endif

    SDL_GL_SetSwapInterval(1);
    LOG_INFO(LogCategory::General, "Windows::Create: window created.");
    return true;
}

void Window::Destroy() noexcept
{
    if (g_s_context != nullptr)
    {
        SDL_GL_DeleteContext(g_s_context);
    }
    if (g_s_window != nullptr)
    {
        SDL_DestroyWindow(g_s_window);
    }
    g_s_context = nullptr;
    g_s_window = nullptr;
    SDL_Quit();
}

void Window::PollEvents() noexcept
{
    SDL_Event e;
    while (SDL_PollEvent(&e) != 0)
    {
        DevTools::ProcessEvent(e); // let the DevTools overlay see input (no-op without DevTools)

        if (e.type == SDL_QUIT)
        {
            g_s_should_close = true;
        }

        // Mouse wheel: passed on to InputManager. Some systems ("natural scrolling") report it
        // reversed, so undo that and up always means up.
        if (e.type == SDL_MOUSEWHEEL)
        {
            float notches = static_cast<float>(e.wheel.y);
            if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
            {
                notches = -notches;
            }
            InputManager::Instance().AddScroll(notches);
        }
    }
}

bool Window::ShouldClose() noexcept
{
    return g_s_should_close;
}

void Window::SwapBuffers() noexcept
{
    PROFILE_SCOPE_ACCUM("Window::SwapBuffers");
    SDL_GL_SwapWindow(g_s_window);
}

void Window::GetFramebufferSize(int* width, int* height) noexcept
{
    SDL_GL_GetDrawableSize(g_s_window, width, height);
}