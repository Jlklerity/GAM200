/**
 * @file  TestSupport.hpp
 * @author Teo Zijie
 * @brief Fixtures and helpers shared by the tests that read game files or need a tile map.
 */
#pragma once
#include "Enemy.hpp"
#include "EnemyPlacement.hpp"
#include "Engine.hpp"
#include "Item.hpp"
#include "Serializer/SceneFactory.hpp"
#include <filesystem>
#include <gtest/gtest.h>
#include <string>
#include <vector>

// Makes the GL calls that load and free textures do nothing, so Texture::Load reads and decodes the
// real image files without a window.
void StubTextureGl();

// Every error on its own line, for failure messages.
[[nodiscard]] std::string JoinErrors(ErrorList const& errors);

// Runs a test in the project's root folder, so data/ and images/ are the real files and not copies.
class ProjectFilesTest : public ::testing::Test
{
protected:
    void SetUp() override;
    void TearDown() override;

    // An empty folder for this test's own files, deleted afterwards.
    [[nodiscard]] std::filesystem::path const& TempFolder() const noexcept { return m_temp; }

private:
    std::filesystem::path m_previous;
    std::filesystem::path m_temp;
};

// A level and the parts GameScene keeps outside the scene, with the same components registered.
struct TestLevel
{
    Scene                     World;
    GameObject*               Player = nullptr;
    std::vector<Enemy>        Enemies;
    std::vector<Item>         Items;
    std::vector<PendingGuard> Guards;

    // Adds the game's components to `factory`; they create their parts in this level.
    void RegisterComponents(SceneFactory& factory);
};

// Gives a test a tile map written as CSV text: 0 is floor, 1 is a wall, 2 is interactable and -1 is a
// hole. Cells are 1 x 1 and the last line is row y = 0, so the centre of cell (x, y) is (x + 0.5, y + 0.5).
class TileMapTest : public ::testing::Test
{
protected:
    void TearDown() override;

    // Adds the map, and makes it the one that line of sight is checked against.
    TileMapObject& MakeMap(std::string const& csv_text);

    [[nodiscard]] static Vector2 Center(int x, int y);

    Scene World;

private:
    std::filesystem::path m_csv;
};
