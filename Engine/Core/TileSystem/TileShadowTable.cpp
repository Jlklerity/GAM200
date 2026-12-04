/**
 * @file  TileShadowTable.cpp
 * @author Jeremy Lim
 * @brief TileShadowTable: which tile IDs of a tile map cast shadows.
 */
#include "Core/TileSystem/TileShadowTable.hpp"

void TileShadowTable::SetCastsShadow(int id, bool casts)
{
    if (id < 0)
    {
        return;
    }

    std::size_t const index = static_cast<std::size_t>(id);
    if (index >= m_castsShadow.size())
    {
        m_castsShadow.resize(index + 1, 0);
    }
    m_castsShadow[index] = casts ? 1 : 0;
}

bool TileShadowTable::IsTileIDShadowCast(int id) const noexcept
{
    if (id < 0)
    {
        return false;
    }
    if (IsEmpty())
    {
        return true;
    }

    std::size_t const index = static_cast<std::size_t>(id);
    if (index >= m_castsShadow.size())
    {
        return false;
    }

    return m_castsShadow[index] != 0;
}

bool TileShadowTable::IsEmpty() const noexcept
{
    return m_castsShadow.empty();
}

void TileShadowTable::Clear() noexcept
{
    m_castsShadow.clear();
}
