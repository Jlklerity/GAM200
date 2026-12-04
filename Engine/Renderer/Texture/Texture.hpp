/**
 * @file  Texture.hpp
 * @author Jeremy Lim
 * @brief Loads an image file into a GL texture.
 */
#pragma once
#include "Core/Pch.hpp"
#include <cstdint>
#include <span>

class Texture;
using TexturePtr = std::shared_ptr<Texture>;

// An image loaded from images/ and uploaded to the GPU. Drawn pixel-art style (no smoothing).
class Texture
{
public:
    // Loads images/<fileName> (PNG or JPEG). Logs and returns nullptr if it can't be loaded.
    [[nodiscard]] static TexturePtr Load(std::string const& file_name);

    ~Texture();
    // Non-copyable: owns a GL texture. Share it through TexturePtr.
    Texture(Texture const&)            = delete;
    Texture& operator=(Texture const&) = delete;

    // GL texture name, used by the renderer.
    [[nodiscard]] GLuint Handle() const noexcept
    {
        return m_handle;
    }

    // Size of the image in pixels.
    [[nodiscard]] int GetWidth() const noexcept 
    {
        return m_width;
    }

    [[nodiscard]] int GetHeight() const noexcept
    {
        return m_height;
    }

    // The file in images/ this texture was loaded from, so a saved scene can load it again.
    // Empty for textures made in code (font atlases), which can't be saved.
    [[nodiscard]] std::string const& GetFileName() const noexcept
    {
        return m_fileName;
    }

private:
    friend class Font;
    Texture() = default;

    [[nodiscard]] static TexturePtr Create(int width, int height, std::span<std::uint8_t const> rgba_pixels); //used only by Font class

    GLuint m_handle = 0;
    int    m_width  = 0;
    int    m_height = 0;
    std::string m_fileName;
};
