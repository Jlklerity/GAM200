#include "Scene.hpp"
#include "Core/TileSystem/TileMapParser.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include <optional>
#include <utility>

GameObject& Scene::CreateGameObject(MaterialPtr material, Vector2 position, Vector2 scale, SortingLayer layer,
                                    ColliderType shape)
{
    return m_gameobjects.emplace_back(std::move(material), position, scale, layer, shape);
}

void Scene::DestroyAllGameObjects() noexcept
{ 
    m_gameobjects.clear();
}

Camera2D& Scene::CreateCamera()
{
    return m_cameras.emplace_back();
}

LightObject& Scene::CreateLight(Vector2 position) 
{
    return m_lights.emplace_back(position);
}

TileMapObject& Scene::CreateTileMapObject(std::string const& csv_file_name, MaterialPtr material, int tile_size_in_pixels,
                                    Vector2 position, float cell_size)
{
    // A missing or broken file has already been logged by LoadCSV; fall back to an empty map.
    std::optional<TileMapData> const loaded = TileMapParser::LoadCSV(csv_file_name);
    TileMapData const                data   = loaded.value_or(TileMapData{});

    TileMapObject& tile_map = m_tileMaps.emplace_back(TileMap{data}, std::move(material), tile_size_in_pixels);
    
    tile_map.Grid().gridcomponent.SetCellSize(Vector2{cell_size, cell_size});
    tile_map.Grid().transformcomponent.SetPosition(position);

    tile_map.WatchFile(csv_file_name); // debug builds reload the map when this CSV is saved
    return tile_map;
}

TextObject& Scene::CreateText(FontPtr const& fontfilename, std::string text, Vector2 position, float font_size,
                              SortingLayer layer)
{
    return m_texts.emplace_back(fontfilename, std::move(text), position, font_size, layer);
}

std::deque<GameObject> const& Scene::GetGameObjects() const noexcept
{
    return m_gameobjects;
}

GameObject& Scene::GetGameObjects(std::size_t index)
{ 
    return m_gameobjects.at(index);
}

std::deque<Camera2D> const& Scene::GetCameras() const noexcept
{
    return m_cameras;
}

std::deque<TileMapObject> const& Scene::GetTileMaps() const noexcept
{
    return m_tileMaps;
}

TileMapObject& Scene::GetTileMap(std::size_t index)
{
    return m_tileMaps.at(index);
}

std::deque<TextObject> const& Scene::GetText() const noexcept
{ 
    return m_texts; 
}

std::deque<LightObject> const& Scene::GetLights() const noexcept 
{ 
    return m_lights; 
}

LightObject& Scene::GetLight(std::size_t index)
{
    return m_lights.at(index);
}

void Scene::SetAmbientLight(Vector3 ambient) noexcept 
{ 
    m_ambient = ambient;
}

Vector3 Scene::GetAmbientLight() const noexcept 
{ 
    return m_ambient; 
}

void Scene::ReloadChangedTileMaps()
{
    for (TileMapObject& tile_map : m_tileMaps)
    {
        tile_map.ReloadIfFileChanged();
    }
}

void Scene::DestroyAll() noexcept
{
    m_gameobjects.clear();
    m_cameras.clear();
    m_tileMaps.clear();
    m_texts.clear();
    m_lights.clear();
}
