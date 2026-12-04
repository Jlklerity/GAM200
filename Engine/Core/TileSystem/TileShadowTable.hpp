/**
 * @file  TileShadowTable.hpp
 * @author Jeremy Lim
 * @brief TileShadowTable: dictates which tile IDs of a tile map cast shadows.
 */
#pragma once
#include <cstdint>
#include <vector>

class TileMapShadowCaster2D;

class TileShadowTable
{
public:
    void SetCastsShadow(int id, bool casts);
    [[nodiscard]] bool IsTileIDShadowCast(int id) const noexcept;
    [[nodiscard]] bool IsEmpty() const noexcept;
    void Clear() noexcept;

private:
    friend class TileMapShadowCaster2D;
    TileShadowTable() = default;

    std::vector<std::uint8_t> m_castsShadow;
};
