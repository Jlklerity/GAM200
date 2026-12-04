#include "AudioTestScene.hpp"
#include "Logging/Logger.hpp"
#include <fstream>
#include <unordered_map>
#include <string>
#include <iostream>

const TileMapObject* B_Map = nullptr;

void AudioTestScene::Init()
{
    //TexturePtr enemy_texture  = Texture::Load("spike.jpg");
    MaterialPtr const level_material  = Material::Load("lpc-tileset-terrain-winter_0.png");
    MaterialPtr const enemy_material = Material::Load("spike.jpg");

    // audio below
    // make cereal
    //open the txt file, hardcoded
    //if open, read line by line
    //put lines into vect string
    //call load soound
    //sadly its gonna be numbered, so figure that out
    //or csv,first instance is the word, second is path
    std::ifstream ifs("sounds/soundloadlist.txt");
    if (!ifs.is_open())
    {
        std::cerr << "Error: Could not open the file!" << std::endl;
        return;
    }
    std::unordered_map<std::string, std::string> const sounds_to_load{};
    std::string name, path;
    while (ifs >> name >> path)
    {
        bool const is_stream = path.find("SFX") == std::string::npos;
        AudioSystem::getInstance()->LoadSound(name, path, is_stream);
    }

    /* bridge crickets faq goat no scream show ack BGM*/

    //Vector2 player_position{0.0f};
    //Vector2 enemy_normalposition(1.0f);
    Vector2 const level_position{-0.5f};
    // Vector2 level_position{0.f};
    // Vector2 playersprite_HUD_position{-1.5f, 0.5f};
    // Vector2 FPS_counter{-1.5f, 0.9f};

    player = &CreateGameObject(enemy_material, Vector2{0.0f, 0.0f}, Vector2{0.25f});

    TileMapObject& level1 = CreateTileMapObject("audioscene.csv", level_material, 64, level_position, 0.5f);
    B_Map = &level1;
    level1.Map().SetTileVisible(Vector2{0.0, 0.0}, true);

    // Tile IDs to block movement
    TileTypeTable collision_tiles;
    collision_tiles.SetTileType(196, TileType::Collision); // walls
    level1.Map().SetTileTypes(std::move(collision_tiles));

    m_mainCamera = &CreateCamera();

    // Normal Enemy
    GameObject& left_obj  = CreateGameObject(enemy_material, Vector2{7.0f, 3.0f}, Vector2{0.5f});
    GameObject& right_obj = CreateGameObject(enemy_material, Vector2{1.0f, 8.0f}, Vector2{0.5f});
    GameObject& top_obj   = CreateGameObject(enemy_material, Vector2{5.0f, 8.0f}, Vector2{0.5f});
    //GameObject& botObj = CreateGameObject(enemy_texture, Vector2{3.0f, 0.0f}, Vector2{0.5f});

    boxes.emplace_back(SoundBox(left_obj, 5));
    boxes.emplace_back(SoundBox(right_obj, 5));
    boxes.emplace_back(SoundBox(top_obj, 5));
    //boxes.emplace_back(SoundBox(botObj, 0, "goat", 13));
    m_mainCamera->SetZoom(0.5f);

    //set up sound settings
    for (auto& box : boxes)
    {
        box.GetAudioCmp().settings.maxRange = 10.f;
        box.GetAudioCmp().settings.soundName = "goat";
    }
    SoundSettings bgmSettings;
    bgmSettings.loop    = true;
    bgmSettings.spatial = false;
    sceneAudioCmp.settings.soundName = "BGM";

    AudioSystem::getInstance()->SanityTest("faq");
}

void AudioTestScene::Update(float dt)
{
    /*if (InputManager::Instance().IsKeyPressed(Key::Q))
    {
        bool enabled = !Logger::getConsoleLogging();

        if (enabled)
        {
            Logger::setConsoleLogging(true);
            LOG_INFO("Console logging now enabled.");
        }
        else
        {
            LOG_INFO("Console logging now disabled.");
            Logger::setConsoleLogging(false);
        }
    }*/

    //reset camera
    if (InputManager::Instance().IsKeyDown(Key::R))
    {
        m_mainCamera->GetTransform().SetPosition({0, 0});
    }

    if (InputManager::Instance().IsKeyDown(Key::W))
    {
        m_mainCamera->GetTransform().Translate(Vector2{0.0, 5.0} * dt);
    }
    if (InputManager::Instance().IsKeyDown(Key::A))
    {
        m_mainCamera->GetTransform().Translate(Vector2{-5.0, 0.0} * dt);
    }
    if (InputManager::Instance().IsKeyDown(Key::S))
    {
        m_mainCamera->GetTransform().Translate(Vector2{0.0, -5.0} * dt);
    }
    if (InputManager::Instance().IsKeyDown(Key::D))
    {
        m_mainCamera->GetTransform().Translate(Vector2{5.0, 0.0} * dt);
    }

    player->GetTransform().SetPosition(m_mainCamera->GetTransform().GetPosition());

    if (InputManager::Instance().IsKeyDown(Key::Escape))
    {
        m_running = false;
    }
    if (InputManager::Instance().IsScrollUp())
    {
        m_mainCamera->SetZoom(m_mainCamera->GetZoom() + 0.5f * dt);
    }
    if (InputManager::Instance().IsScrollDown())
    {
        m_mainCamera->SetZoom(m_mainCamera->GetZoom() - 0.5f * dt);
    }

    // audio below
    // plays the bgm
    if (!sceneAudioCmp.IsPlaying())
    {
        sceneAudioCmp.Play();
    }

    if (InputManager::Instance().IsKeyDown(Key::P))
    {
        if (sceneAudioCmp.IsPaused())
        {
            sceneAudioCmp.SetPaused(false);
        }
        else
            sceneAudioCmp.SetPaused(true);
    }

    //attaching audio listener to camera's position
    AudioSystem::getInstance()->SetListenerPos(m_mainCamera->GetTransform().GetPosition());

    for (auto& box : boxes)
    {
        box.Update(m_mainCamera->GetTransform().GetPosition());
    }
}