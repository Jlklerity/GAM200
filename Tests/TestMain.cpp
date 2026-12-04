
#include <gtest/gtest.h>

#include "MemoryLeakListener.hpp"
#include "Logging/Logger.hpp"
#include "Logging/ScopedTimer.hpp"
#include "Physics/Collision.hpp"
#include "GameObjects/GameObject.hpp"
#include "Serializer/SceneSerializer.hpp"
#include "Components/Scene.hpp"
#include "Serializer/JsonUtils.hpp"
#include "Enemy.hpp"
#include "GameSave.hpp"
#include "Engine.hpp"
#include "Core/TileSystem/TileMap.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Serializer/SceneFactory.hpp"

namespace 
{ 
    TextureLoader const NoTextures = [](std::string const&) { return TexturePtr{}; }; 
}

// TEST() and TEST_F() is different
// TEST(a, b) a is a test suite name, can be anything, b is the test name, can be anything
// TEST_F(a, b) a is a Fixture class name, it must be the name of an existing test fixture class, b is the test name, can be anything
// Basically, a needs to exist in TEST_F.
TEST_F(LeakCheckedTest, ScopedTimerRuns)
{
    Logger::LoggerInit("test.log");
    {
        ScopedTimer timer("MockSystemUpdate");

        volatile long long sum = 0;

        for (int i = 0; i < 100000; ++i)
        {
            sum += i;
        }
    }

    LOG_INFO(LogCategory::General, "ScopedTimer test completed.");
    Logger::LoggerShutdown();
}

TEST_F(LeakCheckedTest, SceneRoundTripGivesIdenticalJson)
{
    Scene original;
    original.CreateGameObject(nullptr, Vector2{1.0f, 2.0f});
    original.CreateGameObject(nullptr, Vector2{-3.0f, 4.0f});
    nlohmann::json const saved = SceneSerializer::Save(original);

    Scene     loaded;
    ErrorList errors;
    ASSERT_TRUE(SceneSerializer::Load(loaded, saved, errors, NoTextures));
    EXPECT_TRUE(errors.empty());
    EXPECT_EQ(SceneSerializer::Save(loaded), saved);
}

TEST_F(LeakCheckedTest, SceneRejectsWrongVersion)
{
    nlohmann::json json = { {"version", SceneSerializer::Version + 1}, {"gameobjects", nlohmann::json::array()} };
    Scene     scene;
    ErrorList errors;
    EXPECT_FALSE(SceneSerializer::Load(scene, json, errors, NoTextures));
    EXPECT_EQ(scene.GetGameObjects().size(), 0u);
}

TEST_F(LeakCheckedTest, OldSaveFormatGetsAVersionError)
{
    nlohmann::json const json = { {"version", 1}, {"entities", nlohmann::json::array()} };
    Scene     scene;
    ErrorList errors;
    EXPECT_FALSE(SceneSerializer::Load(scene, json, errors, NoTextures));
    ASSERT_EQ(errors.size(), 1u);
    EXPECT_EQ(errors[0], "scene.version: expected 2, got 1");
}

TEST_F(LeakCheckedTest, SceneRejectsUnknownKey)
{
    nlohmann::json json = { {"gameobjects", nlohmann::json::array()}, {"bogus", 1} };
    Scene     scene;
    ErrorList errors;
    EXPECT_FALSE(SceneSerializer::Load(scene, json, errors, NoTextures));
    ASSERT_FALSE(errors.empty());
    EXPECT_NE(errors[0].find("unknown key 'bogus'"), std::string::npos);
}

TEST(JsonUtils, ReadIndexRejectsOutOfRange)
{
    ErrorList errors;
    nlohmann::json const json = { {"player", 5} };
    std::size_t index = 0;
    EXPECT_FALSE(JsonUtils::ReadIndex(json, "player", 3, index, "game", errors));
    EXPECT_NE(errors[0].find("0 to 2"), std::string::npos);
}

TEST(JsonUtils, ReadIndexWithNothingToRefer)
{
    ErrorList errors;
    nlohmann::json const json = { {"player", 0} };
    std::size_t index = 0;
    EXPECT_FALSE(JsonUtils::ReadIndex(json, "player", 0, index, "game", errors));
}

TEST(JsonUtils, MissingKeyKeepsDefault)
{
    ErrorList errors;
    float value = 7.0f;
    EXPECT_TRUE(JsonUtils::ReadFloat(nlohmann::json::object(), "x", value, "p", errors));
    EXPECT_FLOAT_EQ(value, 7.0f);
}

TEST(JsonUtils, WrongTypeNamesPathAndKey)
{
    ErrorList errors;
    bool value = false;
    nlohmann::json const json = { {"visible", "yes"} };
    EXPECT_FALSE(JsonUtils::ReadBool(json, "visible", value, "gameobjects[0].sprite", errors));
    EXPECT_NE(errors[0].find("gameobjects[0].sprite.visible"), std::string::npos);
}

TEST(CollisionTests, OverlappingRectanglesCollide)
{
    GameObject first(nullptr, {0.f, 0.f}, {10.f, 10.f});
    GameObject second(nullptr, {5.f, 5.f}, {10.f, 10.f});
    EXPECT_TRUE(collisionmath::RectangleCollision(&first, &second));
}
TEST(CollisionTests, SeparateRectanglesDoNotCollide)
{
    GameObject first(nullptr, {0.f, 0.f}, {10.f, 10.f});
    GameObject second(nullptr, {20.f, 20.f}, {10.f, 10.f});
    EXPECT_FALSE(collisionmath::RectangleCollision(&first, &second));
}
TEST(CollisionTests, SeparateCirclesCollide)
{
    GameObject first(nullptr, {0.f, 0.f});
    first.GetCollider().SetType(ColliderType::Circle);
    first.GetTransform().SetRadius(10.f);
    GameObject second(nullptr, {5.f, 5.f});
    second.GetCollider().SetType(ColliderType::Circle);
    second.GetTransform().SetRadius(10.f);
    EXPECT_TRUE(collisionmath::CircleCircleCollision(&first, &second));
}
TEST(CollisionTests, SeparateCirclesDoNotCollide)
{
    GameObject first(nullptr, {0.f, 0.f});
    first.GetTransform().SetRadius(10.f);
    first.GetCollider().SetType(ColliderType::Circle);
    GameObject second(nullptr, {50.f, 50.f});
    second.GetCollider().SetType(ColliderType::Circle);
    second.GetTransform().SetRadius(10.f);
    EXPECT_FALSE(collisionmath::CircleCircleCollision(&first, &second));
}

class TileMapTestHelper
{

    public:
        static TileMap Create(TileMapData const& data, Vector2 position = Vector2{0.0f}, float cellSize = 1.0f)
        {
            return TileMap(data, position, cellSize);
        }
};

TEST_F(LeakCheckedTest, TileMapCreatesCorrectSize)
{
    TileMapData data;
    data.width  = 3;
    data.height = 2;
    data.cells  = {1, 2, 3, 4, 5, 6};

    TileMap map = TileMapTestHelper::Create(data);

    EXPECT_EQ(map.GetSize().x, 3);
    EXPECT_EQ(map.GetSize().y, 2);
}

TEST_F(LeakCheckedTest, TileMapFlipsCsvRows)
{
    TileMapData data;
    data.width  = 3;
    data.height = 2;
    data.cells  = {1, 2, 3, 4, 5, 6};

    TileMap map = TileMapTestHelper::Create(data);

    // CSV's last row becomes the bottom row (y = 0).
    EXPECT_EQ(map.GetTile(Vector2Int{0, 0}), 4);
    EXPECT_EQ(map.GetTile(Vector2Int{1, 0}), 5);
    EXPECT_EQ(map.GetTile(Vector2Int{2, 0}), 6);

    // CSV's first row becomes the top row (y = 1).
    EXPECT_EQ(map.GetTile(Vector2Int{0, 1}), 1);
    EXPECT_EQ(map.GetTile(Vector2Int{1, 1}), 2);
    EXPECT_EQ(map.GetTile(Vector2Int{2, 1}), 3);
}

TEST_F(LeakCheckedTest, TileMapChecksBounds)
{
    TileMapData data;
    data.width  = 3;
    data.height = 2;
    data.cells  = {1, 2, 3, 4, 5, 6};

    TileMap map = TileMapTestHelper::Create(data);

    EXPECT_TRUE(map.IsInBounds(Vector2Int{0, 0}));
    EXPECT_TRUE(map.IsInBounds(Vector2Int{2, 1}));
    EXPECT_FALSE(map.IsInBounds(Vector2Int{-1, 0}));
    EXPECT_FALSE(map.IsInBounds(Vector2Int{3, 0}));
    EXPECT_FALSE(map.IsInBounds(Vector2Int{0, 2}));
}

// TEST_F(LeakCheckedTest, TileMapReturnsEmptyForOutOfBoundsCells)
// {
//     TileMapData data;
//     data.width  = 2;
//     data.height = 2;
//     data.cells  = {1, 2, 3, 4};

//     TileMap map = TileMapTestHelper::Create(data);

//     EXPECT_EQ(map.GetTile(Vector2Int{-1, 0}), TileMap::EmptyTile);
//     EXPECT_EQ(map.GetTile(Vector2Int{2, 0}), TileMap::EmptyTile);
//     EXPECT_FALSE(map.HasTile(Vector2Int{-1, 0}));
// }

// TEST_F(LeakCheckedTest, TileMapHidesTileWithoutRemovingIt)
// {
//     TileMapData data;
//     data.width  = 2;
//     data.height = 2;
//     data.cells  = {1, 2, 3, 4};

//     TileMap map = TileMapTestHelper::Create(data);

//     EXPECT_TRUE(map.IsTileVisible(Vector2Int{0, 0}));
//     EXPECT_TRUE(map.HasTile(Vector2Int{0, 0}));

//     map.SetTileVisible(Vector2Int{0, 0}, false);

//     EXPECT_FALSE(map.IsTileVisible(Vector2Int{0, 0}));
//     EXPECT_TRUE(map.HasTile(Vector2Int{0, 0}));
//     EXPECT_EQ(map.GetTile(Vector2Int{0, 0}), 3);

//     map.SetTileVisible(Vector2Int{0, 0}, true);
//     EXPECT_TRUE(map.IsTileVisible(Vector2Int{0, 0}));
// }

// TEST_F(LeakCheckedTest, GameObjectKeepsColliderAndRadiusThroughSaveAndLoad)
// {
//     Scene   original;
//     GameObject& ball =
//         original.CreateGameObject(nullptr, Vector2{1.0f, 2.0f}, Vector2{0.5f}, SortingLayer::Objects, ColliderType::Circle);
//     ball.Transform().SetRadius(0.75f);
//     ball.GetCollider().SetVelocity(Vector2{3.0f, -1.0f});
//     ball.GetCollider().SetEnabled(false);
//     nlohmann::json const saved = SceneSerializer::Save(original);
//     EXPECT_EQ(saved["gameobjects"][0]["collider"]["type"], "Circle"); // saved by name

//     Scene     loaded;
//     ErrorList errors;
//     ASSERT_TRUE(SceneSerializer::Load(loaded, saved, errors, NoTextures));
//     GameObject const& read = loaded.GetGameObjects()[0];
//     EXPECT_EQ(read.GetCollider().GetType(), ColliderType::Circle);
//     EXPECT_FALSE(read.GetCollider().IsEnabled());
//     EXPECT_EQ(read.GetCollider().GetVelocity(), (Vector2{3.0f, -1.0f}));
//     EXPECT_FLOAT_EQ(read.Transform().GetRadius(), 0.75f);
//     EXPECT_EQ(SceneSerializer::Save(loaded), saved);
// }

// TEST_F(LeakCheckedTest, BadColliderIsRejected)
// {
//     nlohmann::json const json = {
//         {"gameobjects", {{{"collider", {{"type", "Triangle"}}}}}},
//     };
//     Scene     scene;
//     ErrorList errors;
//     EXPECT_FALSE(SceneSerializer::Load(scene, json, errors, NoTextures));
//     ASSERT_FALSE(errors.empty());
//     EXPECT_NE(errors[0].find("gameobjects[0].collider.type: 'Triangle' is not one of"), std::string::npos);
//     EXPECT_EQ(scene.GetGameObjects().size(), 0u);
// }

// TEST(FileSystemTests, ImagePathIsRelative)
// {
//     EXPECT_EQ(FileSystem::ImagePath("player.png"), "images/player.png");
// }

// TEST_F(LeakCheckedTest, FactoryGivesEachInstanceItsOwnValues)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("box", nlohmann::json::parse(R"({ "components": {
//         "transform": { "scale": [0.5, 0.5] },
//         "collider":  { "type": "Circle" },
//         "power":     { "amount": 1, "range": 3 } } })"));

//     std::vector<nlohmann::json> created;
//     factory.RegisterComponent("power", {.validate = [](nlohmann::json const&, std::string const&, ErrorList&) { return true; },
//                                         .create   = [&](GameObject&, nlohmann::json const& values) { created.push_back(values); }});

//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [
//         { "prefab": "box", "transform": { "position": [1, 2] } },
//         { "prefab": "box", "transform": { "position": [3, 4], "scale": [2, 2] }, "power": { "amount": 9 } } ] })");
//     Scene     scene;
//     ErrorList errors;
//     ASSERT_TRUE(factory.BuildScene(scene, json, errors));
//     ASSERT_EQ(scene.GetGameObjects().size(), 2u);

//     GameObject const& first  = scene.GetGameObjects()[0];
//     GameObject const& second = scene.GetGameObjects()[1];
//     EXPECT_EQ(first.Transform().GetPosition(), (Vector2{1.0f, 2.0f}));
//     EXPECT_EQ(first.Transform().GetScale(), Vector2{0.5f}); // from the prefab
//     EXPECT_EQ(first.GetCollider().GetType(), ColliderType::Circle);
//     EXPECT_EQ(second.Transform().GetPosition(), (Vector2{3.0f, 4.0f}));
//     EXPECT_EQ(second.Transform().GetScale(), Vector2{2.0f}); // replaced by the instance
//     EXPECT_EQ(second.GetCollider().GetType(), ColliderType::Circle);

//     ASSERT_EQ(created.size(), 2u);
//     EXPECT_EQ(created[0]["amount"], 1);
//     EXPECT_EQ(created[1]["amount"], 9); // replaced by the instance
//     EXPECT_EQ(created[1]["range"], 3);  // the rest stays the prefab's
// }

// TEST_F(LeakCheckedTest, FactoryRejectsUnknownPrefab)
// {
//     SceneFactory         factory{NoTextures};
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [ { "prefab": "no_such_prefab" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_FALSE(errors.empty());
//     EXPECT_EQ(errors.back(), "gameobjects[0].prefab: 'no_such_prefab' could not be loaded.");
//     EXPECT_EQ(scene.GetGameObjects().size(), 0u);
// }

// TEST_F(LeakCheckedTest, FactoryRejectsInstanceWithoutPrefab)
// {
//     SceneFactory         factory{NoTextures};
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [ { "transform": {} } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_EQ(errors.size(), 1u);
//     EXPECT_EQ(errors[0], "gameobjects[0]: missing 'prefab'");
// }

// TEST_F(LeakCheckedTest, FactoryRejectsMalformedPrefab)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("typo", nlohmann::json::parse(R"({ "componentz": {} })"));
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [ { "prefab": "typo" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_FALSE(errors.empty());
//     EXPECT_NE(errors[0].find("prefab 'typo': unknown key 'componentz'"), std::string::npos);
//     EXPECT_EQ(scene.GetGameObjects().size(), 0u);
// }

// TEST_F(LeakCheckedTest, FactorySkipsOnlyTheBadInstance)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("box", nlohmann::json::parse(R"({ "components": {} })"));
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [
//         { "prefab": "box" },
//         { "prefab": "box", "transform": { "position": "here" } },
//         { "prefab": "box", "sprte": {} },
//         { "prefab": "box" } ] })");
//     Scene     scene;
//     ErrorList errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     EXPECT_EQ(scene.GetGameObjects().size(), 2u);
//     ASSERT_EQ(errors.size(), 2u);
//     EXPECT_NE(errors[0].find("gameobjects[1].transform.position: expected [x, y]"), std::string::npos);
//     EXPECT_NE(errors[1].find("gameobjects[2]: unknown key 'sprte'"), std::string::npos);
// }

// TEST_F(LeakCheckedTest, FactoryCreatesNothingWhenAComponentIsInvalid)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("box", nlohmann::json::parse(R"({ "components": { "power": {} } })"));
//     int created = 0;
//     factory.RegisterComponent("power", {.validate = [](nlohmann::json const&, std::string const& path, ErrorList& errors)
//                                         {
//                                             errors.push_back(path + ": bad");
//                                             return false;
//                                         },
//                                         .create = [&](GameObject&, nlohmann::json const&) { ++created; }});
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [ { "prefab": "box" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_EQ(errors.size(), 1u);
//     EXPECT_EQ(errors[0], "gameobjects[0].power: bad");
//     EXPECT_EQ(scene.GetGameObjects().size(), 0u);
//     EXPECT_EQ(created, 0);
// }

// TEST_F(LeakCheckedTest, FactoryChecksATileMapBeforeLoadingItsTexture)
// {
//     int                 asked = 0;
//     TextureLoader const count = [&](std::string const&)
//     {
//         ++asked;
//         return TexturePtr{};
//     };
//     SceneFactory factory{count};
//     factory.AddPrefab("map", nlohmann::json::parse(R"({ "components": { "tilemap": {
//         "csv": "level.csv", "texture": "tiles.png", "tileSizeInPixels": 0,
//         "tileTypes": [ { "id": 1, "type": "Lava" } ] } } })"));
//     nlohmann::json const json = nlohmann::json::parse(R"({ "tilemaps": [ { "prefab": "map" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_FALSE(errors.empty());
//     EXPECT_NE(errors[0].find("tilemaps[0].tilemap.tileTypes[0].type: 'Lava' is not one of"), std::string::npos);
//     EXPECT_EQ(asked, 0);
//     EXPECT_EQ(scene.GetTileMaps().size(), 0u);
// }

// TEST_F(LeakCheckedTest, FactoryNamesAMissingTileMapValue)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("map", nlohmann::json::parse(R"({ "components": { "tilemap": { "texture": "tiles.png" } } })"));
//     nlohmann::json const json = nlohmann::json::parse(R"({ "tilemaps": [ { "prefab": "map" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_EQ(errors.size(), 2u);
//     EXPECT_EQ(errors[0], "tilemaps[0].tilemap: missing 'csv'");
//     EXPECT_EQ(errors[1], "tilemaps[0].tilemap: missing 'tileSizeInPixels'");
// }

// TEST_F(LeakCheckedTest, FactoryReportsATextureThatCantBeLoaded)
// {
//     SceneFactory factory{NoTextures};
//     factory.AddPrefab("box", nlohmann::json::parse(R"({ "components": { "sprite": { "texture": "gone.png" } } })"));
//     nlohmann::json const json = nlohmann::json::parse(R"({ "gameobjects": [ { "prefab": "box" } ] })");
//     Scene                scene;
//     ErrorList            errors;
//     EXPECT_FALSE(factory.BuildScene(scene, json, errors));
//     ASSERT_EQ(errors.size(), 1u);
//     EXPECT_EQ(errors[0], "gameobjects[0].sprite: texture 'gone.png' could not be loaded.");
//     EXPECT_EQ(scene.GetGameObjects().size(), 0u);
// }

// TEST(FileSystemTests, DataPathsAreRelative)
// {
//     EXPECT_EQ(FileSystem::PrefabPath("enemy_normal"), "data/prefabs/enemy_normal.json");
//     EXPECT_EQ(FileSystem::ScenePath("game_scene.json"), "data/scenes/game_scene.json");
// }

// TEST(EnemySerialization, StatsKeepHearingThresholds)
// {
//     EnemyStats original;
//     original.alertThreshold      = 0.9f;
//     original.suspiciousThreshold = 0.1f;
//     nlohmann::json json;
//     original.Serialize(json);

//     EnemyStats read;
//     ErrorList  errors;
//     ASSERT_TRUE(read.Deserialize(json, "stats", errors));
//     EXPECT_FLOAT_EQ(read.alertThreshold, 0.9f);
//     EXPECT_FLOAT_EQ(read.suspiciousThreshold, 0.1f);
// }

// TEST(GameSaveTests, MissingTextureIsFoundBeforeTheSceneChanges)
// {
//     Scene              scene;
//     GameObject*            player = &scene.CreateGameObject(nullptr, Vector2{0.0f});
//     std::vector<Enemy> enemies;
//     enemies.emplace_back(scene.CreateGameObject(nullptr, Vector2{2.0f, 0.0f}));

//     nlohmann::json saved                      = GameSave::Save(scene, player, enemies);
//     saved["gameobjects"][1]["sprite"]["texture"] = "spike.jpg";

//     // The given loader must be used while checking, so a texture that can't be loaded is caught
//     // before anything in the scene is replaced.
//     std::vector<std::string> asked;
//     TextureLoader const      missing = [&](std::string const& name)
//     {
//         asked.push_back(name);
//         return TexturePtr{};
//     };
//     ErrorList errors;
//     EXPECT_FALSE(GameSave::Load(scene, saved, player, enemies, errors, missing));
//     EXPECT_EQ(asked, std::vector<std::string>{"spike.jpg"}); // each image is asked for only once
//     EXPECT_EQ(scene.GetGameObjects().size(), 2u);
//     EXPECT_EQ(player, &scene.GetGameObjects()[0]);
//     EXPECT_EQ(&enemies[0].GetGameObject(), &scene.GetGameObjects()[1]);
// }
