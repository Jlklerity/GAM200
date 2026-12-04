/**
 * @file  Renderer2D.hpp
 * @author Jeremy Lim
 * @brief Sprite renderer: queues sprites by layer and draws them each frame.
 */
#pragma once
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Renderer/Material/Material.hpp"
#include "Core/Vector.hpp"
#include <vector>

class Transform2D;
class Camera2D;
class LightComponent;
class ShadowCaster2D;


namespace Renderer2D
{
    // Builds the sprite shader and batch buffers. Called by Application once the window exists.
    // Returns false if the shader can't be built; sprites are then not drawn.
    bool Init();
    // Frees the shader and batch buffers. Called by Application before the window closes.
    void Shutdown() noexcept;

    // The window size in pixels, used to place each camera's viewport. Called by Application.
    void SetWindowSize(int width, int height) noexcept;

    // helper function for template submit function before appending it to the layer/g_layer vectors
    void SubmitQuad(Transform2D const& transform, MaterialPtr const& material, SortingLayer layer, Vector2 const& uv_min,
                    Vector2 const& uv_max, Vector2 const& cell_size = Vector2{1.0f, 1.0f},
                    Vector4 const& color = Vector4{1.0f, 1.0f, 1.0f, 0.4f}, float thickness = 1.0f);

    // accepts eg. Sprite, TileMap, TextRenderer components.
    template <typename TRendererComponent>
    void Submit(Transform2D const& transform, TRendererComponent const& renderer)
    {
        if (!renderer.Visible)
            return;

        if constexpr (requires {
                          renderer.CellSize;
                          renderer.Color;
                          renderer.Thickness;
                      })
        {
            SubmitQuad(transform, renderer.SpriteMaterial, renderer.Layer, renderer.UvMin, renderer.UvMax, renderer.CellSize,
                       renderer.Color, renderer.Thickness);
        }
        else
        {
            SubmitQuad(transform, renderer.SpriteMaterial, renderer.Layer, renderer.UvMin, renderer.UvMax);
        }
    }

    struct ShadowEdge
    {
        Vector2 a;
        Vector2 b;
    };

    // Queues a light for this frame. Lights light every world sprite (not the UI layer). Only the
    // first 16 submitted lights are used. The queue is emptied by ClearScene.
    void SubmitLight(Transform2D const& transform, LightComponent const& light);

    // Queues a shadow caster for this frame. Its shape blocks every light with shadows on.
    // The queue is emptied by ClearScene.
    void SubmitShadowCaster(Transform2D const& transform, ShadowCaster2D const& caster);

    void SubmitShadowEdges(std::vector<ShadowEdge> const& edges);

    // The light every pixel gets even where no light reaches. (1, 1, 1) = no darkening.
    void SetAmbientLight(Vector3 const& ambient) noexcept;

    // Starts a new frame of sprites: empties the queue. for starting and ending scene
    void ClearScene() noexcept;

    void RenderScene(Camera2D const& camera);
    void RenderScreen();
}
