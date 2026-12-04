#include "RenderCommand.hpp"
#include "Core/Platform/Platform.hpp"
#include "Logging/Logger.hpp"

void RenderCommand::Init() noexcept
{
    // 2D: draw order comes from Renderer2D's layers, not the depth buffer.
    glDisable(GL_DEPTH_TEST);

    // Alpha blending for sprite edges. The separate alpha factors keep the
    // framebuffer's alpha at 1, so the web canvas never turns see-through.
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    char const* renderer = reinterpret_cast<char const*>(glGetString(GL_RENDERER));
    char const* version  = reinterpret_cast<char const*>(glGetString(GL_VERSION));
    if (renderer == nullptr || version == nullptr)
    {
        LOG_ERROR(LogCategory::Render, "RenderCommand::Init: cannot query the GPU, there may be no current OpenGL context.");
        return;
    }

    LOG_INFO(LogCategory::Render, std::string("RenderCommand::Init: ") + renderer + ", " + version);

}

void RenderCommand::SetViewport(int x, int y, int width, int height) noexcept
{
    glViewport(x, y, width, height);
}

void RenderCommand::SetClearColor(float r, float g, float b, float a) noexcept
{
    glClearColor(r, g, b, a);
}

void RenderCommand::Clear() noexcept
{
    glClear(GL_COLOR_BUFFER_BIT);
}

