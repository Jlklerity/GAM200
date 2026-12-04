
#include "BinaryMap.hpp"
#include "GameObjects/TileMapObject.hpp"
#include <cmath>

TileType BinaryMap::GetCellType(TileMap const& map, Vector2Int cell) 
{
    return map.GetTileType(cell);
}

TileType BinaryMap::GetWorldType(TileMapObject const& tilemap, Vector2 world_position)
{
    return tilemap.Map().GetTileType(tilemap.WorldToCell(world_position));
}

bool BinaryMap::IsSolid(TileMap const& map, Vector2Int cell)
{
    return (GetCellType(map, cell) == TileType::Collision);
}

bool BinaryMap::IsInteractable(TileMap const& map, Vector2Int cell)
{
    return GetCellType(map, cell) == TileType::Interactable;
}

BinaryMapCollisionResult BinaryMap::CheckAABB(TileMapObject const& tilemap, Vector2 position, Vector2 half_size)
{
    BinaryMapCollisionResult result;
    TileMap const&           map = tilemap.Map();

    // Calculate the AABB's world-space bounds.
    Vector2 const min = position - half_size;
    Vector2 max = position + half_size;

    // Avoid including the next tile when the right or top
    // boundary lies exactly on a grid boundary.
    max.x = std::nextafter(max.x, min.x);
    max.y = std::nextafter(max.y, min.y);

    // Convert the AABB bounds into grid coordinates.
    Vector2Int const min_cell = tilemap.WorldToCell(min);
    Vector2Int const max_cell = tilemap.WorldToCell(max);

    // Examine each grid cell covered by the AABB.
    for (int y = min_cell.y; y <= max_cell.y; ++y)
    {
        for (int x = min_cell.x; x <= max_cell.x; ++x)
        {
            Vector2Int const cell{x, y};
            TileType const   type = GetCellType(map, cell);

            if (type == TileType::Collision)
            {
                result.hitSolid = true;
            }
            else if (type == TileType::Interactable)
            {
                result.hitInteractable = true;
            }

            // No need to continue once both categories are found.
            if (result.hitSolid && result.hitInteractable)
            {
                return result;
            }
        }
    }

    return result;
}


int BinaryMap::RaycastSolidCount(Vector2 start, Vector2 end)
{
    TileMap const& map = B_Map->Map();

    // Calculate the ray direction and length.
    Vector2 const ray       = end - start;
    float const   ray_length = std::sqrt(ray.x * ray.x + ray.y * ray.y);

    // Prevent division by zero.
    if (ray_length == 0.0f)
    {
        return IsSolid(map, B_Map->WorldToCell(start)) ? 1 : 0;
    }

    Vector2 const direction = ray / ray_length;

    // Derive the tile dimensions.
    Vector2 const cell_size = B_Map->GetCellCenterWorld(Vector2Int{1, 1}) - B_Map->GetCellCenterWorld(Vector2Int{0, 0});

    Vector2Int cell = B_Map->WorldToCell(start);

    int solid_count = 0;

    // Count the starting tile.
    if (IsSolid(map, cell))
    {
        ++solid_count;
    }

    // Determine the direction of traversal.
    int const step_x = static_cast<int>(direction.x > 0.0f) - static_cast<int>(direction.x < 0.0f);
    int const step_y = static_cast<int>(direction.y > 0.0f) - static_cast<int>(direction.y < 0.0f);

    constexpr float INFINITE_DISTANCE = std::numeric_limits<float>::infinity();

    // Distance between successive grid crossings.
    float const delta_x = (step_x != 0) ? cell_size.x / std::abs(direction.x) : INFINITE_DISTANCE;

    float const delta_y = (step_y != 0) ? cell_size.y / std::abs(direction.y) : INFINITE_DISTANCE;
    // Get the centre of the current cell.
    Vector2 const cell_center = B_Map->GetCellCenterWorld(cell);

    // Calculate the next boundary based on ray direction.
    float const boundary_x = cell_center.x + static_cast<float>(step_x) * cell_size.x * 0.5f;
    float const boundary_y = cell_center.y + static_cast<float>(step_y) * cell_size.y * 0.5f;

    // Distance from start to the first boundary on each axis.
    float next_x = (step_x != 0) ? (boundary_x - start.x) / direction.x : INFINITE_DISTANCE;

    float next_y = (step_y != 0) ? (boundary_y - start.y) / direction.y : INFINITE_DISTANCE;

    // Traverse the grid until the ray reaches its endpoint.
    while (true)
    {
        if (next_x < next_y)
        {
            // Stop before crossing a boundary beyond the endpoint.
            if (next_x >= ray_length)
            {
                break;
            }

            cell.x += step_x;
            next_x += delta_x;
        }
        else if (next_y < next_x)
        {
            if (next_y >= ray_length)
            {
                break;
            }

            cell.y += step_y;
            next_y += delta_y;
        }
        else
        {
            // Cross a grid corner.
            if (next_x >= ray_length)
            {
                break;
            }

            cell.x += step_x;
            cell.y += step_y;

            next_x += delta_x;
            next_y += delta_y;
        }

        // DEBUG: Check the tile type being visited by the ray.
        int const         debug_int = static_cast<int>(map.GetTile(cell));

        std::string const str      = std::to_string(debug_int);
        LOG_DEBUG(LogCategory::Physics,str);

        if (IsSolid(map, cell))
        {
            ++solid_count;
        }
    }
    std::string const str = std::to_string(solid_count);
    LOG_DEBUG(LogCategory::Physics, str);
    return solid_count;
}
