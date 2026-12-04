#pragma once
#include "Engine.hpp"
#include "GameObjects/TileMapObject.hpp"
//#include <nlohmann/json.hpp>
#include "Enemy.hpp"
#include "Item.hpp"
#include <string>
#include <vector>

struct PendingGuard
{
    GameObject* gameobject = nullptr;
    std::string objective;
    Vector2     offset{0.0f};
    bool        haveOffset = false;

};
namespace EnemyPlacer
{
    
    [[nodiscard]] bool Place(const TileMapObject& map, Vector2& position);

    void ResolveGuard(const TileMapObject& map, 
                      const std::vector<Item>& items, 
                      std::vector<Enemy>& enemies,
                      const std::vector<PendingGuard>& guards);
    
    /*
    [[nodiscard]] std::vector<SpawnInfo> EnemySpawner(const TileMapObject& map, const std::vector<SpawnInfo>& spawns);
    */
}