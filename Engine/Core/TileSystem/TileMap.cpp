#include "Core/TileSystem/TileMap.hpp"
#include <cmath>
#include <utility>

TileMap::TileMap(TileMapData const& data, Vector2 position, float cell_size)
    : m_position{ position }
{
    if (cell_size > 0.0f)
    {
        m_cellSize = cell_size;
    }

    // Only use data whose size matches its cells; anything else leaves an empty 0 x 0 map.
    std::size_t const cell_count   = static_cast<std::size_t>(data.width) * static_cast<std::size_t>(data.height);
    bool const        size_matches = data.width > 0 && data.height > 0 && data.cells.size() == cell_count;
    if (!size_matches)
    {
        return;
    }

    m_size = Vector2Int{ data.width, data.height };
    m_tiles.resize(data.cells.size());

    // Copy the rows bottom-up: the CSV's last line becomes row y = 0, its first line the top row.
    for (int y = 0; y < m_size.y; ++y)
    {
        int const csv_row = m_size.y - 1 - y;
        for (int x = 0; x < m_size.x; ++x)
        {
            m_tiles[static_cast<std::size_t>(y * m_size.x + x)] =
                data.cells[static_cast<std::size_t>(csv_row * m_size.x + x)];
        }
    }
}

void TileMap::SetTiles(TileMapData const& data)
{
    // Rebuild with the constructor, so the cells are read exactly as when the map was first made,
    // then put the tile types back. The old cells are freed, so reloading does not use more memory.
    TileTypeTable types = std::move(m_tileTypes);
    *this               = TileMap{data, m_position, m_cellSize};
    m_tileTypes         = std::move(types);
}

Vector2Int TileMap::GetSize() const noexcept
{
    return m_size;
}

float TileMap::GetCellSize() const noexcept
{
    return m_cellSize;
}

Vector2 TileMap::GetPosition() const noexcept
{
    return m_position;
}

bool TileMap::IsInBounds(Vector2Int cell) const noexcept
{
    bool const column_inside = cell.x >= 0 && cell.x < m_size.x;
    bool const row_inside    = cell.y >= 0 && cell.y < m_size.y;
    return column_inside && row_inside;
}

int TileMap::GetTile(Vector2Int cell) const noexcept
{
    if (!IsInBounds(cell))
    {
        return EMPTY_TILE;
    }

    // Rows are stored one after another, bottom row first, `width` cells each.
    return m_tiles[static_cast<std::size_t>(cell.y * m_size.x + cell.x)];
}

bool TileMap::HasTile(Vector2Int cell) const noexcept
{
    return GetTile(cell) != EMPTY_TILE;
}

void TileMap::SetTileVisible(Vector2Int cell, bool visible)
{
    if (!IsInBounds(cell))
    {
        return;
    }

    // First change ever: make one flag per cell, all visible to begin with.
    if (m_visible.empty())
    {
        m_visible.assign(m_tiles.size(), 1);
    }

    // Stored as a byte: true becomes 1 (drawn), false becomes 0 (hidden).
    m_visible[static_cast<std::size_t>(cell.y * m_size.x + cell.x)] = static_cast<std::uint8_t>(visible);
}

bool TileMap::IsTileVisible(Vector2Int cell) const noexcept
{
    if (!IsInBounds(cell))
    {
        return false;
    }
    if (m_visible.empty())
    {
        return true; // no tile has ever been hidden
    }

    return m_visible[static_cast<std::size_t>(cell.y * m_size.x + cell.x)] != 0;
}

void TileMap::SetTileTypes(TileTypeTable types)
{
    m_tileTypes = std::move(types);
}

TileTypeTable const& TileMap::GetTileTypes() const noexcept
{
    return m_tileTypes;
}

TileType TileMap::GetTileType(Vector2Int cell) const noexcept
{
    int const id = GetTile(cell);
    if (id == EMPTY_TILE)
    {
        return TileType::Empty;
    }

    return m_tileTypes.GetTileType(id);
}
