/**
 * @file  GridRenderer.hpp
 * @author Jeremy Lim
 * @brief GridRenderer component: how the infinite grid looks and on which layer it is drawn.
 */
#pragma once

#include "Core/Vector.hpp"
#include "Renderer/Material/Material.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"

class GridRenderer
{
public:
    MaterialPtr  material = nullptr;
    SortingLayer layer    = SortingLayer::Floor;
    bool         visible  = true;
     
    Vector4 color{1.0f, 1.0f, 1.0f, 0.15f};

    [[nodiscard]] constexpr float GetThickness() const noexcept 
    {
        return m_thickness;
    }

    void SetThickness(float thickness) noexcept
    {
        if (thickness > 0.0f && thickness <= 1.0f)
            m_thickness = thickness;
    }

private:
    float m_thickness = 0.01f;
};  