/**
 * @file  GridComponent.hpp
 * @author Jeremy Lim
 * @brief GridComponent: cell size, gap and layout, and the maths between local positions and cells.
 */
#pragma once
#include "Core/Vector.hpp"

#include <cmath>

enum class GridLayoutType
{
    Rectangular = 0,
    Isometric,
    Hexagonal
};

class GridComponent
{
public:
    [[nodiscard]] Vector2 GetCellSize() const noexcept 
    {
        return m_cellSize; 
    }

    void SetCellSize(Vector2 size) noexcept
    {
        if (IsValid(size, m_cellGap))
            m_cellSize = size;
    }

    [[nodiscard]] Vector2 GetCellGap() const noexcept 
    {
        return m_cellGap;
    }

    void SetCellGap(Vector2 gap) noexcept
    {
        if (IsValid(m_cellSize, gap))
            m_cellGap = gap;
    }

    [[nodiscard]] GridLayoutType GetCellLayout() const noexcept 
    {
        return m_cellLayout; 
    }

    [[nodiscard]] Vector2Int LocalToCell(Vector2 local) const noexcept
    {
        Vector2 const stride = GetStride();
        int const     column = static_cast<int>(std::floor(local.x / stride.x));
        int const     row    = static_cast<int>(std::floor(local.y / stride.y));
        return Vector2Int{column, row};
    }

    [[nodiscard]] Vector2 CellToLocal(Vector2Int cell) const noexcept
    {
        Vector2 const stride = GetStride();
        return Vector2{static_cast<float>(cell.x) * stride.x, static_cast<float>(cell.y) * stride.y};
    }

    [[nodiscard]] Vector2 GetCellCenterLocal(Vector2Int cell) const noexcept
    {
        Vector2 const corner = CellToLocal(cell);
        return Vector2{corner.x + 0.5f * m_cellSize.x, corner.y + 0.5f * m_cellSize.y};
    }

private:
 
    friend class GridObject;

    [[nodiscard]] static bool IsValid(Vector2 size, Vector2 gap) noexcept
    {
        return size.x > 0.0f && size.y > 0.0f && size.x + gap.x > 0.0f && size.y + gap.y > 0.0f;
    }

    [[nodiscard]] Vector2 GetStride() const noexcept
    {
        return Vector2{m_cellSize.x + m_cellGap.x, m_cellSize.y + m_cellGap.y};
    }

    Vector2        m_cellSize{1.0f, 1.0f};
    Vector2        m_cellGap{0.0f, 0.0f};
    GridLayoutType m_cellLayout = GridLayoutType::Rectangular;
};