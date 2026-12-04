/**
 * @file  EditorOutputTests.cpp
 * @author Teo Zijie
 * @brief Saves files the way the DevTools editors do, and loads the result with the game's own loaders.
 */
#ifdef ENGINE_DEVTOOLS
#include "Core/TileSystem/TileMapParser.hpp"
#include "DevTools/JsonFormat.hpp"
#include "DevTools/ProjectFiles.hpp"
#include "DevTools/TileMapCsv.hpp"
#include "GameSave.hpp"
#include "GameSettings.hpp"
#include "Serializer/SceneSerializer.hpp"
#include "TestSupport.hpp"

namespace
{
    namespace fs = std::filesystem; // NOLINT(readability-identifier-naming) - The usual short name.

    using Json = nlohmann::ordered_json;

    using EditorOutputTests = ProjectFilesTest;

    Json ReadDocument(fs::path const& path)
    {
        std::optional<std::string> const text = ProjectFiles::ReadText(path);
        EXPECT_TRUE(text.has_value()) << path;
        return Json::parse(text.value_or("{}"));
    }
}

TEST_F(EditorOutputTests, SavingAnyDataFileKeepsItsValues)
{
    std::vector<fs::path> const files = ProjectFiles::ListFiles("data", ".json");
    ASSERT_FALSE(files.empty());
    for (fs::path const& file : files)
    {
        SCOPED_TRACE(file.generic_string());
        Json const document = ReadDocument("data" / file);
        for (bool const use_crlf : { false, true })
        {
            std::string const text = JsonFormat::Format(document, use_crlf);
            EXPECT_EQ(Json::parse(text), document);
            EXPECT_EQ(ProjectFiles::UsesCrlf(text), use_crlf);
            EXPECT_EQ(JsonFormat::Format(Json::parse(text), use_crlf), text); // saving again changes nothing
        }
    }
}

TEST_F(EditorOutputTests, SavedScenesAndPrefabsLoadInTheGame)
{
    std::vector<fs::path> const scene_files = ProjectFiles::ListFiles("data/scenes", ".json");
    ASSERT_FALSE(scene_files.empty());
    for (fs::path const& scene_file : scene_files)
    {
        SCOPED_TRACE(scene_file.generic_string());
        TestLevel    level;
        SceneFactory factory;
        level.RegisterComponents(factory);
        ErrorList errors;

        for (fs::path const& prefab_file : ProjectFiles::ListFiles("data/prefabs", ".json"))
        {
            fs::path const saved = TempFolder() / "prefabs" / prefab_file;
            ASSERT_TRUE(ProjectFiles::WriteText(saved, JsonFormat::Format(ReadDocument("data/prefabs" / prefab_file), true)));
            std::optional<nlohmann::json> prefab = SceneSerializer::ReadFile(saved.generic_string(), errors);
            ASSERT_TRUE(prefab.has_value()) << JoinErrors(errors);
            factory.AddPrefab(prefab_file.stem().generic_string(), *std::move(prefab));
        }

        Json document = ReadDocument("data/scenes" / scene_file);
        document["gameobjects"].push_back(Json::parse(R"({ "prefab": "player", "transform": { "position": [1.35, -2.5] } })"));
        fs::path const saved = TempFolder() / "scenes" / scene_file;
        ASSERT_TRUE(ProjectFiles::WriteText(saved, JsonFormat::Format(document, true)));

        std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(saved.generic_string(), errors);
        ASSERT_TRUE(json.has_value()) << JoinErrors(errors);
        EXPECT_TRUE(factory.BuildScene(level.World, *json, errors)) << JoinErrors(errors);
        ASSERT_EQ(level.World.GetGameObjects().size(), document["gameobjects"].size());
        EXPECT_EQ(level.World.GetGameObjects().back().GetTransform().GetPosition(), (Vector2{ 1.35f, -2.5f }));
    }
}

TEST_F(EditorOutputTests, SavedSettingsAndDifficultiesLoadInTheGame)
{
    for (fs::path const& file : ProjectFiles::ListFiles("data/settings", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        fs::path const saved = TempFolder() / file;
        ASSERT_TRUE(ProjectFiles::WriteText(saved, JsonFormat::Format(ReadDocument("data/settings" / file), false)));
        ErrorList                           errors;
        std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(saved.generic_string(), errors);
        GameSettings                        settings;
        ASSERT_TRUE(json.has_value()) << JoinErrors(errors);
        EXPECT_TRUE(settings.Deserialize(*json, "settings", errors)) << JoinErrors(errors);
        EXPECT_FALSE(settings.SaveFile.empty());
    }
    for (fs::path const& file : ProjectFiles::ListFiles("data/difficulty", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        fs::path const saved = TempFolder() / file;
        ASSERT_TRUE(ProjectFiles::WriteText(saved, JsonFormat::Format(ReadDocument("data/difficulty" / file), false)));
        DifficultySettings before;
        DifficultySettings after;
        ASSERT_TRUE(LoadDifficulty(("data/difficulty" / file).generic_string(), before));
        ASSERT_TRUE(LoadDifficulty(saved.generic_string(), after));
        EXPECT_FLOAT_EQ(after.speedMultiplier, before.speedMultiplier);
        EXPECT_FLOAT_EQ(after.alertThresholdMultiplier, before.alertThresholdMultiplier);
        EXPECT_FLOAT_EQ(after.lostTimeMultiplier, before.lostTimeMultiplier);
    }
}

TEST_F(EditorOutputTests, SavedTileMapsLoadInTheGame)
{
    std::vector<fs::path> const files = ProjectFiles::ListFiles("tilemaps", ".csv");
    ASSERT_FALSE(files.empty());
    for (fs::path const& file : files)
    {
        SCOPED_TRACE(file.generic_string());
        std::optional<std::string> const text = ProjectFiles::ReadText("tilemaps" / file);
        ASSERT_TRUE(text.has_value());
        std::vector<int> tiles;
        glm::ivec2       size{ 0 };
        ASSERT_TRUE(TileMapCsv::Parse(*text, tiles, size));
        tiles[1] = 7; // paint one tile

        for (bool const use_crlf : { false, true })
        {
            fs::path const saved = TempFolder() / file;
            ASSERT_TRUE(ProjectFiles::WriteText(saved, TileMapCsv::Format(tiles, size, use_crlf)));
            std::optional<std::string> const saved_text = ProjectFiles::ReadText(saved);
            ASSERT_TRUE(saved_text.has_value());
            std::optional<TileMapData> const data = TileMapParser::ParseCSV(*saved_text, saved.generic_string());
            ASSERT_TRUE(data.has_value());
            EXPECT_EQ(data->width, size.x);
            EXPECT_EQ(data->height, size.y);
            EXPECT_EQ(data->cells, tiles);
        }
    }
}

TEST_F(EditorOutputTests, TileMapWithUnevenRowsIsRejected)
{
    std::vector<int> tiles;
    glm::ivec2       size{ 0 };
    EXPECT_FALSE(TileMapCsv::Parse("1,2,3\n4,5\n", tiles, size));
}

TEST_F(EditorOutputTests, SavedGameLoadsBackTheSame)
{
    TestLevel    level;
    SceneFactory factory;
    level.RegisterComponents(factory);
    ErrorList errors;
    ASSERT_TRUE(factory.LoadScene(level.World, "game_scene.json", errors)) << JoinErrors(errors);

    nlohmann::json const saved = GameSave::Save(level.World, level.Player, level.Enemies, Difficulty::Hard);
    std::string const    path  = (TempFolder() / "savegame.json").generic_string();
    ASSERT_TRUE(SceneSerializer::WriteFile(saved, path, errors)) << JoinErrors(errors);

    std::optional<nlohmann::json> const read = SceneSerializer::ReadFile(path, errors);
    ASSERT_TRUE(read.has_value()) << JoinErrors(errors);
    Scene              loaded;
    GameObject*        player = nullptr;
    std::vector<Enemy> enemies;
    Difficulty         difficulty = Difficulty::Easy;
    ASSERT_TRUE(GameSave::Load(loaded, *read, player, enemies, difficulty, errors)) << JoinErrors(errors);
    EXPECT_EQ(difficulty, Difficulty::Hard);
    EXPECT_EQ(enemies.size(), level.Enemies.size());
    EXPECT_EQ(GameSave::Save(loaded, player, enemies, difficulty), saved);
}
#endif // ENGINE_DEVTOOLS
