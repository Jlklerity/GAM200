/**
 * @file  TileMapObject.hpp
 * @author Jeremy Lim
 * @brief TileMapObject: a tile map in the scene, with an optional TileMapRenderer that draws it.
 */
#pragma once
#include "Core/TileSystem/TileMap.hpp"
#include "GameObjects/GridObject.hpp"
#include "Components/TileMapRenderer.hpp"
#include "Components/TileMapShadowCaster2D.hpp"
#include "Components/Transform.hpp"
#include "Renderer/Material/Material.hpp"
#include "Core/Vector.hpp"
#include <filesystem>
#include <string>


class TileMapObject
{
public:

    TileMapObject(TileMap map, MaterialPtr material, int tile_size_in_pixels, SortingLayer layer = SortingLayer::Floor);

    TileMapObject(GridObjectPtr grid, TileMap map, MaterialPtr material, int tile_size_in_pixels,
                  SortingLayer layer);

    TileMapObject(TileMapObject const&) = delete;
    TileMapObject& operator=(TileMapObject const&) = delete;

    // The map itself: cells, tile types, visibility and lookups.
    [[nodiscard]] TileMap&       Map() noexcept;
    [[nodiscard]] TileMap const& Map() const noexcept;

    [[nodiscard]] GridObject&       Grid() noexcept;
    [[nodiscard]] GridObject const& Grid() const noexcept;

    [[nodiscard]] Transform2D&       Transform() noexcept;
    [[nodiscard]] Transform2D const& Transform() const noexcept;

    [[nodiscard]] Matrix4x4 GetWorldMatrix() const noexcept;

    [[nodiscard]] Vector2Int WorldToCell(Vector2 world) const noexcept;

    [[nodiscard]] Vector2 CellToWorld(Vector2Int cell) const noexcept;

    [[nodiscard]] Vector2 GetCellCenterWorld(Vector2Int cell) const noexcept;

    [[nodiscard]] TileMapShadowCaster2D&       GetShadowCaster() noexcept;
    [[nodiscard]] TileMapShadowCaster2D const& GetShadowCaster() const noexcept;

    void Submit() const;

private:
    friend class Scene; // Scene starts watching the CSV a map was loaded from, and checks it
     
    static constexpr float K_TEXEL_INSET = 0.1f;
     // Remembers the CSV this map was loaded from, so it can be reloaded when the file is saved.
    // Does nothing in release and web builds, which have no project folder to watch.
    void WatchFile(std::string const& csv_file_name);
    // Reloads the tiles if the watched CSV was saved since the last check. If the new file can't be
    // read (for example while it is still being saved), the reason is logged and the old tiles stay.
    void                           ReloadIfFileChanged();

    GridObjectPtr               m_grid;
    Transform2D                 m_transform;
    TileMap                     m_map;
    TileMapRenderer             m_tilemaprenderer;
    TileMapShadowCaster2D       m_shadowCaster;

    std::string                     m_watchedPath;     // CSV to reload from; empty = not watched
    std::filesystem::file_time_type m_lastWriteTime{}; // when that file was last saved, as last seen
};
