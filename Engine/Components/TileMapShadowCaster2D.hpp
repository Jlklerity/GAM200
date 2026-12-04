/**
 * @file  TileMapShadowCaster2D.hpp
 * @author Jeremy Lim
 * @brief TileMapShadowCaster2D component: makes a tile map's tiles block light.
 */
#pragma once
#include "Core/TileSystem/TileShadowTable.hpp"

class TileMapObject;

class TileMapShadowCaster2D
{
public:
    bool castsShadows = false;

    [[nodiscard]] constexpr TileShadowTable& GetShadowTable() noexcept
    {
        return m_shadowTable;
    }

    [[nodiscard]] constexpr TileShadowTable const& GetShadowTable() const noexcept
    {
        return m_shadowTable;
    }

private:
    friend class TileMapObject;
    TileMapShadowCaster2D() = default;

    TileShadowTable m_shadowTable;
};
