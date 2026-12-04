/**
 * @file  SceneSerializer.hpp
 * @brief Saves a scene's GameObjects to JSON and loads them back.
 */
#pragma once
#include "Serializer/JsonUtils.hpp"
#include "Components/SpriteRenderer.hpp"
#include <optional>

class Scene;

// Saves every GameObject in a scene and loads them back, so a reloaded scene has the same
// GameObjects with the same values, in the same order. Each component writes and reads its own part:
//
//     { "version": 2,
//       "gameobjects": [
//         { "transform": { "position": [2, 0], "rotation": 0, "scale": [0.5, 0.5], "radius": 0 },
//           "sprite":    { "texture": "spike.jpg", "layer": "Objects", "visible": true,
//                          "uvMin": [0, 0], "uvMax": [1, 1] },
//           "collider":  { "type": "Rectangle", "enabled": true, "velocity": [0, 0] } } ] }
//
// GameObjects that shared a texture when saved share one texture again after loading.
// Tile maps, text and cameras are not saved.
//
// The file may also hold a "game" section for state the game keeps outside its GameObjects, such as
// which GameObject is the player. The engine does not read it; see Game/GameSave.hpp.
namespace SceneSerializer
{
    // Raise this when the format changes, so an older file is rejected with a clear error.
    // Version 1 called the list "entities".
    inline constexpr int Version = 2;

    // Every GameObject in the scene, in the format above.
    [[nodiscard]] nlohmann::json Save(Scene const& scene);
    // Writes Save(scene) to `path`. Returns false and adds a message if the file can't be written.
    bool SaveToFile(Scene const& scene, std::string const& path, ErrorList& errors);

    // Writes any JSON to `path`, indented. Returns false and adds a message if it can't be written.
    bool WriteFile(nlohmann::json const& json, std::string const& path, ErrorList& errors);
    // Reads and parses `path`. If it can't be opened or isn't valid JSON, adds a message (with the
    // line and column of a syntax error) to `errors` and returns nothing.
    [[nodiscard]] std::optional<nlohmann::json> ReadFile(std::string const& path, ErrorList& errors);

    // Adds every GameObject in `json` to the scene, after the ones already there (call
    // Scene::DestroyAllGameObjects first to replace them). A malformed GameObject is skipped, and the
    // reason, naming the GameObject and field, is added to `errors` and logged; the others are still
    // added. Returns false if anything was skipped.
    bool Load(Scene& scene, nlohmann::json const& json, ErrorList& errors,
                     TextureLoader const& load_texture = &Texture::Load);
    // Reads `path` and loads it as above. A missing file or invalid JSON (with its line and
    // column) is reported the same way.
    bool LoadFromFile(Scene& scene, std::string const& path, ErrorList& errors,
                             TextureLoader const& load_texture = &Texture::Load);
};
