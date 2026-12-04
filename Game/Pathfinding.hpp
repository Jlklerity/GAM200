#pragma once
#include "Engine.hpp"
#include <vector>

namespace Pathfinding
{
    // Flag true if enemy standing on cell (read-only)
    [[nodiscard]] bool IsWalkable(const TileMapObject& map, Vector2Int cell);

    //[[nodiscard]] bool LineOfSight(const TileMap& map, Vector2 from, Vector2 to);

    // Shortest route from start to goal on tile map, by avoiding walls and empty cell
    [[nodiscard]] std::vector<Vector2> FindPath(const TileMapObject& tilemap, Vector2 start, Vector2 goal);
}