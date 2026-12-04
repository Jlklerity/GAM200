/**
 * @file  EnemyTests.cpp
 * @author Teo Zije
 * @brief Checks how enemies hear, see, chase, flee and return, and how guards are placed.
 */
#include "Enemy.hpp"
#include "Pathfinding.hpp"
#include "TestSupport.hpp"
#include <glm/geometric.hpp>

namespace
{
    constexpr float DT = 0.1f;

    constexpr char const* CORRIDOR = "0,0,0,0,0,0,0,0,0,0\n";

    class EnemyTests : public TileMapTest
    {
    protected:
        Enemy MakeEnemy(Vector2 position, EnemyStats const& stats = {})
        {
            return Enemy{ World.CreateGameObject(nullptr, position), stats };
        }

        // Far from everything, so it is never in range to be seen.
        static constexpr Vector2 FAR_AWAY{ 1000.0f, 1000.0f };
    };

    HearingSound Noise(Vector2 origin, float loudness = 1.0f)
    {
        return HearingSound{ origin, loudness };
    }
}

TEST_F(EnemyTests, NormalEnemyChasesANoiseAtItsThreshold)
{
    TileMapObject const& map   = MakeMap(CORRIDOR);
    Enemy                enemy = MakeEnemy(Center(0, 0), { .alertThreshold = 0.6f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(5, 0), 0.59f) }, map);
    EXPECT_EQ(enemy.GetState(), EnemyState::Idle);
    enemy.Update(DT, FAR_AWAY, { Noise(Center(5, 0), 0.6f) }, map);
    EXPECT_EQ(enemy.GetState(), EnemyState::Chase);
}

TEST_F(EnemyTests, EachTypeReactsToNoiseItsOwnWay)
{
    TileMapObject const& map        = MakeMap(CORRIDOR);
    Enemy                aggressive = MakeEnemy(Center(0, 0), { .type = EnemyType::Aggressive });
    Enemy                avoidant   = MakeEnemy(Center(0, 0), { .type = EnemyType::Avoidant });
    aggressive.Update(DT, FAR_AWAY, { Noise(Center(5, 0)) }, map);
    avoidant.Update(DT, FAR_AWAY, { Noise(Center(5, 0)) }, map);
    EXPECT_EQ(aggressive.GetState(), EnemyState::Chase);
    EXPECT_EQ(avoidant.GetState(), EnemyState::Flee);
}

TEST_F(EnemyTests, ChaseGoesToTheLoudestNoiseAtItsSpeed)
{
    TileMapObject const& map   = MakeMap(CORRIDOR);
    Enemy                enemy = MakeEnemy(Center(5, 0), { .speed = 2.0f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(0, 0), 0.7f), Noise(Center(9, 0), 0.9f), Noise(Center(1, 0), 0.8f) }, map);
    enemy.Update(DT, FAR_AWAY, {}, map);
    EXPECT_NEAR(enemy.GetPosition().x, 5.7f, 0.0001f);
    EXPECT_NEAR(enemy.GetPosition().y, 0.5f, 0.0001f);
}

TEST_F(EnemyTests, ChaseWalksAroundWallsToTheNoise)
{
    TileMapObject const& map   = MakeMap("0,0,0,0,0\n"
                                         "0,1,1,1,0\n"
                                         "0,1,1,1,0\n");
    Enemy                enemy = MakeEnemy(Center(0, 0), { .lostTime = 1000.0f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(4, 0)) }, map);
    for (int i = 0; i < 100; ++i)
    {
        enemy.Update(DT, FAR_AWAY, {}, map);
        ASSERT_TRUE(Pathfinding::IsWalkable(map, map.WorldToCell(enemy.GetPosition()))) << "frame " << i;
    }
    EXPECT_LT(glm::distance(enemy.GetPosition(), Center(4, 0)), 0.05f);
}

TEST_F(EnemyTests, ChasingEnemyKeepsGoingAtItsLowerThreshold)
{
    TileMapObject const& map   = MakeMap(CORRIDOR);
    Enemy                enemy = MakeEnemy(Center(0, 0), { .lostTime = 0.35f, .alertThreshold = 0.6f, .suspiciousThreshold = 0.25f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(9, 0)) }, map);
    for (int i = 0; i < 10; ++i)
    {
        enemy.Update(DT, FAR_AWAY, { Noise(Center(9, 0), 0.3f) }, map);
        ASSERT_EQ(enemy.GetState(), EnemyState::Chase);
    }
    for (int i = 0; i < 4; ++i)
    {
        enemy.Update(DT, FAR_AWAY, { Noise(Center(9, 0), 0.2f) }, map);
    }
    EXPECT_EQ(enemy.GetState(), EnemyState::Return);
}

TEST_F(EnemyTests, NormalEnemyReturnsHomeAfterLosingTheNoise)
{
    TileMapObject const& map   = MakeMap(CORRIDOR);
    Enemy                enemy = MakeEnemy(Center(0, 0), { .lostTime = 0.55f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(9, 0)) }, map);
    for (int i = 0; i < 6; ++i)
    {
        ASSERT_EQ(enemy.GetState(), EnemyState::Chase) << "frame " << i;
        enemy.Update(DT, FAR_AWAY, {}, map);
    }
    EXPECT_EQ(enemy.GetState(), EnemyState::Return);
    EXPECT_GT(enemy.GetPosition().x, 1.0f);
    for (int i = 0; i < 60; ++i)
    {
        enemy.Update(DT, FAR_AWAY, {}, map);
    }
    EXPECT_EQ(enemy.GetState(), EnemyState::Idle);
    EXPECT_LT(glm::distance(enemy.GetPosition(), Center(0, 0)), 0.05f);
}

TEST_F(EnemyTests, AggressiveEnemyStaysWhereItLostTheNoiseUnlessItGuards)
{
    TileMapObject const& map = MakeMap(CORRIDOR);
    EnemyStats const     stats{ .type = EnemyType::Aggressive, .lostTime = 0.15f };
    Enemy                free_enemy = MakeEnemy(Center(0, 0), stats);
    Enemy                guard      = MakeEnemy(Center(0, 0), stats);
    guard.SetObjective("vault");
    for (Enemy* const enemy : { &free_enemy, &guard })
    {
        enemy->Update(DT, FAR_AWAY, { Noise(Center(9, 0)) }, map);
        enemy->Update(DT, FAR_AWAY, {}, map);
        enemy->Update(DT, FAR_AWAY, {}, map);
    }
    EXPECT_EQ(free_enemy.GetState(), EnemyState::Idle);
    EXPECT_EQ(guard.GetState(), EnemyState::Return);
}

TEST_F(EnemyTests, AggressiveEnemyDrivesFasterAtATargetItSees)
{
    TileMapObject const& map    = MakeMap(CORRIDOR);
    Enemy                enemy  = MakeEnemy(Center(0, 0), { .type = EnemyType::Aggressive, .speed = 2.0f, .detectRange = 6.0f });
    Vector2 const        target = Center(5, 0);
    enemy.Update(DT, target, { Noise(target) }, map);
    enemy.Update(DT, target, {}, map);
    ASSERT_EQ(enemy.GetState(), EnemyState::Drive);
    float const before = enemy.GetPosition().x;
    enemy.Update(DT, target, {}, map);
    EXPECT_NEAR(enemy.GetPosition().x - before, 0.3f, 0.0001f);

    enemy.Update(DT, FAR_AWAY, {}, map);
    EXPECT_EQ(enemy.GetState(), EnemyState::Chase); // lost sight of it
}

TEST_F(EnemyTests, WallsAndRangeBlockSight)
{
    TileMapObject const& map = MakeMap("0,0,0,0,0\n"
                                       "0,0,1,0,0\n");
    EnemyStats const     stats{ .type = EnemyType::Aggressive, .detectRange = 4.5f };
    Enemy                walled       = MakeEnemy(Center(0, 0), stats);
    Enemy                clear        = MakeEnemy(Center(0, 1), stats);
    Enemy                out_of_range = MakeEnemy(Center(0, 1), { .type = EnemyType::Aggressive, .detectRange = 3.5f });
    walled.Update(DT, Center(4, 0), { Noise(Center(4, 0)) }, map);
    walled.Update(DT, Center(4, 0), {}, map);
    EXPECT_EQ(walled.GetState(), EnemyState::Chase);
    clear.Update(DT, Center(4, 1), { Noise(Center(4, 1)) }, map);
    clear.Update(DT, Center(4, 1), {}, map);
    EXPECT_EQ(clear.GetState(), EnemyState::Drive);
    out_of_range.Update(DT, Center(4, 1), { Noise(Center(4, 1)) }, map);
    out_of_range.Update(DT, Center(4, 1), {}, map);
    EXPECT_EQ(out_of_range.GetState(), EnemyState::Chase);
}

TEST_F(EnemyTests, AvoidantEnemyFleesWithoutEnteringWalls)
{
    TileMapObject const& map   = MakeMap("1,0,0,0,0\n");
    Enemy                enemy = MakeEnemy(Center(2, 0), { .type = EnemyType::Avoidant, .speed = 2.0f, .lostTime = 5.0f });
    enemy.Update(DT, FAR_AWAY, { Noise(Center(4, 0)) }, map);
    enemy.Update(DT, FAR_AWAY, {}, map);
    EXPECT_NEAR(enemy.GetPosition().x, 2.3f, 0.0001f);
    for (int i = 0; i < 30; ++i)
    {
        enemy.Update(DT, FAR_AWAY, {}, map);
        ASSERT_GE(enemy.GetPosition().x, 1.0f);
    }
    EXPECT_LT(enemy.GetPosition().x, 1.25f);
    EXPECT_EQ(enemy.GetState(), EnemyState::Flee);
    for (int i = 0; i < 25; ++i)
    {
        enemy.Update(DT, FAR_AWAY, {}, map);
    }
    EXPECT_EQ(enemy.GetState(), EnemyState::Idle);
}

TEST_F(EnemyTests, DifficultyIsNotAppliedTwice)
{
    Enemy                    enemy = MakeEnemy(Center(0, 0), { .speed = 2.0f, .lostTime = 2.0f, .alertThreshold = 0.5f });
    DifficultySettings const hard{ .speedMultiplier = 1.5f, .alertThresholdMultiplier = 0.5f, .lostTimeMultiplier = 2.0f };
    enemy.ApplyDifficulty(hard);
    enemy.ApplyDifficulty(hard);
    EXPECT_FLOAT_EQ(enemy.GetStats().speed, 3.0f);
    EXPECT_FLOAT_EQ(enemy.GetStats().alertThreshold, 0.25f);
    EXPECT_FLOAT_EQ(enemy.GetStats().lostTime, 4.0f);
}

TEST_F(EnemyTests, TiersDecideWhichDifficultiesAnEnemyIsOn)
{
    Enemy     enemy = MakeEnemy(Center(0, 0));
    ErrorList errors;
    EXPECT_TRUE(enemy.IsActiveOn(Difficulty::Easy));
    EXPECT_TRUE(enemy.IsActiveOn(Difficulty::Hard));
    ASSERT_TRUE(enemy.Deserialize(nlohmann::json::parse(R"({ "tier": "Hard" })"), "enemy", errors));
    EXPECT_FALSE(enemy.IsActiveOn(Difficulty::Easy));
    EXPECT_TRUE(enemy.IsActiveOn(Difficulty::Hard));
    ASSERT_TRUE(enemy.Deserialize(nlohmann::json::parse(R"({ "tier": "Easy", "maxTier": "Easy" })"), "enemy", errors));
    EXPECT_TRUE(enemy.IsActiveOn(Difficulty::Easy));
    EXPECT_FALSE(enemy.IsActiveOn(Difficulty::Hard));
}

TEST_F(EnemyTests, ResetGoesHomeAndForgetsTheChase)
{
    TileMapObject const& map   = MakeMap(CORRIDOR);
    Enemy                enemy = MakeEnemy(Center(0, 0));
    enemy.Update(DT, FAR_AWAY, { Noise(Center(9, 0)) }, map);
    enemy.Update(DT, FAR_AWAY, {}, map);
    ASSERT_NE(enemy.GetPosition(), Center(0, 0));
    enemy.ResetToHome();
    EXPECT_EQ(enemy.GetState(), EnemyState::Idle);
    EXPECT_EQ(enemy.GetPosition(), Center(0, 0));
}

TEST_F(EnemyTests, EnemyKeepsItsValuesThroughSaveAndLoad)
{
    nlohmann::json const json = nlohmann::json::parse(R"({
        "stats": { "type": "Avoidant", "speed": 4, "detectRange": 5, "lostTime": 6, "arriveDistance": 0.5,
                   "repathInterval": 0.75, "alertThreshold": 0.5, "suspiciousThreshold": 0.25 },
        "state": "Flee", "home": [1, 2], "lastKnownPos": [3, 4], "lostTimer": 0.5,
        "objective": "vault", "tier": "Hard", "maxTier": "Hard" })");
    Enemy     enemy = MakeEnemy(Center(0, 0));
    ErrorList errors;
    ASSERT_TRUE(enemy.Deserialize(json, "enemy", errors)) << JoinErrors(errors);
    nlohmann::json saved;
    enemy.Serialize(saved);
    EXPECT_EQ(saved, json);
}

TEST_F(EnemyTests, GuardsArePlacedNextToTheirObjective)
{
    TileMapObject const& map  = MakeMap("0,0,0,0,1\n");
    GameObject&          gold = World.CreateGameObject(nullptr, Center(3, 0));
    std::vector<Item>    items;
    ErrorList            errors;
    ASSERT_TRUE(items.emplace_back(gold).Deserialize(nlohmann::json::parse(R"({ "itemid": "vault" })"), "item", errors));

    GameObject&        free_guard   = World.CreateGameObject(nullptr, Center(0, 0));
    GameObject&        walled_guard = World.CreateGameObject(nullptr, Center(0, 0));
    std::vector<Enemy> enemies;
    enemies.emplace_back(free_guard);
    enemies.emplace_back(walled_guard);
    EnemyPlacer::ResolveGuard(map, items, enemies,
                              { { &free_guard, "vault", Vector2{ -1.2f, 0.0f }, true },
                                { &walled_guard, "vault", Vector2{ 1.0f, 0.0f }, true } });
    EXPECT_EQ(enemies[0].GetPosition(), Center(2, 0)); // the centre of the cell
    EXPECT_EQ(enemies[0].GetObjective(), "vault");
    EXPECT_EQ(enemies[1].GetPosition(), Center(0, 0)); // inside a wall, so it stays
    enemies[0].ResetToHome();
    EXPECT_EQ(enemies[0].GetPosition(), Center(2, 0)); // its post is its home now
}
