/**
 * @file  TileType.hpp
 * @author Jeremy Lim
 * @brief TileType: what a tile does in gameplay, and TileTypeTable: the type of each tile ID.
 */
#pragma once
#include <cstdint>
#include <vector>

// What a tile does in gameplay.
enum class TileType : std::uint8_t
{
    Empty,        // 0 // nothing there: the cell holds no tile 
    Floor,        // 1 // can be walked on (the default for every tile)
    Interactable, // 2 // something the player can use: a door, a chest, a switch...
    Collision,    // 3 // blocks movement
};

// The TileType of each tile ID, like the collider type on a Unity Tile asset.
// Set it once per ID and every cell using that ID behaves the same: for example ID 205 (an ice
// wall) is Collision everywhere it appears. Every ID is Floor until it is set.
//
// Give it to a TileMap with TileMap::SetTileTypes, then ask the map with TileMap::GetTileType.
class TileTypeTable
{
public:
    // Sets what tile `id` does in gameplay. Negative IDs (empty cells) are ignored.
    void SetTileType(int id, TileType type);
    // What tile `id` does in gameplay: Floor unless set. Negative IDs (empty cells) give Empty.
    [[nodiscard]] TileType GetTileType(int id) const noexcept;

private:
    // m_types[id] is the type of tile `id`. It only grows as far as the highest ID that was set;
    // IDs past its end have never been set, so they are Floor.
    std::vector<TileType> m_types;
};
