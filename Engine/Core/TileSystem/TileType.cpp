#include "Core/TileSystem/TileType.hpp"

void TileTypeTable::SetTileType(int id, TileType type)
{
    if (id < 0)
    {
        return;
    }

    // Make room up to this ID if needed; the new entries in between start as Floor.
    std::size_t const index = static_cast<std::size_t>(id);
    if (index >= m_types.size())
    {
        m_types.resize(index + 1, TileType::Floor);
    }
    m_types[index] = type;
}

TileType TileTypeTable::GetTileType(int id) const noexcept
{
    if (id < 0)
    {
        return TileType::Empty;
    }

    std::size_t const index = static_cast<std::size_t>(id);
    if (index >= m_types.size())
    {
        return TileType::Floor; // never set
    }

    return m_types[index];
}
