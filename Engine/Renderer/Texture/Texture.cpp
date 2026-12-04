#include "Renderer/Texture/Texture.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"

// stb_image lives only in this file: the implementation is compiled here, PNG and JPEG only.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#if defined(_MSC_VER)
#    pragma warning(push, 0)
#endif
#include "stb_image.h"
#if defined(_MSC_VER)
#    pragma warning(pop)
#endif

TexturePtr Texture::Load(std::string const& file_name)
{
    std::string const path = FileSystem::ImagePath(file_name);

    // Image files start at the top-left, GL UVs start at the bottom-left.
    stbi_set_flip_vertically_on_load(1);

    int      width = 0, height = 0, channels = 0;
    stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4); // always RGBA
    if (pixels == nullptr)
    {
        LOG_ERROR(LogCategory::Render, "Texture::Load: failed to load '" + path + "': " + stbi_failure_reason());
        return nullptr;
    }

    TexturePtr texture{ new Texture() }; // private constructor, so no make_shared
    texture->m_width    = static_cast<int>(width);
    texture->m_height   = static_cast<int>(height);
    texture->m_fileName = file_name;

    glGenTextures(1, &texture->m_handle);
    glBindTexture(GL_TEXTURE_2D, texture->m_handle);
    // Nearest filtering keeps pixel art crisp; clamping stops the edges bleeding into each other.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);
    return texture;
}

TexturePtr Texture::Create(int width, int height, std::span<std::uint8_t const> rgba_pixels)
{ 
    if (width <= 0 || height <= 0)
    {
        LOG_ERROR(LogCategory::Render, "Texture::Create: size " + std::to_string(width) + " x " + std::to_string(height) +
                  " must be above 0");
        return nullptr;
    }

    std::size_t const needed = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4;
    if (rgba_pixels.size() < needed)
    {
        LOG_ERROR(LogCategory::Render, "Texture::Create: got " + std::to_string(rgba_pixels.size()) + " bytes, needs " +
                  std::to_string(needed));
        return nullptr;
    }

    TexturePtr texture{new Texture()}; // private constructor, so no make_shared
    texture->m_width  = width;
    texture->m_height = height;

    glGenTextures(1, &texture->m_handle);
    glBindTexture(GL_TEXTURE_2D, texture->m_handle);
    // Same settings as Load: crisp pixels, no bleeding at the edges.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba_pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

Texture::~Texture()
{
    if (m_handle != 0)
    {
        glDeleteTextures(1, &m_handle);
    }
}
