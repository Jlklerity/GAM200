/**
 * @file  TileMapCsv.cpp
 * @author Damian Lee & Teo Zijie
 * @brief Reads and writes the tile map CSV files the level editor saves.
 */
#include "DevTools/TileMapCsv.hpp"

#ifdef ENGINE_DEVTOOLS
#include <cstdlib>
#include <sstream>

bool TileMapCsv::Parse(std::string const& text, std::vector<int>& tiles, glm::ivec2& size)
{
    tiles.clear();
    size = glm::ivec2{ 0 };
    std::istringstream lines{ text };
    std::string line;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.find_first_not_of(" \t") == std::string::npos)
        {
            continue;
        }

        int columns = 0;
        std::istringstream cells{ line };
        std::string cell;
        while (std::getline(cells, cell, ','))
        {
            if (cell.find_first_not_of(" \t") == std::string::npos)
            {
                continue; // comma at the end of the row
            }
            tiles.push_back(std::atoi(cell.c_str()));
            ++columns;
        }
        if (size.y == 0)
        {
            size.x = columns;
        }
        else if (columns != size.x)
        {
            return false;
        }
        ++size.y;
    }
    return size.x > 0 && size.y > 0;
}

std::string TileMapCsv::Format(std::vector<int> const& tiles, glm::ivec2 size, bool use_crlf)
{
    std::string text;
    for (int row = 0; row < size.y; ++row)
    {
        for (int column = 0; column < size.x; ++column)
        {
            if (column > 0)
            {
                text += ',';
            }
            text += std::to_string(tiles[static_cast<std::size_t>(row * size.x + column)]);
        }
        text += use_crlf ? "\r\n" : "\n";
    }
    return text;
}

#endif // ENGINE_DEVTOOLS
