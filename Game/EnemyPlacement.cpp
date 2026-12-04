#include "EnemyPlacement.hpp"
#include "Pathfinding.hpp"
#include "Logging/Logger.hpp"  


bool EnemyPlacer::Place(const TileMapObject& map, Vector2& position) 
{ 
	const Vector2Int cell = map.WorldToCell(position);

	if (!Pathfinding::IsWalkable(map, cell))
    {
        return false;
    }
    position = map.GetCellCenterWorld(cell);

    return true;
}

void EnemyPlacer::ResolveGuard(const TileMapObject& map, 
                               const std::vector<Item>& items, 
                               std::vector<Enemy>& enemies,
                               const std::vector<PendingGuard>& guards)
{
    for (const PendingGuard& g : guards)
    {
        Enemy* enemy = nullptr;
        for (Enemy& e : enemies)
        {
            if (&e.GetGameObject() == g.gameobject)
            {
                enemy = &e;
                break;
            }
        }

        if (enemy == nullptr)
        {
            LOG_WARNING(LogCategory::General, "Guard for '" + g.objective + "' is not on enemy, skipped.");
            continue;
        }

        enemy->SetObjective(g.objective);

        if (!g.haveOffset)
        {
            Vector2 pos = enemy->GetPosition();
            if (Place(map, pos))
            {
                enemy->PlaceAt(pos);
            }
            continue;
        }

        const Item* target = nullptr;
        for (const Item& item : items)
        {
            if (item.GetItemId() == g.objective)
            {
                target = &item;
                break;
            }
        }

        if (target == nullptr)
        {
            LOG_WARNING(LogCategory::General, "Guard objective '" + g.objective + "' is not found, skipped.");
            continue;
        }

        Vector2 pos = target->GetPosition() + g.offset;

        if (!Place(map, pos))
        {
            LOG_WARNING(LogCategory::General, "Guard next to '" + g.objective + "' is inside wall, skipped.");
            continue;
        }

        enemy->PlaceAt(pos);

    }
}
/*
std::vector<SpawnInfo> EnemyPlacer::EnemySpawner(const TileMapObject& tilemap, const std::vector<SpawnInfo>& spawns) 
{
    std::vector<SpawnInfo> spawnpts;
    for (const SpawnInfo& s : spawns)
    {
        const Vector2Int cell = tilemap.WorldToCell(s.positionn);
        if (!Pathfinding::IsWalkable(tilemap, cell))
        {
            continue;
        }
        spawnpts.push_back({s.type, tilemap.GetCellCenterWorld(cell)});

    }

    position = map.GetCellCenterWorld(cell);

    return true;
}
*/