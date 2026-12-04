/**
 * @file  TileMapData.hpp
 * @author Jeremy Lim
 * @brief Grid of tile IDs with its width and height.
 */
#pragma once
#include <vector>

struct TileMapData
{
    std::vector<int> cells;
    int              width  = 0;
    int              height = 0;
};
