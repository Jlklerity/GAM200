#pragma once
#include "Enemy.hpp"
#include "Engine.hpp"
#include "Serializer/SceneSerializer.hpp"
#include <vector>

// Saves the whole game: the scene's gameobjects (SceneSerializer) plus the state GameScene keeps
// outside them, so loading gives back the same player and enemies, not just the same sprites.
// gameobjects are referred to by their position in the scene's gameobject list:
//
//     { "version": 2, "gameobjects": [ ... ],
//       "game": { "player": 0, "difficulty": "Hard",
//                 "enemies": [ { "gameobject": 1, "enemy": { "stats": {...}, "state": "Idle", ... } } ] } }
//
// Enemy stats are saved without the difficulty applied, so the game applies "difficulty" after loading.
namespace GameSave
{
    // The game in the format above. `player` may be null.
    [[nodiscard]] nlohmann::json Save(Scene const& scene, GameObject const* player, std::vector<Enemy> const& enemies,
                                      Difficulty difficulty);

    // Replaces the scene's gameobjects, `player`, `enemies` and `difficulty` with the ones in `json`; a
    // save without "difficulty" keeps the current one. Everything is checked first: if anything is
    // malformed, the reasons are added to `errors`, nothing changes and it returns false.
    bool Load(Scene& scene, nlohmann::json const& json, GameObject*& player, std::vector<Enemy>& enemies,
              Difficulty& difficulty, ErrorList& errors, TextureLoader const& load_texture = &Texture::Load);
}
