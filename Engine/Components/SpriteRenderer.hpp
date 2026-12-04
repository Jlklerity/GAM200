/**
 * @file  SpriteRenderer.hpp
 * @author Jeremy Lim
 * @brief SpriteRenderer component: what an gameobject draws and on which layer.
 */
#pragma once
#include "Core/Vector.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Renderer/Texture/Texture.hpp"
#include "Renderer/Material/Material.hpp"
#include <functional>
#include <nlohmann/json_fwd.hpp>

// Loads a texture by file name when a sprite is read back from a file. Texture::Load by default;
// tests and the scene loader pass their own to share or skip textures.
using TextureLoader = std::function<TexturePtr(std::string const&)>;

// What an entity draws and on which layer. Where and how big comes from its Transform2D.
class SpriteRenderer
{
public:
    MaterialPtr  SpriteMaterial; 
    SortingLayer Layer   = SortingLayer::Objects;
    bool         Visible = true;

    // The part of the texture to show, in UVs from the bottom-left (0, 0) to the top-right (1, 1).
    // The default shows the whole texture; a tile from a tilesheet uses a smaller rectangle.
    Vector2 UvMin{0.0f, 0.0f};
    Vector2 UvMax{1.0f, 1.0f};

    // Writes { "texture": "player.png", "layer": "Objects", "visible": true, "uvMin": [0, 0],
    // "uvMax": [1, 1] }. The texture is saved as the file it was loaded from; "texture" is null
    // when there is none.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes, loading the texture with `load_texture`. Missing keys keep their
    // current value. If anything is malformed, adds messages starting with `path` to `errors`,
    // changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors,
                     TextureLoader const& load_texture = &Texture::Load);
};
