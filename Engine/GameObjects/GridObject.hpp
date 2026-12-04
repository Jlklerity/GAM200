/**
 * @file  GridObject.hpp
 * @author Jeremy Lim
 * @brief GridObject: the parent that tilemap layers sit under, Able to change cellsize only.
 */
#pragma once
#include "Components/Transform.hpp"
#include "Components/GridComponent.hpp"
#include "Components/GridRenderer.hpp"
#include "Components/Camera2D.hpp"
#include "Logging/Logger.hpp"
#include "Core/Vector.hpp"

class GridObject;
using GridObjectPtr = std::shared_ptr<GridObject>;


class GridObject
{
public:

    GridObject() noexcept
        : transformcomponent(),
          gridcomponent(),
          gridrenderer()
    {
        // You can set default layout properties here if needed
        gridcomponent.SetCellSize(Vector2{1.0f, 1.0f});
        gridrenderer.visible   = true;
    }

    [[nodiscard]] Vector2Int WorldToCell(Vector2 world) const noexcept
    {
        glm::vec4 const local = glm::inverse(transformcomponent.GetModelMatrix()) * Vector4{world.x, world.y, 0.0f, 1.0f};
        return gridcomponent.LocalToCell(Vector2{local.x, local.y});
    }

    [[nodiscard]] Vector2 CellToWorld(Vector2Int cell) const noexcept 
    {
        return LocalToWorld(gridcomponent.CellToLocal(cell));
    }

    [[nodiscard]] Vector2 GetCellCenterWorld(Vector2Int cell) const noexcept
    {
        return LocalToWorld(gridcomponent.GetCellCenterLocal(cell));
    }
    [[nodiscard]] Vector2 LocalToWorld(Vector2 local) const noexcept
    {
        glm::vec4 const world = transformcomponent.GetModelMatrix() * Vector4{local.x, local.y, 0.0f, 1.0f};
        return Vector2{world.x, world.y};
    }

    void Submit(Camera2D const& camera) const;

    Transform2D   transformcomponent;
    GridComponent gridcomponent;
    GridRenderer  gridrenderer;
};