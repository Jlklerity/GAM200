/**
 * @file  FileSystem.hpp
 * @author Jeremy Lim
 * @brief Asset folder paths and plain file reading.
 */
#pragma once
#include "Core/Pch.hpp"

// Paths to the asset folders shipped next to the executable, and plain file reading.
namespace FileSystem
{
    // Full path to a file in shaders/.
    [[nodiscard]] std::string ShaderPath(std::string const& name);
    // Path to a file in images/, relative to the working directory, so the game must be started
    // from the folder that holds images/ (Visual Studio does this, see Game/CMakeLists.txt).
    [[nodiscard]] std::string ImagePath(std::string const& name);
    // Path to data/prefabs/<name>.json, relative to the working directory like ImagePath.
    [[nodiscard]] std::string PrefabPath(std::string const& name);
    // Path to a file in data/scenes/, relative to the working directory like ImagePath.
    [[nodiscard]] std::string ScenePath(std::string const& name);
    // Full path to a file in tilemaps/.
    [[nodiscard]] std::string TileMapPath(std::string const& name);
    // Full path to a file in fonts/.
    [[nodiscard]] std::string FontPath(std::string const& name);
    // Full path to a file in the project's own tilemaps/ folder, the one you edit, not the copy next
    // to the executable. Used to reload a map when its CSV is saved. Empty in release and web builds.
    [[nodiscard]] std::string TileMapSourcePath(std::string const& name);
    // Reads a whole file into a string. Logs and returns an empty string on failure.
    [[nodiscard]] std::string ReadTextFile(std::string const& path);
}
