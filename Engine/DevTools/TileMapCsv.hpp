/**
 * @file  TileMapCsv.hpp
 * @author Damian Lee & Teo Zijie
 * @brief Reads and writes the tile map CSV files the level editor saves.
 */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace TileMapCsv
{
    // Reads rows of comma-separated tile IDs. Returns false if a row has a different length.
    bool Parse(std::string const& text, std::vector<int>& tiles, glm::ivec2& size);
    // The tiles as CSV text. `use_crlf` writes Windows line endings, for files that had them.
    [[nodiscard]] std::string Format(std::vector<int> const& tiles, glm::ivec2 size, bool use_crlf);
}
