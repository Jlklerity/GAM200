#include "Logging/Logger.hpp"
#include "Core/TileSystem/TileSet.hpp"
#include <string>
 

TileUVRect TileSet::GetTileUVRect(int id) const noexcept
{
    if (!IsValidTile(id))
    {
        return TileUVRect{};
    }

    // Which column and row of the sheet the tile is in, counting from the top-left.
    // Example with 64 columns: ID 130 -> column 130 % 64 = 2, row 130 / 64 = 2.
    int const column = id % m_columns;
    int const row    = id / m_columns;

    // The whole image is 1 x 1 in UVs, so one tile is 1/columns wide and 1/rows tall.
    float const tile_width  = 1.0f / static_cast<float>(m_columns);  
    float const tile_height = 1.0f / static_cast<float>(m_rows);

    float const inset_x = tile_width * k_uvInsetFactor;
    float const inset_y = tile_height * k_uvInsetFactor;

    // Rows count down from the top of the image, but UV y counts up from the bottom
    // (images are flipped when they load). So row 0 is the top strip of UV space,
    // from y = 1 - tileHeight up to y = 1; each row below it is one tileHeight lower.
    TileUVRect rect;
    rect.min = Vector2{ static_cast<float>(column) * tile_width + inset_x, 1.0f - static_cast<float>(row + 1) * tile_height + inset_y };
    rect.max = Vector2{ static_cast<float>(column + 1) * tile_width + inset_x, 1.0f - static_cast<float>(row) * tile_height + inset_y};
 
    return rect;
}
