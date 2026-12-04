/**
 * @file  TileMap.hpp
 * @author Jeremy Lim
 * @brief TileMap: a grid of tile IDs placed in the world, with Unity-style cell lookups.
 */
#pragma once
#include "Core/Vector.hpp"
#include "Core/TileSystem/TileMapData.hpp"
#include "Core/TileSystem/TileType.hpp"
#include <cstdint>
#include <vector>

// A grid of tile IDs placed in the world, like Unity's Tilemap.
//
// Cells are addressed as Vector2Int(x, y): x = column, y = row. As in Unity, cell (0, 0) is the
// bottom-left cell and y goes up. The CSV is written top row first, so its rows are flipped once,
// when the map is built: the CSV's last line becomes row 0 and its first line becomes the top row.
//
//     y = 2   [ (0,2) ][ (1,2) ][ (2,2) ]   <- first line of the CSV
//     y = 1   [ (0,1) ][ (1,1) ][ (2,1) ]
//     y = 0   [ (0,0) ][ (1,0) ][ (2,0) ]   <- last line of the CSV
//               x = 0    x = 1    x = 2
//
// Every cell is a square `cell_size` world units wide. `position` is the world position of the
// bottom-left corner of cell (0, 0), so the map covers position to position + size * cellSize.
//
// Each cell can also be hidden on its own (SetTileVisible): a hidden tile still exists for gameplay,
// GetTile and HasTile still see it, but it is not drawn until it is made visible again.
//
// A map can also be given a TileTypeTable (SetTileTypes) saying what each tile ID does in gameplay,
// so it can answer GetTileType for any cell, even when the map is not drawn.
//
// A TileMap only knows IDs and where the cells are, not what the tiles look like, so it is pure
// maths: it can be tested without a window or a GPU.
class TileMap
{
public:
    // The tile ID of a cell with nothing in it. Matches Tiled's CSV export.
    static constexpr int EMPTY_TILE = -1;

    // Builds the map from loaded CSV data. A cellSize of 0 or less is treated as 1.
    //explicit TileMap(TileMapData const& data, Vector2 position = Vector2{ 0.0f }, float cellSize = 1.0f);

    // World position of the bottom-left corner of cell (0, 0).
    [[nodiscard]] Vector2 GetPosition() const noexcept;

    // True if `cell` is inside the map. Like Unity's Tilemap.cellBounds.Contains.
    [[nodiscard]] bool IsInBounds(Vector2Int cell) const noexcept;
    // The tile ID in `cell`, or EmptyTile if the cell is empty or outside the map. Like Unity's Tilemap.GetTile.
    [[nodiscard]] int GetTile(Vector2Int cell) const noexcept;
    // True if `cell` holds a tile. Like Unity's Tilemap.HasTile.
    [[nodiscard]] bool HasTile(Vector2Int cell) const noexcept;

    // Shows or hides the tile in `cell` without removing it. Cells outside the map are ignored.
    void SetTileVisible(Vector2Int cell, bool visible);
    // True if the tile in `cell` is drawn. Every cell starts visible; cells outside the map are not.
    [[nodiscard]] bool IsTileVisible(Vector2Int cell) const noexcept;
    
    // How many cells across (x) and up (y). Like Unity's Tilemap.size.
    [[nodiscard]] Vector2Int GetSize() const noexcept;

    // Gives the map the gameplay type of each tile ID. The map keeps its own copy, so set the
    // types first: changing your TileTypeTable afterwards does not change the map.
    void SetTileTypes(TileTypeTable types);
    // The map's tile types. Every ID is Floor until SetTileTypes is given a table that says otherwise.
    [[nodiscard]] TileTypeTable const& GetTileTypes() const noexcept;
    // What the tile in `cell` does in gameplay. Empty if the cell is empty or outside the map.
    [[nodiscard]] TileType GetTileType(Vector2Int cell) const noexcept;

private:
    // A map's tiles come only from its CSV: game code cannot replace them. Only TileMapObject
    // does, to reload the map when its CSV is saved.
    friend class TileMapObject;
    friend class Scene;
    friend class TileMapTestHelper;

    // Builds the map from loaded CSV data. A cellSize of 0 or less is treated as 1.
    explicit TileMap(TileMapData const& data, Vector2 position = Vector2{0.0f}, float cell_size = 1.0f);
    // Width and height of one cell in world units. Like Unity's Grid.cellSize.
    [[nodiscard]] float GetCellSize() const noexcept;

     // Replaces every cell with `data`, read the same way as the constructor (rows flipped). Keeps the
    // position, cell size and tile types; every tile becomes visible again. Data whose size does not
    // match its cells leaves an empty 0 x 0 map. Used to reload a map whose CSV was edited.
    void SetTiles(TileMapData const& data);

    std::vector<int> m_tiles;               // one ID per cell, bottom row first: m_tiles[y * width + x]
    Vector2Int       m_size{ 0, 0 };        // cells across and up
    Vector2          m_position{ 0.0f };    // bottom-left corner of cell (0, 0)
    float            m_cellSize = 1.0f;     // world size of one cell
    TileTypeTable    m_tileTypes;           // what each tile ID does in gameplay

    // One flag per cell, same order as m_tiles: 1 = drawn, 0 = hidden. Empty until the first tile
    // is hidden, and empty means every tile is visible, so maps that never hide a tile cost nothing.
    std::vector<std::uint8_t> m_visible;
};
