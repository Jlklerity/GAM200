/**
 * @file  ProjectFiles.cpp
 * @author Damian Lee
 * @brief File helpers for DevTools: find the project's own data/ and tilemaps/ folders, list, read and write files.
 */
#include "DevTools/ProjectFiles.hpp"

#ifdef ENGINE_DEVTOOLS
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <system_error>

namespace
{
    // The project's data/ folder if this build knows where the project is and the folder exists.
    std::filesystem::path FindProjectData()
    {
#ifdef ENGINE_PROJECT_DIR
        std::filesystem::path const project_data = std::filesystem::path{ ENGINE_PROJECT_DIR } / "data";
        std::error_code error;
        if (std::filesystem::is_directory(project_data, error))
        {
            return project_data;
        }
#endif
        return {};
    }
}

std::filesystem::path ProjectFiles::DataSourceRoot()
{
    static std::filesystem::path const PROJECT_DATA = FindProjectData();
    return PROJECT_DATA.empty() ? DataRuntimeRoot() : PROJECT_DATA;
}

std::filesystem::path ProjectFiles::DataRuntimeRoot()
{
    return "data";
}

std::vector<std::filesystem::path> ProjectFiles::ListFiles(std::filesystem::path const& root, std::string const& extension)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;
    for (auto it = std::filesystem::recursive_directory_iterator(root, error);
         !error && it != std::filesystem::recursive_directory_iterator(); it.increment(error))
    {
        if (it->is_regular_file() && it->path().extension() == extension)
        {
            files.push_back(std::filesystem::relative(it->path(), root));
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::optional<std::string> ProjectFiles::ReadText(std::filesystem::path const& path)
{
    std::ifstream const file{ path, std::ios::binary };
    if (!file)
    {
        return std::nullopt;
    }
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

bool ProjectFiles::WriteText(std::filesystem::path const& path, std::string const& text)
{
    std::error_code error;
    if (path.has_parent_path())
    {
        std::filesystem::create_directories(path.parent_path(), error);
    }
    std::ofstream file{ path, std::ios::binary | std::ios::trunc };
    if (file)
    {
        file << text;
    }
    return static_cast<bool>(file);
}

bool ProjectFiles::UsesCrlf(std::string const& text)
{
    return text.find("\r\n") != std::string::npos;
}

std::string ProjectFiles::SaveDataFile(std::filesystem::path const& relative_path, std::string const& text)
{
    std::filesystem::path const source_path = DataSourceRoot() / relative_path;
    if (!WriteText(source_path, text))
    {
        return "cannot write " + source_path.generic_string();
    }

    if (DataSourceRoot() != DataRuntimeRoot())
    {
        std::filesystem::path const runtime_path = DataRuntimeRoot() / relative_path;
        if (!WriteText(runtime_path, text))
        {
            return "saved the project copy, but cannot write " + runtime_path.generic_string();
        }
    }
    return {};
}

std::string ProjectFiles::SaveTileMapFile(std::string const& csv_name, std::string const& text)
{
    std::string const source_path = FileSystem::TileMapSourcePath(csv_name); // empty in release builds
    if (!source_path.empty() && !WriteText(source_path, text))
    {
        return "cannot write " + source_path;
    }

    std::string const runtime_path = FileSystem::TileMapPath(csv_name);
    if (!WriteText(runtime_path, text))
    {
        return "cannot write " + runtime_path;
    }
    return {};
}

std::filesystem::path ProjectFiles::TileMapReadPath(std::string const& csv_name)
{
    std::string const source_path = FileSystem::TileMapSourcePath(csv_name);
    std::error_code error;
    if (!source_path.empty() && std::filesystem::exists(source_path, error))
    {
        return source_path;
    }
    return FileSystem::TileMapPath(csv_name);
}

#endif // ENGINE_DEVTOOLS
