#pragma once
#include "Enemy.hpp"
#include "EnemyPlacement.hpp"
#include "Item.hpp"
#include "Engine.hpp"
#include "GameSettings.hpp"
#include <vector>
#include "Audio/AudioSystem.hpp"

class GameScene : public Scene
{
public:
    void Init() override;
    void Update(float dt) override;

private:
    // The file in data/settings/ that holds m_settings. Its name has to be known before anything is read.
    static constexpr char const* SETTINGS_FILE = "game_settings.json";
    // The file in data/scenes/ that places the level's player, tile map and enemies.
    static constexpr char const* SceneFile = "game_scene.json";

    static constexpr char const* GridFile = "grid.json";

    static constexpr char const* EasyFile = "data/difficulty/easy.json";

    static constexpr char const* HardFile = "data/difficulty/hard.json";

    void SaveGame();
    void LoadGame();
    void UpdateEnemyVisibility();
    // Reads `tier`'s difficulty file and applies it to every enemy, their visibility and the difficulty
    // text. If the file can't be read, logs why, changes nothing and returns false.
    bool SetDifficulty(Difficulty tier);

    GameSettings m_settings; // the save file, text, camera, noise and keys

    GameObject*        m_player          = nullptr;
    Camera2D*          m_mainCamera      = nullptr;
    TextObject*        m_text            = nullptr;
    TextObject*        m_text2           = nullptr;
    TextObject*        m_text3           = nullptr;
    GameObject*        m_playerspriteHUD = nullptr;
    TileMapObject*     m_level           = nullptr;
    LightObject*       m_torch           = nullptr;
    std::vector<Enemy> m_enemies;
    std::vector<Item>  m_items;
    std::vector<PendingGuard> m_guards;
    TextObject*        m_secondtext      = nullptr;
    float              m_noiseRange      = 3.0f; // m_settings.NoiseRange
    Difficulty         m_tier            = Difficulty::Easy;

    std::size_t        gameobject_count{};

    int   m_fpsFrames = 0;
    float m_fpsTimer  = 0.0f;

};