/**
 * @file  TileMapRenderer.hpp
 * @author Jeremy Lim
 * @brief TileMapRenderer component: how a TileMap looks and on which layer it is drawn.
 */
#pragma once
#include "Core/TileSystem/TileSet.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Renderer/Material/Material.hpp"
#include "Renderer/Texture/Texture.hpp"

// How a TileMap looks, like Unity's TilemapRenderer. It is plain data: it does not draw anything
// itself. The engine reads it each frame and sends the map's tiles to Renderer2D.
//
// A TileMap without a TileMapRenderer still works for gameplay (GetTile, WorldToCell, ...) but is
// not drawn, for example an invisible collision layer.
class TileMapRenderer
{
public:
    MaterialPtr  material = nullptr;
    TileSet      tileSet{1, 1};                 // how the image is cut into tiles
    SortingLayer layer   = SortingLayer::Floor; // drawn behind objects by default
    bool         visible = true;                // false hides the map without removing it
};
