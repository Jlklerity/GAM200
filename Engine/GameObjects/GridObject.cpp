#include "GameObjects/GridObject.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"

void GridObject::Submit(Camera2D const& cam) const
{
    if (!gridrenderer.visible)
    {
        return;
    }

    Transform2D grid_quad;
    grid_quad.SetPosition(cam.GetTransform().GetPosition());
    grid_quad.SetScale(Vector2{200.0f, 200.0f});

    struct GridState
    {
        MaterialPtr  SpriteMaterial;
        SortingLayer Layer;
        bool         Visible;
        Vector2      UvMin;
        Vector2      UvMax;
        Vector2      CellSize;
        Vector4      Color;
        float        Thickness;
    };

    GridState const state{.SpriteMaterial = gridrenderer.material,
                          .Layer    = gridrenderer.layer,
                          .Visible  = gridrenderer.visible,
                          .UvMin    = Vector2{-1000.0f, -1000.0f},  
                          .UvMax    = Vector2{-1000.0f, -1000.0f},
                           .CellSize = gridcomponent.GetCellSize(),
                          .Color     = gridrenderer.color,
                          .Thickness = gridrenderer.GetThickness()
    };

    Renderer2D::Submit(grid_quad, state);
}