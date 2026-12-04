/**
 * @file  TileMapRegistry.hpp
 * @author Jeremy Lim
 * @brief Stores loaded tile maps by name.
 */
#pragma once

#include "TileMapData.hpp"
#include <string>
#include <unordered_map>

class TileMapRegistry
{
public:
    TileMapRegistry() = default;

     // Load a map file and store it under a custom name/ID (e.g., "Level_1", "Dungeon_Floor2")
    [[nodiscard]] bool LoadTileMap(std::string const& map_name, std::string const& csv_path);

    // Get a specific map to read data or render
    [[nodiscard]] TileMapData const* GetTileMap(std::string const& map_name) const;

     // Unload a map to free up memory when changing zones
    void UnloadTileMap(std::string const& map_name);
    void ClearAllTileMaps();

private:
    // Stores all loaded map data in memory, indexed by name
    std::unordered_map<std::string, TileMapData> m_loadedTileMaps;

};
