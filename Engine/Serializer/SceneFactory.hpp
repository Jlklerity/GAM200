/**
 * @file  SceneFactory.hpp
 * @brief Creates a scene's GameObjects and tile maps from prefab and scene files.
 */
#pragma once
#include "Serializer/JsonUtils.hpp"
#include "Components/SpriteRenderer.hpp"
#include <functional>
#include <string>
#include <unordered_map>

class GameObject;
class Scene;

// Builds a level from data, so nothing about it is written in C++.
//
// A prefab in data/prefabs/ lists one kind of object's components and their values:
//
//     { "components": { "transform": { "scale": [0.2, 0.2] },
//                       "sprite":    { "texture": "spike.jpg", "layer": "Objects" },
//                       "enemy":     { "stats": { "speed": 2 } } } }
//
// A scene file in data/scenes/ places copies of prefabs. Any value an instance gives replaces the
// prefab's value for that copy only, so two instances of one prefab can differ:
//
//     { "tilemaps":    [ { "prefab": "tilemap_enemy_test", "transform": { "position": [-0.5, -0.5] } } ],
//       "gameobjects": [ { "prefab": "enemy_normal", "transform": { "position": [1, 2] } },
//                        { "prefab": "enemy_normal", "enemy": { "stats": { "speed": 4 } } } ] }
//
// The transform, sprite and collider sections are read by those components' own Deserialize, in
// the same format as a save file. A tile map prefab has one "tilemap" section:
//
//     { "csv": "level.csv", "texture": "tiles.png", "tileSizeInPixels": 32, "cellSize": 0.5,
//       "tileTypes": [ { "id": 1402, "type": "Collision", "name": "walls" } ],
//       "castsShadows": true, "shadowTiles": [ 1402 ] }
//
// "castsShadows" turns shadows on for the whole map, and "shadowTiles" lists the tile IDs that block
// light. A GameObject's own "castsShadows" (true or false) does the same for that object.
//
// Lights are prefabs too, with a "light" section in the format of LightSerialization
// (Serializer/LightSerialization.hpp) and an optional "transform":
//
//     { "components": { "light": { "type": "Spotlight", "height": 10, "radius": 3, "direction": [0, 1] } } }
//
// and are placed in the scene file's "lights" list:
//
//     "lights": [ { "prefab": "light_spotlight", "transform": { "position": [0, 0] } },
//                 { "prefab": "light_spotlight", "light": { "radius": 5 } } ]
//
// An instance that changes a light's type must remove values the new type doesn't use by setting
// them to null, for example { "light": { "type": "Point", "direction": null } }.
//
// The scene file's "ambientLight" is how bright lit sprites are where no light reaches them, as red,
// green and blue from 0 (black) to 1 (unlit):
//
//     "ambientLight": [0.2, 0.2, 0.2]
//
// The game adds its own components with RegisterComponent, which is how the engine can create
// objects with parts it knows nothing about.
class SceneFactory
{
public:
    // A component the game adds to GameObjects.
    struct Component
    {
        // Says whether `values` are valid, adding messages starting with `path` to `errors` if not.
        // Called before anything is created, so a bad instance leaves nothing behind.
        std::function<bool(nlohmann::json const& values, std::string const& path, ErrorList& errors)> validate;
        // Adds the component to a GameObject that is already complete and in the scene.
        std::function<void(GameObject& gameobject, nlohmann::json const& values)> create;
    };

    // Each image is loaded once with `load_texture`, so instances share their textures.
    explicit SceneFactory(TextureLoader load_texture = &Texture::Load);

    // A prefab or instance section called `name` now creates `component`.
    void RegisterComponent(std::string name, Component component);
    // Uses `prefab` for the name `name` instead of reading data/prefabs/<name>.json.
    void AddPrefab(std::string name, nlohmann::json prefab);

    // Reads data/scenes/<fileName> and builds it as below. A missing file or invalid JSON (with its
    // line and column) is reported the same way.
    bool LoadScene(Scene& scene, std::string const& file_name, ErrorList& errors);
    // Adds everything `json` places to the scene. A malformed instance is skipped, and the reason,
    // naming the instance and field, is added to `errors` and logged; the others are still added.
    // Returns false if anything was skipped.
    bool BuildScene(Scene& scene, nlohmann::json const& json, ErrorList& errors);

private:
    bool SpawnGameObject(Scene& scene, nlohmann::json const& instance, std::string const& path, ErrorList& errors);
    bool SpawnTileMap(Scene& scene, nlohmann::json const& instance, std::string const& path, ErrorList& errors);
    bool SpawnLight(Scene& scene, nlohmann::json const& instance, std::string const& path, ErrorList& errors);
    // The components of the instance's prefab with the instance's own values on top. Null if the
    // prefab is missing or malformed.
    [[nodiscard]] nlohmann::json MergeWithPrefab(nlohmann::json const& instance, std::string const& path,
                                                 ErrorList& errors);
    // The prefab called `name`, read from its file the first time. Null if it can't be used.
    [[nodiscard]] nlohmann::json const* FindPrefab(std::string const& name, ErrorList& errors);
    [[nodiscard]] TexturePtr LoadTexture(std::string const& name);

    TextureLoader                                   m_loadTexture;
    std::unordered_map<std::string, Component>      m_components;
    std::unordered_map<std::string, nlohmann::json> m_prefabs;
    std::unordered_map<std::string, TexturePtr>     m_textures;
};
