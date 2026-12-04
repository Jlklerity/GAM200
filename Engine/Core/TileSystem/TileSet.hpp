/**
 * @file  TileSet.hpp
 * @author Jeremy Lim
 * @brief TileSet: how a tilesheet image is cut into equal tiles, and where each tile ID sits on it.
 */
#pragma once
#include "Core/Vector.hpp"

// The part of a texture that one tile covers, in UVs (0 to 1 across the whole image).
// min is the bottom-left corner and max is the top-right corner, the same as SpriteRenderer::UvMin/UvMax.
struct TileUVRect
{
    Vector2 min{ 0.0f, 0.0f };
    Vector2 max{ 0.0f, 0.0f };
};

// Describes a tilesheet image cut into a grid of equal tiles: `columns` tiles across, `rows` tiles down.
//
// Tile IDs start at 0 in the top-left corner and count left to right, then top to bottom:
//
//     0            1            ...  columns - 1
//     columns      columns + 1  ...  2 * columns - 1
//     ...
//
// A TileSet only knows the layout, not the image itself, so it is pure maths: it can be tested
// without a window or a GPU. The texture is paired with it when the tile map is drawn.
class TileSet
{
public:
    // A sheet `columns` tiles across and `rows` tiles down. Values below 1 are ignored,
    // so the sheet keeps at least 1 tile across and down.
    constexpr TileSet(int columns, int rows) noexcept
    {
        if (columns > 0) m_columns = columns;
        if (rows > 0) m_rows = rows;
    }

    [[nodiscard]] constexpr int GetColumns() const noexcept
    {
        return m_columns;
    }

    [[nodiscard]] constexpr int GetRows() const noexcept
    {
        return m_rows;
    }

    // How many tiles the sheet holds. Valid IDs are 0 to GetTileCount() - 1.
    [[nodiscard]] constexpr int GetTileCount() const noexcept
    {
        return m_columns * m_rows;
    }

    // True if `id` is a tile on this sheet. Empty cells (-1) and IDs past the last tile are not.
    [[nodiscard]] constexpr bool IsValidTile(int id) const noexcept
    {
        return id >= 0 && id < GetTileCount();
    }

    // The ID of the tile at `sheetCell` on the sheet: x = column, y = row, both counted from the
    // top-left. For example, on a 64-column sheet, (2, 2) is ID 130. Returns -1 if the cell is off the sheet.
    [[nodiscard]] constexpr int GetTileId(Vector2Int sheetCell) const noexcept
    {
        bool const columnOnSheet = sheetCell.x >= 0 && sheetCell.x < m_columns;
        bool const rowOnSheet    = sheetCell.y >= 0 && sheetCell.y < m_rows;
        if (!columnOnSheet || !rowOnSheet) return -1;

        // Every row above holds `m_columns` tiles, then count along the row.
        return sheetCell.y * m_columns + sheetCell.x;
    }

    // The rectangle of the tilesheet image that shows tile `id`, in UVs (0 to 1 across the image).
    // Check IsValidTile first: an invalid ID gives an empty rectangle at (0, 0).
    [[nodiscard]] TileUVRect GetTileUVRect(int id) const noexcept;

private:
    static constexpr float k_uvInsetFactor = 1e-4f;
    int m_columns = 1;
    int m_rows    = 1;
};
