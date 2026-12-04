/**
 * @file  PathfindingTests.cpp
 * @author Teo Zijie
 * @brief Checks which cells can be walked on, and that paths are connected, walkable and the shortest.
 */
#include "Pathfinding.hpp"
#include "TestSupport.hpp"
#include <cstdlib>
#include <deque>
#include <map>
#include <utility>

namespace
{
    using PathfindingTests = TileMapTest;

    // Steps between two cells by plain breadth-first search, or -1 if there is no way.
    int ShortestSteps(TileMapObject const& map, Vector2Int start, Vector2Int goal)
    {
        std::map<std::pair<int, int>, int> steps{ { { start.x, start.y }, 0 } };
        std::deque<Vector2Int>             open{ start };
        while (!open.empty())
        {
            Vector2Int const cell = open.front();
            open.pop_front();
            int const count = steps[{ cell.x, cell.y }];
            if (cell == goal)
            {
                return count;
            }
            for (Vector2Int const direction : { Vector2Int{ 1, 0 }, Vector2Int{ -1, 0 }, Vector2Int{ 0, 1 }, Vector2Int{ 0, -1 } })
            {
                Vector2Int const next = cell + direction;
                if (Pathfinding::IsWalkable(map, next) && steps.try_emplace({ next.x, next.y }, count + 1).second)
                {
                    open.push_back(next);
                }
            }
        }
        return -1;
    }

    // Every point is on a walkable cell next to the one before it, and the last one is the goal.
    void ExpectValidPath(TileMapObject const& map, Vector2 start, Vector2 goal, std::vector<Vector2> const& path)
    {
        ASSERT_FALSE(path.empty());
        Vector2Int previous = map.WorldToCell(start);
        for (Vector2 const& point : path)
        {
            Vector2Int const cell = map.WorldToCell(point);
            EXPECT_TRUE(Pathfinding::IsWalkable(map, cell)) << cell.x << ", " << cell.y;
            EXPECT_EQ(std::abs(cell.x - previous.x) + std::abs(cell.y - previous.y), 1) << cell.x << ", " << cell.y;
            previous = cell;
        }
        EXPECT_EQ(path.back(), goal);
    }
}

TEST_F(PathfindingTests, OnlyFloorAndInteractableCanBeWalkedOn)
{
    TileMapObject const& map = MakeMap("0,1,2,-1\n");
    EXPECT_TRUE(Pathfinding::IsWalkable(map, Vector2Int{ 0, 0 }));
    EXPECT_FALSE(Pathfinding::IsWalkable(map, Vector2Int{ 1, 0 })); // wall
    EXPECT_TRUE(Pathfinding::IsWalkable(map, Vector2Int{ 2, 0 }));
    EXPECT_FALSE(Pathfinding::IsWalkable(map, Vector2Int{ 3, 0 })); // hole
    EXPECT_FALSE(Pathfinding::IsWalkable(map, Vector2Int{ -1, 0 }));
    EXPECT_FALSE(Pathfinding::IsWalkable(map, Vector2Int{ 4, 0 }));
    EXPECT_FALSE(Pathfinding::IsWalkable(map, Vector2Int{ 0, 1 }));
}

TEST_F(PathfindingTests, StraightPathStopsExactlyAtTheGoal)
{
    TileMapObject const&       map = MakeMap("0,0,0,0\n");
    Vector2 const              goal{ 3.2f, 0.7f };
    std::vector<Vector2> const path = Pathfinding::FindPath(map, Center(0, 0), goal);
    EXPECT_EQ(path, (std::vector<Vector2>{ Center(1, 0), Center(2, 0), goal }));
}

TEST_F(PathfindingTests, PathGoesAroundAWall)
{
    TileMapObject const& map = MakeMap("0,0,0,0,0\n"
                                       "0,1,1,1,0\n"
                                       "0,1,1,1,0\n"
                                       "0,1,1,1,0\n");
    std::vector<Vector2> const path = Pathfinding::FindPath(map, Center(0, 0), Center(4, 0));
    ExpectValidPath(map, Center(0, 0), Center(4, 0), path);
    EXPECT_EQ(path.size(), 10u);
}

TEST_F(PathfindingTests, PathDoesNotCutCorners)
{
    TileMapObject const& map = MakeMap("1,0\n"
                                       "0,1\n");
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(0, 0), Center(1, 1)).empty());
}

TEST_F(PathfindingTests, NoPathGivesNothing)
{
    TileMapObject const& map = MakeMap("0,1,0,-1\n");
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(0, 0), Center(2, 0)).empty()); // walled off
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(0, 0), Center(1, 0)).empty()); // goal in a wall
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(1, 0), Center(0, 0)).empty()); // start in a wall
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(2, 0), Center(3, 0)).empty()); // goal in a hole
    EXPECT_TRUE(Pathfinding::FindPath(map, Center(0, 0), Center(9, 9)).empty()); // goal off the map
}

TEST_F(PathfindingTests, GoalInTheSameCellIsTheWholePath)
{
    TileMapObject const& map = MakeMap("0,0\n");
    Vector2 const        goal{ 0.9f, 0.1f };
    EXPECT_EQ(Pathfinding::FindPath(map, Center(0, 0), goal), std::vector<Vector2>{ goal });
}

TEST_F(PathfindingTests, PathsAreTheShortestAroundATrap)
{
    // Heading straight for the goal runs into the pocket, so a search that isn't really A* takes longer.
    TileMapObject const& map = MakeMap("0,0,0,0,0,0,0,0\n"
                                       "0,1,1,1,1,1,0,0\n"
                                       "0,0,0,0,0,1,0,0\n"
                                       "0,0,0,0,0,1,0,0\n"
                                       "0,1,0,1,1,1,0,0\n"
                                       "0,0,0,0,0,0,0,0\n");
    constexpr int WIDTH = 8;
    constexpr int CELLS = 48;
    for (int start = 0; start < CELLS; ++start)
    {
        for (int end = 0; end < CELLS; ++end)
        {
            Vector2Int const from{ start % WIDTH, start / WIDTH };
            Vector2Int const to{ end % WIDTH, end / WIDTH };
            if (from == to || !Pathfinding::IsWalkable(map, from) || !Pathfinding::IsWalkable(map, to))
            {
                continue;
            }
            SCOPED_TRACE(std::to_string(start) + " to " + std::to_string(end));
            Vector2 const              start_point = map.GetCellCenterWorld(from);
            Vector2 const              goal_point  = map.GetCellCenterWorld(to);
            std::vector<Vector2> const path        = Pathfinding::FindPath(map, start_point, goal_point);
            ExpectValidPath(map, start_point, goal_point, path);
            EXPECT_EQ(static_cast<int>(path.size()), ShortestSteps(map, from, to));
        }
    }
}
