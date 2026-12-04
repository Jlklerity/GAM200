#include "Core/Platform/FileSystem/FileSystem.hpp"

namespace
{
    // Folder the executable is in, ending with a slash. Empty if SDL can't tell.
    std::string ExecutableFolder()
    {
        char* path = SDL_GetBasePath();
        if (path == nullptr)
        {
            LOG_ERROR(
                LogCategory::Serialization, 
                std::string("FileSystem: cannot determine the executable folder, asset path should be relative: ") +
                      SDL_GetError());
            return {};
        }
        std::string result{ path };
        SDL_free(path);
        LOG_DEBUG(LogCategory::Serialization, "FileSystem: executable folder is '" + result + "'");
        return result;
    }

    // Full path to <executable folder>/<folder>/<name>.
    std::string AssetPath(std::string const& folder, std::string const& name)
    {
        static std::string const BASE = ExecutableFolder(); // never changes, so look it up once
        return BASE + folder + "/" + name;
    }
}

std::string FileSystem::ShaderPath(std::string const& name) 
{
    return AssetPath("shaders", name);
}

std::string FileSystem::ImagePath(std::string const& name) 
{
    return "images/" + name;
}

std::string FileSystem::PrefabPath(std::string const& name)
{
    return "data/prefabs/" + name + ".json";
}

std::string FileSystem::ScenePath(std::string const& name)
{
    return "data/scenes/" + name;
}

std::string FileSystem::TileMapPath(std::string const& name)
{
    return AssetPath("tilemaps", name); 
}

std::string FileSystem::FontPath(std::string const& name)
{
    return AssetPath("fonts", name);
}

std::string FileSystem::TileMapSourcePath([[maybe_unused]] std::string const& name)
{
#if defined(ENGINE_TILEMAP_SOURCE_DIR) && !defined(NDEBUG)
    return std::string{ENGINE_TILEMAP_SOURCE_DIR} + name; // set by Engine/CMakeLists.txt
#else
    return {};
#endif
}

std::string FileSystem::ReadTextFile(std::string const& path)
{
    SDL_RWops* file = SDL_RWFromFile(path.c_str(), "rb");
    if (file == nullptr)
    {
        LOG_ERROR(LogCategory::Serialization, "FileSystem::ReadTextFile: cannot open '" + path + "': " + SDL_GetError());
        return {};
    }

    Sint64 const size = SDL_RWsize(file);
    if (size <= 0)
    {
        LOG_ERROR(LogCategory::Serialization, "FileSystem::ReadTextFile: '" + path + "' is empty or unsized: " + SDL_GetError());
        SDL_RWclose(file);
        return {};
    }

    std::string  result(static_cast<std::size_t>(size), '\0');
    size_t const read = SDL_RWread(file, result.data(), 1, result.size());
    SDL_RWclose(file);

    if (read != result.size())
    {
        LOG_ERROR(LogCategory::Serialization, "FileSystem::ReadTextFile: short read on '" + path + "' (" + std::to_string(read) + " of " +
                  std::to_string(result.size()) + " bytes)");
        return {};
    }
    return result;
}
