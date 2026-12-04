/**
 * @file  DataFileTests.cpp
 * @author Teo Zijie
 * @brief Loads and validates every file in data/ and tilemaps/, and the sound list, with the game's own loaders.
 */
#include "Core/TileSystem/TileMapParser.hpp"
#include "GameSettings.hpp"
#include "Serializer/SceneSerializer.hpp"
#include "TestSupport.hpp"
#include <algorithm>
#include <fstream>
#include <set>

namespace
{
    namespace fs = std::filesystem; // NOLINT(readability-identifier-naming) - The usual short name.

    using DataFileTests = ProjectFilesTest;

    // Every file in `folder` (and below) with this extension, sorted.
    std::vector<fs::path> FilesIn(fs::path const& folder, std::string const& extension)
    {
        std::vector<fs::path> files;
        for (fs::directory_entry const& entry : fs::recursive_directory_iterator(folder))
        {
            if (entry.is_regular_file() && entry.path().extension() == extension)
            {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        EXPECT_FALSE(files.empty()) << "no " << extension << " files in " << folder;
        return files;
    }

    nlohmann::json ReadJson(fs::path const& path)
    {
        ErrorList                           errors;
        std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(path.generic_string(), errors);
        EXPECT_TRUE(json.has_value()) << JoinErrors(errors);
        return json.value_or(nlohmann::json::object());
    }

    // The tile maps must have tiles: a missing or broken CSV leaves an empty map without an error.
    void ExpectTilesLoaded(Scene const& scene)
    {
        for (TileMapObject const& map : scene.GetTileMaps())
        {
            EXPECT_GT(map.Map().GetSize().x, 0);
            EXPECT_GT(map.Map().GetSize().y, 0);
        }
    }
}

TEST_F(DataFileTests, EveryFileIsInAFolderThatIsTested)
{
    std::set<std::string> const tested{ "difficulty", "prefabs", "scenes", "settings" };
    for (fs::directory_entry const& entry : fs::recursive_directory_iterator("data"))
    {
        if (entry.is_regular_file())
        {
            fs::path const    relative = entry.path().lexically_relative("data");
            std::string const folder   = relative.begin()->generic_string();
            EXPECT_TRUE(tested.contains(folder) && relative.extension() == ".json")
                << entry.path() << " is not loaded by any test: add one here.";
        }
    }
}

TEST_F(DataFileTests, EverySceneLoads)
{
    for (fs::path const& file : FilesIn("data/scenes", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        TestLevel    level;
        SceneFactory factory;
        level.RegisterComponents(factory);
        ErrorList errors;
        EXPECT_TRUE(factory.LoadScene(level.World, file.lexically_relative("data/scenes").generic_string(), errors))
            << JoinErrors(errors);

        // Everything the file places is really there.
        nlohmann::json const json  = ReadJson(file);
        auto const           count = [&](char const* key) { return json.value(key, nlohmann::json::array()).size(); };
        EXPECT_EQ(level.World.GetTileMaps().size(), count("tilemaps"));
        EXPECT_EQ(level.World.GetGameObjects().size(), count("gameobjects"));
        EXPECT_EQ(level.World.GetLights().size(), count("lights"));
        ExpectTilesLoaded(level.World);
    }
}

TEST_F(DataFileTests, EveryGuardHasItsObjectiveAndAFreeCell)
{
    for (fs::path const& file : FilesIn("data/scenes", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        TestLevel    level;
        SceneFactory factory;
        level.RegisterComponents(factory);
        ErrorList errors;
        factory.LoadScene(level.World, file.lexically_relative("data/scenes").generic_string(), errors);

        for (PendingGuard const& guard : level.Guards)
        {
            auto const item = std::find_if(level.Items.begin(), level.Items.end(), [&](Item const& candidate)
                                           { return candidate.GetItemId() == guard.objective; });
            if (item == level.Items.end())
            {
                ADD_FAILURE() << "no item has the guard objective '" << guard.objective << "'";
                continue;
            }
            ASSERT_FALSE(level.World.GetTileMaps().empty());
            Vector2 position = item->GetPosition() + guard.offset;
            EXPECT_TRUE(EnemyPlacer::Place(level.World.GetTileMap(0), position))
                << "guard of '" << guard.objective << "' at " << position.x << ", " << position.y << " is in a wall";
        }
    }
}

TEST_F(DataFileTests, EveryPrefabLoads)
{
    for (fs::path const& file : FilesIn("data/prefabs", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        nlohmann::json const components = ReadJson(file).value("components", nlohmann::json::object());
        char const* list = "gameobjects";
        if (components.contains("tilemap"))
        {
            list = "tilemaps";
        }
        else if (components.contains("light"))
        {
            list = "lights";
        }

        TestLevel    level;
        SceneFactory factory;
        level.RegisterComponents(factory);
        nlohmann::json instance;
        instance["prefab"] = file.stem().generic_string();
        nlohmann::json scene;
        scene[list].push_back(instance);
        ErrorList errors;
        EXPECT_TRUE(factory.BuildScene(level.World, scene, errors)) << JoinErrors(errors);
        EXPECT_EQ(level.World.GetGameObjects().size() + level.World.GetTileMaps().size() + level.World.GetLights().size(),
                  1u);
        ExpectTilesLoaded(level.World);
    }
}

TEST_F(DataFileTests, EveryTileIsInItsTileSheet)
{
    for (fs::path const& file : FilesIn("data/prefabs", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        nlohmann::json const components = ReadJson(file).value("components", nlohmann::json::object());
        if (!components.contains("tilemap"))
        {
            continue;
        }
        nlohmann::json const&            tilemap = components["tilemap"];
        std::optional<TileMapData> const data    = TileMapParser::LoadCSV(tilemap.value("csv", ""));
        TexturePtr const                 texture = Texture::Load(tilemap.value("texture", ""));
        int const                        size    = tilemap.value("tileSizeInPixels", 0);
        ASSERT_TRUE(data.has_value());
        ASSERT_NE(texture, nullptr);
        ASSERT_GT(size, 0);

        int const tile_count = (texture->GetWidth() / size) * (texture->GetHeight() / size);
        auto const [lowest, highest] = std::minmax_element(data->cells.begin(), data->cells.end());
        EXPECT_GE(*lowest, TileMap::EMPTY_TILE);
        EXPECT_LT(*highest, tile_count);
    }
}

TEST_F(DataFileTests, EveryTileMapParses)
{
    for (fs::path const& file : FilesIn("tilemaps", ".csv"))
    {
        SCOPED_TRACE(file.generic_string());
        std::optional<TileMapData> const data = TileMapParser::LoadCSV(file.lexically_relative("tilemaps").generic_string());
        ASSERT_TRUE(data.has_value());
        EXPECT_EQ(data->cells.size(), static_cast<std::size_t>(data->width) * static_cast<std::size_t>(data->height));
    }
}

TEST_F(DataFileTests, EveryDifficultyLoads)
{
    for (fs::path const& file : FilesIn("data/difficulty", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        DifficultySettings settings;
        ASSERT_TRUE(LoadDifficulty(file.generic_string(), settings));
        EXPECT_GT(settings.speedMultiplier, 0.0f);
        EXPECT_GT(settings.alertThresholdMultiplier, 0.0f);
        EXPECT_GT(settings.lostTimeMultiplier, 0.0f);

        // LoadDifficulty ignores keys it does not know, so a misspelt one is only found here.
        ErrorList            errors;
        nlohmann::json const json = ReadJson(file);
        EXPECT_TRUE(JsonUtils::CheckKeys(json, { "speedMultiplier", "alertThresholdMultiplier", "lostTimeMultiplier" },
                                         file.generic_string(), errors))
            << JoinErrors(errors);
        EXPECT_EQ(json.size(), 3u);
    }
}

TEST_F(DataFileTests, EverySettingsFileLoadsAndItsFilesExist)
{
    for (fs::path const& file : FilesIn("data/settings", ".json"))
    {
        SCOPED_TRACE(file.generic_string());
        GameSettings settings;
        ErrorList    errors;
        ASSERT_TRUE(settings.Load(file.lexically_relative("data/settings").generic_string(), errors))
            << JoinErrors(errors);
        EXPECT_TRUE(fs::is_regular_file(fs::path{ "fonts" } / settings.Font)) << settings.Font;
        for (GameSettings::Sound const& sound : settings.Sounds)
        {
            EXPECT_TRUE(fs::is_regular_file(sound.Path)) << sound.Path;
        }
        EXPECT_TRUE(std::any_of(settings.Sounds.begin(), settings.Sounds.end(), [&](GameSettings::Sound const& sound)
                                { return sound.Name == settings.PlaySoundName; }))
            << settings.PlaySoundName;
    }
}

TEST_F(DataFileTests, EverySoundInTheListExists)
{
    std::ifstream list{ "sounds/soundloadlist.txt" };
    ASSERT_TRUE(list);
    std::string name;
    std::string path;
    int         count = 0;
    while (list >> name >> path)
    {
        EXPECT_TRUE(fs::is_regular_file(path)) << name << ": " << path;
        ++count;
    }
    EXPECT_GT(count, 0);
}
