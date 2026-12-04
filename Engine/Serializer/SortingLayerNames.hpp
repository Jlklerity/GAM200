#pragma once
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include <array>
#include <string_view>
#include <utility>

// Each sorting layer's name in JSON files.
inline constexpr std::array<std::pair<SortingLayer, std::string_view>, 5> SORTING_LAYER_NAMES{ {
    { SortingLayer::Floor, "Floor" },
    { SortingLayer::FloorDecals, "FloorDecals" },
    { SortingLayer::Objects, "Objects" },
    { SortingLayer::Overhead, "Overhead" },
    { SortingLayer::UI, "UI" },
} };
