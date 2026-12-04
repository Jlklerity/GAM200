/**
 * @file  ProjectFiles.hpp
 * @author Damian Lee
 * @brief File helpers for DevTools: find the project's own data/ and tilemaps/ folders, list, read and write files.
 */
#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// The game reads data/ and tilemaps/ from copies next to the executable, which a rebuild overwrites.
// DevTools therefore saves into the project's own folders (so edits last and can be committed) and
// also into the copies (so the running game sees them).
namespace ProjectFiles
{
    // The project's data/ folder, or the copy next to the executable if the project is unknown.
    [[nodiscard]] std::filesystem::path DataSourceRoot();
    // data/ next to the executable, relative to the working directory.
    [[nodiscard]] std::filesystem::path DataRuntimeRoot();

    // Every file under `root` with this extension (e.g. ".json"), relative to `root`, sorted.
    [[nodiscard]] std::vector<std::filesystem::path> ListFiles(std::filesystem::path const& root,
                                                              std::string const& extension);
    // The whole file, or nothing if it can't be opened.
    [[nodiscard]] std::optional<std::string> ReadText(std::filesystem::path const& path);
    // Replaces the file with `text`, creating its folder if needed. False if it can't be written.
    bool WriteText(std::filesystem::path const& path, std::string const& text);
    // True if the text uses Windows line endings, so a rewrite can keep them.
    [[nodiscard]] bool UsesCrlf(std::string const& text);

    // Writes data/<relative_path> in the project and in the copy next to the executable.
    // Returns an empty string on success, otherwise what went wrong.
    [[nodiscard]] std::string SaveDataFile(std::filesystem::path const& relative_path, std::string const& text);
    // Writes tilemaps/<csv_name> in the project (where the game watches for changes) and in the copy.
    // Returns an empty string on success, otherwise what went wrong.
    [[nodiscard]] std::string SaveTileMapFile(std::string const& csv_name, std::string const& text);
    // tilemaps/<csv_name> to read from: the project's file if known, else the copy.
    [[nodiscard]] std::filesystem::path TileMapReadPath(std::string const& csv_name);
}
