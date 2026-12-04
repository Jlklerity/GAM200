#pragma once

#include "Core/TileSystem/TileMap.hpp"
#include "Core/TileSystem/TileType.hpp"
#include "Logging/Logger.hpp"

class TileMapObject;

// Stores the tile categories detected by a collision check.
struct BinaryMapCollisionResult
{
    bool hitSolid        = false;
    bool hitInteractable = false;
};

extern const TileMapObject* B_Map;

class BinaryMap
{
public:
    // Gets the type of tile at a grid cell.
    static TileType GetCellType(TileMap const& map, Vector2Int cell);

    // Gets the type of tile at a world position.
    static TileType GetWorldType(TileMapObject const& tilemap, Vector2 world_position);

    // Checks whether a cell blocks movement.
    static bool IsSolid(TileMap const& map, Vector2Int cell);

    // Checks whether a cell contains an interactable.
    static bool IsInteractable(TileMap const& map, Vector2Int cell);

    // Checks the tile categories covered by an AABB.
    // position is the centre; halfSize is half the width and height.
    static BinaryMapCollisionResult CheckAABB(TileMapObject const& tilemap, Vector2 position, Vector2 half_size);

    static int RaycastSolidCount(Vector2 start, Vector2 end);
};

