#include "GameScene.hpp"
#include "GameSave.hpp"
#include "Logging/Logger.hpp"
#include "Serializer/SceneFactory.hpp"
#include <glm/geometric.hpp>
#include "Physics/BinaryMap.hpp"
#include <cmath>
#include <string>
#include "Logging/ScopedTimer.hpp"

// For testing
/*
namespace
{
    EnemyStats StatsFor(EnemyType type)
    {
        switch (type)
        {
            case EnemyType::Aggressive:
                return {.type                = EnemyType::Aggressive,
                        .speed               = 3.0f,
                        .lostTime            = 5.0f,
                        .repathInterval      = 0.1f,
                        .alertThreshold      = 0.3f,
                        .suspiciousThreshold = 0.1f};

            case EnemyType::Avoidant:
                return {.type                = EnemyType::Avoidant,
                        .speed               = 4.0f,
                        .lostTime            = 1.5f,
                        .alertThreshold      = 0.4f,
                        .suspiciousThreshold = 0.2f};

            default: // Normal
                return {.type                = EnemyType::Normal,
                        .speed               = 2.0f,
                        .lostTime            = 2.0f,
                        .alertThreshold      = 0.6f,
                        .suspiciousThreshold = 0.25f};
        }
    }

    Vector2 ScaleFor(EnemyType type) 
    { 
        switch (type)
        {
            case EnemyType::Aggressive: return Vector2{0.5f};
            case EnemyType::Avoidant: return Vector2{0.15f};
            default:                  return Vector2{0.2f};

        }
    }
}
*/

void GameScene::UpdateEnemyVisibility() 
{ 
    for (Enemy& enemy : m_enemies)
    {
        //enemy.GetGameObject().GetSpriteRenderer().Visible = enemy.IsActiveOn(m_tier);
        const bool active = enemy.IsActiveOn(m_tier);
        GameObject& gameobject = enemy.GetGameObject();

        gameobject.GetSpriteRenderer().Visible = active;
        gameobject.GetShadowCaster().castsShadows = active;

        if (!active)
        {
            enemy.ResetToHome();
        }
    }
}

void GameScene::Init()
{
    PROFILE_SCOPE("GameScene::Init");
    // DevTools hot reload runs Init again on this scene, so drop the old enemies and player.
    m_enemies.clear();
    m_player = nullptr;
    m_items.clear();
    m_guards.clear();
    // Init loads the Easy settings and labels the text "Easy", so a reload starts on Easy too.
    m_tier = Difficulty::Easy;

    ErrorList errors;
    if (!m_settings.Load(SETTINGS_FILE, errors))
    {
        for (std::string const& error : errors)
        {
            LOG_ERROR(LogCategory::General, "GameScene::Init: " + error);
        }
    }
    errors.clear();
    m_noiseRange = m_settings.NoiseRange;

    FontPtr const font = m_settings.Font.empty() ? nullptr : Font::Load(m_settings.Font);
    if (!font)
    {
        LOG_ERROR(LogCategory::General, "GameScene::Init: no font, the scene will have no text.");
    }

    Vector2 const difficulty_text_position{-1.55f, 0.80f};

    // The level's player, tile map and enemies come from the scene file.
    SceneFactory factory;
    factory.RegisterComponent(
        "player",
        {.validate = [](nlohmann::json const& values, std::string const& path, ErrorList& component_errors)
         { return JsonUtils::CheckKeys(values, {}, path, component_errors); },
         .create = [this](GameObject& gameobject, nlohmann::json const&) { m_player = &gameobject; }});
    factory.RegisterComponent(
        "enemy",
        {.validate =
             [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
         {
             GameObject stand_in{nullptr, Vector2{0.0f}};
             Enemy      check{stand_in};
             return check.Deserialize(values, path, errors);
         },
         .create =
             [this](GameObject& gameobject, nlohmann::json const& values)
         {
             ErrorList errors; // already checked, so it should not fail
             m_enemies.emplace_back(gameobject).Deserialize(values, "enemy", errors);
         }});

    factory.RegisterComponent(
        "item", 
        {.validate = [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
         { GameObject stand_in{nullptr, Vector2{0.0f}};
                 Item check{stand_in};
                                            return check.Deserialize(values, path, errors);
                                        },
                                        .create =
                                            [this](GameObject& gameobject, nlohmann::json const& values)
                                        {
                                            ErrorList errors; // already checked, so it should not fail
                                            m_items.emplace_back(gameobject).Deserialize(values, "item", errors);
                                        }});
    factory.RegisterComponent(
        "guard",
        {.validate = [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
         { 
            std::string objective;
            Vector2     offset{0.0f};
            bool ok = JsonUtils::CheckKeys(values, {"objective", "offset"}, path, errors);
                 ok = JsonUtils::ReadString(values, "objective", objective, path, errors) && ok;
                 ok = JsonUtils::ReadVector2(values, "offset", offset, path, errors) && ok;
            return ok;
         },
         .create =
             [this](GameObject& gameobject, nlohmann::json const& values)
         {
             ErrorList errors; // already checked, so it should not fail

             PendingGuard guard;
             guard.gameobject = &gameobject;
             guard.haveOffset = values.contains("offset");
             JsonUtils::ReadString(values, "objective", guard.objective, "guard", errors);
             JsonUtils::ReadVector2(values, "offset", guard.offset, "guard", errors);
             m_guards.push_back(guard);

         }});

    factory.LoadScene(*this, SceneFile, errors); // logs anything it had to skip
    m_level = GetTileMaps().empty() ? nullptr : &GetTileMap(0);
    B_Map   = m_level;

    if (m_level != nullptr)
    {
        EnemyPlacer::ResolveGuard(*m_level, m_items, m_enemies, m_guards);
    }

    if (font)
    {
        GameSettings::Text const& fps_text   = m_settings.FpsText;
        GameSettings::Text const& count_text = m_settings.GameObjectCountText;
        m_text  = &CreateText(font, fps_text.Label, fps_text.Position, fps_text.Size, fps_text.Layer);
        m_text2 = &CreateText(font, count_text.Label, count_text.Position, count_text.Size, count_text.Layer);
    }
    m_text3    = &CreateText(font, "Difficulty: Easy", difficulty_text_position, 0.03f, SortingLayer::UI);
    m_mainCamera = &CreateCamera();

    // 200 enemies Test
    /*
    constexpr int   EnemyColumns = 20;
    constexpr int   EnemyRows    = 10;
    constexpr float EnemySpacing = 0.3f; // world units between neighbours
    

    m_enemies.reserve(EnemyColumns * EnemyRows);
    for (int row = 0; row < EnemyRows; ++row)
    {
        for (int column = 0; column < EnemyColumns; ++column)
        {
            Vector2 const position{(static_cast<float>(column) - (EnemyColumns - 1) * 0.5f) * EnemySpacing,
                                   (static_cast<float>(row) - (EnemyRows - 1) * 0.5f) * EnemySpacing};

            switch ((row * EnemyColumns + column) % 3)
            {
                case 0: // Normal
                    m_enemies.emplace_back(CreateGameObject(enemy_mat, position, Vector2{0.2f}));
                    break;
                case 1: // Aggressive
                    m_enemies.emplace_back(CreateGameObject(enemy_mat, position, Vector2{0.25f}),
                                           EnemyStats{.speed = 0.25f});
                    break;
                default: // Avoidant
                    m_enemies.emplace_back(CreateGameObject(enemy_mat, position, Vector2{0.15f}),
                                           EnemyStats{.type = EnemyType::Avoidant, .speed{2.0f}});
                    break;
            }
        }
    }
    */

    /*
    // Normal Enemy
    GameObject& normalEnemy = CreateGameObject(enemy_mat, Vector2{2.0f, 1.0f}, Vector2{0.5f});
    m_enemies.emplace_back(normalEnemy);

    // Aggressive Enemy
    GameObject& aggressiveEnemy = CreateGameObject(enemy_mat, Vector2{5.0f, 10.0f}, Vector2{0.67f});
    m_enemies.emplace_back(aggressiveEnemy, EnemyStats{.speed = 1.0f});

    // Avoidant Enemy
    GameObject& avoidantEnemy = CreateGameObject(enemy_mat, Vector2{12.0f, 14.0f}, Vector2{0.21f});
    m_enemies.emplace_back(avoidantEnemy, EnemyStats{.type = EnemyType::Avoidant, .speed{4.0f}, .detectRange{2.0f}});
    */

    /*
    const std::vector<SpawnInfo> spawns = {
                                            {EnemyType::Normal,     {2.0f, 1.0f}},
                                            {EnemyType::Aggressive, {5.0f, 10.0f}},
                                            {EnemyType::Avoidant,   {12.0f, 14.0f}},
                                            {EnemyType::Normal,     {-0.4f, -0.4f}},
                                           };

    for (const SpawnInfo& s : EnemyPlacer::EnemySpawner(level1.Map(), spawns))
    {
        m_enemies.emplace_back(CreateGameObject(enemy_mat, s.positionn, ScaleFor(s.type)), StatsFor(s.type));
    }
    */


    m_mainCamera->SetZoom(m_settings.CameraZoom);
    LOG_INFO(LogCategory::General, "GameScene::Init: " + std::to_string(GetGameObjects().size()) + " GameObjects, " +
             std::to_string(m_enemies.size()) + " enemies");

    // The torch is the scene file's first light: all its settings come from there.
    m_torch = GetLights().empty() ? nullptr : &GetLight(0);
    if (m_torch == nullptr)
    {
        LOG_WARNING(LogCategory::General, "GameScene::Init: the scene file has no light, so there is no torch.");
    }

    // Uses the player's (shiny) material, so it needs the player from the scene file.
    if (m_player != nullptr && m_player->GetSpriteRenderer().SpriteMaterial)
    {
        Vector2 const player_position = m_player->GetTransform().GetPosition();
        GameObject&   shadow_test_box = CreateGameObject(m_player->GetSpriteRenderer().SpriteMaterial,
                                                         player_position + Vector2{1.0f, 0.0f}, Vector2{0.3f});
        shadow_test_box.GetShadowCaster().castsShadows = true; // empty shapePath = the sprite's rectangle
    }

    if (!SetDifficulty(m_tier))
    {
        UpdateEnemyVisibility(); // the enemies keep their scene-file stats, but still only show on their tiers
    }
}

void GameScene::Update(float dt)
{
    PROFILE_SCOPE_ACCUM("GameScene::Update");
    GameSettings::Keys const& key_bindings = m_settings.KeyBindings;
    // A key that isn't in the settings file does nothing.
    auto const is_down    = [](std::optional<Key> key) { return key && InputManager::Instance().IsKeyDown(*key); };
    auto const is_pressed = [](std::optional<Key> key) { return key && InputManager::Instance().IsKeyPressed(*key); };

    if (is_pressed(key_bindings.ToggleConsoleLogging))
    {
        bool const enabled = !Logger::GetConsoleLogging();

        if (enabled)
        {
            Logger::SetConsoleLogging(true);
            LOG_INFO(LogCategory::General, "Console logging now enabled.");
        }
        else
        {
            LOG_INFO(LogCategory::General, "Console logging now disabled.");
            Logger::SetConsoleLogging(false);
        }
    }



    ++m_fpsFrames;
    m_fpsTimer += dt;
    if (m_fpsTimer >= m_settings.FpsRefreshInterval)
    {
        long const fps = std::lround(static_cast<float>(m_fpsFrames) / m_fpsTimer);
        if (m_text != nullptr)
        {
            m_text->EditText(m_settings.FpsText.Label + std::to_string(fps));
        }
        m_fpsFrames = 0;
        m_fpsTimer  = 0.0f;
        PROFILE_FLUSH();
    }

    if (is_pressed(key_bindings.Save))
    {
        SaveGame();
    }
    if (is_pressed(key_bindings.Load))
    {
        LoadGame(); // replaces m_player and m_enemies, so do it before anything below uses them
    }

    float const move_speed = m_settings.CameraMoveSpeed;
    // Moves the camera and points the torch the same way.
    auto const move = [&](Vector2 direction)
    {
        m_mainCamera->GetTransform().Translate(direction * move_speed * dt);
        if (m_torch != nullptr)
        {
            // Only a spotlight is turned, and it keeps its radius.
            LightComponent& light = m_torch->GetLight();
            if (Light::SpotLightData const* spot = light.GetSpotData())
            {
                light.SetAsSpotLight(direction, spot->radius);
            }
        }
    };
    if (is_down(key_bindings.MoveUp))
    {
        move(Vector2{0.0f, 1.0f});
    }
    if (is_down(key_bindings.MoveLeft))
    {
        move(Vector2{-1.0f, 0.0f});
    }
    if (is_down(key_bindings.MoveDown))
    {
        move(Vector2{0.0f, -1.0f});
    }
    if (is_down(key_bindings.MoveRight))
    {
        move(Vector2{1.0f, 0.0f});
    }
    if (m_player != nullptr) // a loaded save may have no player
    {
        m_player->GetSpriteRenderer().Visible = !is_down(key_bindings.HidePlayer);
    }

    if (is_down(key_bindings.Quit))
    {
        m_running = false;
    }
    if (is_down(key_bindings.ZoomIn))
    {
        m_mainCamera->SetZoom(m_mainCamera->GetZoom() + m_settings.CameraZoomStep);
    }
    if (is_down(key_bindings.ZoomOut))
    {
        m_mainCamera->SetZoom(m_mainCamera->GetZoom() - m_settings.CameraZoomStep);
    }

    if (is_pressed(key_bindings.NoiseRangeUp))
    {
        m_noiseRange += m_settings.NoiseRangeStep;
    }
    if (is_pressed(key_bindings.NoiseRangeDown))
    {
        m_noiseRange -= m_settings.NoiseRangeStep;
    }
    const Vector2 cam = m_mainCamera->GetTransform().GetPosition();

    const bool    emitted = is_pressed(key_bindings.MakeNoise);

    if (m_level != nullptr) // a broken scene file can leave the level without a tile map
    {
        PROFILE_SCOPE_ACCUM("Enemies Update");
        for (Enemy& enemy : m_enemies)
        {
            if (!enemy.IsActiveOn(m_tier))
            {
                continue;
            }
            std::vector<HearingSound> noises;

            if (emitted && glm::distance(cam, enemy.GetPosition()) <= m_noiseRange)
            {
                noises.push_back(HearingSound{cam, m_settings.NoiseLoudness});
            }
            enemy.Update(dt, cam, noises, *m_level);
        }
    }

    if (m_player != nullptr)
    {
        m_player->GetTransform().SetPosition(m_mainCamera->GetTransform().GetPosition());

        const Vector2 player_pos = m_player->GetTransform().GetPosition();
        for (Item& item : m_items)
        {
            item.CollectCheck(player_pos);
        }
    }

    gameobject_count = GetGameObjects().size();
    if (m_text2 != nullptr)
    {
        m_text2->EditText(m_settings.GameObjectCountText.Label + std::to_string(gameobject_count));
    }

    if (m_torch != nullptr)
    {
        m_torch->GetTransform().SetPosition(m_mainCamera->GetTransform().GetPosition());
    }

    if (InputManager::Instance().IsKeyPressed(Key::T))
    {
        SetDifficulty(m_tier == Difficulty::Easy ? Difficulty::Hard : Difficulty::Easy);
    }
}

bool GameScene::SetDifficulty(Difficulty tier)
{
    const char* file = (tier == Difficulty::Hard) ? HardFile : EasyFile;

    DifficultySettings settings;
    if (!LoadDifficulty(file, settings))
    {
        LOG_WARNING(LogCategory::Serialization, std::string{"Could not load "} + file + ", enemies keep their current difficulty.");
        return false;
    }

    m_tier = tier;
    for (Enemy& enemy : m_enemies)
    {
        enemy.ApplyDifficulty(settings);
    }
    UpdateEnemyVisibility();
    if (m_text3 != nullptr)
    {
        m_text3->EditText(m_tier == Difficulty::Hard ? "Difficulty: Hard" : "Difficulty: Easy");
    }
    return true;
}

void GameScene::SaveGame()
{
    PROFILE_SCOPE("GameScene::SaveGame");
    ErrorList errors;
    if (SceneSerializer::WriteFile(GameSave::Save(*this, m_player, m_enemies, m_tier), m_settings.SaveFile, errors))
    {
        LOG_INFO(LogCategory::Serialization, "Game saved to " + m_settings.SaveFile);
    }
}

void GameScene::LoadGame()
{
    PROFILE_SCOPE("GameScene::LoadGame");
    ErrorList                           errors;
    std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(m_settings.SaveFile, errors);
    Difficulty                          tier = m_tier;
    if (json && GameSave::Load(*this, *json, m_player, m_enemies, tier, errors))
    {
        m_items.clear();
        LOG_INFO(LogCategory::Serialization, "Game loaded from " + m_settings.SaveFile);
        // Enemies were saved without the difficulty, so apply the saved one.
        SetDifficulty(tier);

    }
    // On failure the reasons are already logged and the game carries on unchanged.
}