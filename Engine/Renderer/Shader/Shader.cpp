#include "Shader.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include <array>
#include <unordered_map>
#include "Logging/ScopedTimer.hpp"

namespace
{
    // Tracks loaded shaders so we don't compile them twice, and can clean them up later.
    std::unordered_map<std::string, GLuint> g_shader_cache;

    // Compiles one shader stage. Logs the error and returns 0 on failure.
    GLuint CompileStage(GLenum type, std::string const& source) noexcept
    {
        GLuint const shader = glCreateShader(type);
        if (shader == 0)
        {
            LOG_ERROR(LogCategory::Render, "Shader: glCreateShader failed");
            return 0;
        }

        char const* text = source.c_str();
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);

        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (ok != GL_TRUE)
        {
            std::array<char, 1024> log{};
            glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
            LOG_ERROR(LogCategory::Render, std::string("Shader: ") + (type == GL_VERTEX_SHADER ? "vertex" : "fragment") +
                      " shader failed to compile:\n" + log.data());
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }
}

GLuint Shader::CreateProgram(std::string const& vertex_source, std::string const& fragment_source) noexcept
{
    GLuint const vs = CompileStage(GL_VERTEX_SHADER, vertex_source);
    GLuint const fs = CompileStage(GL_FRAGMENT_SHADER, fragment_source);
    if (vs == 0 || fs == 0)
    {
        if (vs != 0)
        {
            glDeleteShader(vs);
        }
        if (fs != 0)
        {
            glDeleteShader(fs);
        }
        return 0;
    }

    GLuint const program = glCreateProgram();
    if (program == 0)
    {
        LOG_ERROR(LogCategory::Render, "Shader::CreateProgram: glCreateProgram failed.");
        glDeleteShader(vs);
        glDeleteShader(fs);
        return 0;
    }
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    // The program keeps its own compiled copy; the stage objects are no longer needed.
    glDetachShader(program, vs);
    glDetachShader(program, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        std::array<char, 1024> log{};
        glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
        LOG_ERROR(LogCategory::Render, std::string("Shader: program failed to link:\n") + log.data());
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

GLuint Shader::LoadProgram(std::string const& vertex_path, std::string const& fragment_path)
{
    PROFILE_SCOPE("Shader::LoadProgram");

    std::string const cache_key = vertex_path + "|" + fragment_path;
    if (auto it = g_shader_cache.find(cache_key); it != g_shader_cache.end())
    {
        return it->second;
    }

    std::string const vertex_source   = FileSystem::ReadTextFile(vertex_path);
    std::string const fragment_source = FileSystem::ReadTextFile(fragment_path);

    if (vertex_source.empty() || fragment_source.empty())
    {
        LOG_ERROR(LogCategory::Render,
                  "Shader::LoadProgram: Failed to read '" + vertex_path + "' or '" + fragment_path + "'.");
        return 0;
    }

    GLuint      const program        = CreateProgram(vertex_source, fragment_source);

    if (program == 0)
    {
        LOG_ERROR(LogCategory::Render, "Shader::LoadProgram: failed to build a program from '" + vertex_path + "' and '" + fragment_path + "'.");
        return 0;
    }

    LOG_DEBUG(LogCategory::Render, "Shader::LoadProgram: built program " + std::to_string(program) + " from '" + vertex_path + "' and '" + fragment_path + "'.");
    g_shader_cache[cache_key] = program;
    return program;
}

void Shader::UnloadAll() noexcept
{
    for (auto const& [key, programID] : g_shader_cache)
    {
        glDeleteProgram(programID);
    }
    g_shader_cache.clear();
}