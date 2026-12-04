/**
 * @file  TestSupport.cpp
 * @author Teo Zijie
 * @brief Fixtures and helpers shared by the tests that read game files or need a tile map.
 */
#include "TestSupport.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Core/Platform/Platform.hpp"
#include "Physics/BinaryMap.hpp"
#include <fstream>

// The map line of sight is checked against. The game defines it in AudioTestScene.cpp, which would
// bring the audio library into the tests.
TileMapObject const* B_Map = nullptr; // NOLINT(readability-identifier-naming) - Matches the extern in BinaryMap.hpp.

void StubTextureGl()
{
    glad_glGenTextures = [](GLsizei count, GLuint* names)
    {
        for (GLsizei i = 0; i < count; ++i)
        {
            names[i] = 1;
        }
    };
    glad_glBindTexture    = [](GLenum, GLuint) {};
    glad_glTexParameteri  = [](GLenum, GLenum, GLint) {};
    glad_glTexImage2D     = [](GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, void const*) {};
    glad_glDeleteTextures = [](GLsizei, GLuint const*) {};
}

std::string JoinErrors(ErrorList const& errors)
{
    std::string text;
    for (std::string const& error : errors)
    {
        text += "\n  " + error;
    }
    return text;
}

void ProjectFilesTest::SetUp()
{
    StubTextureGl();
    ::testing::TestInfo const* const info = ::testing::UnitTest::GetInstance()->current_test_info();
    m_previous = std::filesystem::current_path();
    m_temp     = std::filesystem::absolute(std::string{ "temp_" } + info->test_suite_name() + "_" + info->name());
    std::filesystem::remove_all(m_temp);
    std::filesystem::create_directories(m_temp);
    std::filesystem::current_path(TEST_PROJECT_DIR);
}

void ProjectFilesTest::TearDown()
{
    std::filesystem::current_path(m_previous);
    std::filesystem::remove_all(m_temp);
}

void TestLevel::RegisterComponents(SceneFactory& factory)
{
    factory.RegisterComponent(
        "player", { .validate = [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
                    { return JsonUtils::CheckKeys(values, {}, path, errors); },
                    .create = [this](GameObject& gameobject, nlohmann::json const&) { Player = &gameobject; } });
    factory.RegisterComponent(
        "enemy", { .validate =
                       [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
                   {
                       GameObject stand_in{ nullptr, Vector2{ 0.0f } };
                       return Enemy{ stand_in }.Deserialize(values, path, errors);
                   },
                   .create =
                       [this](GameObject& gameobject, nlohmann::json const& values)
                   {
                       ErrorList errors;
                       EXPECT_TRUE(Enemies.emplace_back(gameobject).Deserialize(values, "enemy", errors));
                   } });
    factory.RegisterComponent(
        "item", { .validate =
                      [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
                  {
                      GameObject stand_in{ nullptr, Vector2{ 0.0f } };
                      return Item{ stand_in }.Deserialize(values, path, errors);
                  },
                  .create =
                      [this](GameObject& gameobject, nlohmann::json const& values)
                  {
                      ErrorList errors;
                      EXPECT_TRUE(Items.emplace_back(gameobject).Deserialize(values, "item", errors));
                  } });
    factory.RegisterComponent(
        "guard", { .validate =
                       [](nlohmann::json const& values, std::string const& path, ErrorList& errors)
                   {
                       std::string objective;
                       Vector2     offset{ 0.0f };
                       bool ok = JsonUtils::CheckKeys(values, { "objective", "offset" }, path, errors);
                       ok      = JsonUtils::ReadString(values, "objective", objective, path, errors) && ok;
                       ok      = JsonUtils::ReadVector2(values, "offset", offset, path, errors) && ok;
                       return ok;
                   },
                   .create =
                       [this](GameObject& gameobject, nlohmann::json const& values)
                   {
                       ErrorList    errors;
                       PendingGuard guard;
                       guard.gameobject = &gameobject;
                       guard.haveOffset = values.contains("offset");
                       JsonUtils::ReadString(values, "objective", guard.objective, "guard", errors);
                       JsonUtils::ReadVector2(values, "offset", guard.offset, "guard", errors);
                       Guards.push_back(guard);
                   } });
}

void TileMapTest::TearDown()
{
    B_Map = nullptr;
    if (!m_csv.empty())
    {
        std::filesystem::remove(m_csv);
    }
}

TileMapObject& TileMapTest::MakeMap(std::string const& csv_text)
{
    ::testing::TestInfo const* const info = ::testing::UnitTest::GetInstance()->current_test_info();
    std::string const name = std::string{ "temp_" } + info->test_suite_name() + "_" + info->name() + ".csv";
    m_csv = FileSystem::TileMapPath(name);
    std::filesystem::create_directories(m_csv.parent_path());
    std::ofstream{ m_csv } << csv_text;

    TileMapObject& map = World.CreateTileMapObject(name, nullptr, 32);
    TileTypeTable  types;
    types.SetTileType(1, TileType::Collision);
    types.SetTileType(2, TileType::Interactable);
    map.Map().SetTileTypes(std::move(types));
    B_Map = &map;
    return map;
}

Vector2 TileMapTest::Center(int x, int y)
{
    return Vector2{ static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f };
}
