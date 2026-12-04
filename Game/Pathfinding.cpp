#include "Pathfinding.hpp"
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

// Register Walkable tiles
bool Pathfinding::IsWalkable(const TileMapObject& tilemap, Vector2Int cell)
{
    if (!tilemap.Map().IsInBounds(cell))
    {
        return false; // off the map, cannot stand there
    }

    const TileType type = tilemap.Map().GetTileType(cell);

    return type == TileType::Floor || type == TileType::Interactable;
}

//bool Pathfinding::LineOfSight(const TileMap& map, Vector2 from, Vector2 to) {}

std::vector<Vector2> Pathfinding::FindPath(const TileMapObject& tilemap, Vector2 start, Vector2 goal)
{
    const TileMap& map = tilemap.Map();

    //map world cell
    const Vector2Int start_cell = tilemap.WorldToCell(start);
    const Vector2Int goal_cell  = tilemap.WorldToCell(goal);

    // Early return
    if (!IsWalkable(tilemap, start_cell) || !IsWalkable(tilemap, goal_cell))
    {
        return {}; // no valid road possible
    }
    if (start_cell == goal_cell) 
    {
        return {goal}; //Entity have reach the dest
    }
    
    // Get size
    const Vector2Int size      = map.GetSize();
    const int        cell_count = size.x * size.y; //50 * 50

    // cell -> array id
    auto to_index   = [size](Vector2Int cell) 
                       { return cell.y * size.x + cell.x;  };

    // array id -> cell 
    auto to_cell    = [size](int index) 
                       { return Vector2Int{ index % size.x, index / size.x};  };

    // Estimated steps towards the goal (BFS) : h
    auto heuristic = [goal_cell](Vector2Int cell)
                       { return std::abs(cell.x - goal_cell.x) + std::abs(cell.y - goal_cell.y); };

    // uniform cost : g
    std::vector<int> g_cost (cell_count, std::numeric_limits<int>::max());

    // Cell the enemy arrived from
    std::vector<int> parent (cell_count, -1);

    // closed list - finish exploring
    std::vector<bool> closed (cell_count, false);


    using OpenEntry = std::pair<int, int>;

    // open list
    std::priority_queue<OpenEntry, std::vector<OpenEntry>, std::greater<OpenEntry>> open;

    const int start_id = to_index(start_cell);
    const int end_id   = to_index(goal_cell);
    
    //Starting point
    g_cost[start_id] = 0;
    open.push({heuristic(start_cell), start_id});

    // initialize 4 directions check (soon 8)
    const Vector2Int dirs[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    //Main A* loop
    while (!open.empty())
    {
        //Take in the best cell to walk towards.
        const int current_index = open.top().second;

        open.pop();

        // skip the stale ids
        if (closed[current_index])
        {
            continue;
        }

        // build path as goal reached
        if (current_index == end_id)
        {
            std::vector<Vector2> path;
            for (int i = end_id; i != start_id; i = parent[i])
            {
                path.push_back(tilemap.GetCellCenterWorld(to_cell(i)));
            }
            std::reverse(path.begin(), path.end());
            path.back() = goal;
            return path;
        }

        //marked it as explored
        closed[current_index] = true;
        const Vector2Int current_cell = to_cell(current_index);

        //check neighbours
        for (const Vector2Int& dir : dirs)
        {
            //neighbour call
            const Vector2Int nxt = current_cell + dir;

            // walls / hole / out of bound
            if (!IsWalkable(tilemap, nxt))
            {
                continue;
            }

            // wthin bound
            const int next_id = to_index(nxt);

            if (closed[next_id])
            {
                continue;
            }

            const int new_g = g_cost[current_index] + 1;

            if (new_g < g_cost[next_id])
            {
                g_cost[next_id] = new_g;
                parent[next_id] = current_index;
                //open.push({newG, nextId});
                //open.push({heuristic(nxt), nextId});
                open.push({new_g + heuristic(nxt), next_id});
            }
        }
    }
    return {};
}

