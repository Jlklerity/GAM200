/**
 * @file  SortingLayer.hpp
 * @author Jeremy Lim
 * @brief SortingLayer: the draw order shared by sprites and tile maps.
 */
#pragma once
#include <cstdint>

// Draw order, back to front. Sprites on the same layer draw in the order they are submitted.
enum class SortingLayer : std::uint8_t
{
    Floor, // drawn first, furthest back
    FloorDecals,
    Objects,
    Overhead,
    UI,    // drawn last, always on top
    Count  // number of layers, not a real layer
};
