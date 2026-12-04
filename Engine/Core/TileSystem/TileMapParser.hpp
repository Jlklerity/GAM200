/**
 * @file  TileMapParser.hpp
 * @author Jeremy Lim
 * @brief Loads a TileMapData from a CSV file.
 */
#pragma once

#include "Core/TileSystem/TileMapData.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace TileMapParser
{
    // Loads maps/<fileName>. Logs the reason and returns nothing if the file is missing or invalid.
    [[nodiscard]] std::optional<TileMapData> LoadCSV(std::string const& csv_path);
    // Parses CSV text that is already in memory. sourceName is only used in error messages.
    [[nodiscard]] std::optional<TileMapData> ParseCSV(std::string_view text, std::string_view source_name);
};