/**
 * @file  Shader.hpp
 * @author Jeremy Lim
 * @brief Compiles and links GL shader programs.
 */
#pragma once
#include "Core/Pch.hpp"

// Building GL shader programs. Every function logs the GL error and returns 0 on failure.
namespace Shader
{
    // Compiles a vertex and a fragment shader from source and links them into a program.
    [[nodiscard]] GLuint CreateProgram(std::string const& vertex_source, std::string const& fragment_source) noexcept;
    // Same, reading the sources from files first.
    [[nodiscard]] GLuint LoadProgram(std::string const& vertex_path, std::string const& fragment_path);

    void UnloadAll() noexcept;
}
