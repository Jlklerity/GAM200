#include "Serializer/SceneFactory.hpp"
#include "Components/Scene.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Logging/Logger.hpp"
#include "Serializer/LightSerialization.hpp"
#include "Serializer/SceneSerializer.hpp"
#include <utility>
#include <vector>

namespace
{
    constexpr std::array<std::pair<TileType, std::string_view>, 3> TILE_TYPE_NAMES{ {
        { TileType::Floor, "Floor" },
        { TileType::Interactable, "Interactable" },
        { TileType::Collision, "Collision" },
    } };

    // Tile IDs and tile sizes above this are mistakes. TileTypeTable grows to the highest ID it is given.
    constexpr std::size_t MAX_TILE_NUMBER = 65536;

    // Adds "path: missing 'key'" and returns false if `object` has no `key`.
    bool Require(nlohmann::json const& object, char const* key, std::string const& path, ErrorList& errors)
    {
        if (object.contains(key))
        {
            return true;
        }
        errors.push_back(path + ": missing '" + key + "'");
        return false;
    }

    // Reads the "tileTypes" list of a tile map section into `table`.
    bool ReadTileTypes(nlohmann::json const& tilemap, TileTypeTable& table, std::string const& path, ErrorList& errors)
    {
        auto const list = tilemap.find("tileTypes");
        if (list == tilemap.end())
        {
            return true;
        }
        if (!list->is_array())
        {
            errors.push_back(path + ".tileTypes: expected an array, got " + list->dump());
            return false;
        }

        bool ok = true;
        for (std::size_t i = 0; i < list->size(); ++i)
        {
            std::string const     entry_path = path + ".tileTypes[" + std::to_string(i) + "]";
            nlohmann::json const& entry     = (*list)[i];
            // "name" only says what the tile is, for whoever edits the file.
            if (!JsonUtils::CheckKeys(entry, { "id", "type", "name" }, entry_path, errors))
            {
                ok = false;
                continue;
            }
            std::size_t id   = 0;
            TileType    type = TileType::Floor;
            bool const  read = Require(entry, "id", entry_path, errors) && Require(entry, "type", entry_path, errors) &&
                              JsonUtils::ReadIndex(entry, "id", MAX_TILE_NUMBER, id, entry_path, errors) &&
                              JsonUtils::ReadEnum(entry, "type", type, TILE_TYPE_NAMES, entry_path, errors);
            if (read)
            {
                table.SetTileType(static_cast<int>(id), type);
            }
            ok = read && ok;
        }
        return ok;
    }

    // Reads the "shadowTiles" list of a tile map section: the IDs of the tiles that block light.
    bool ReadShadowTiles(nlohmann::json const& tilemap, std::vector<int>& ids, std::string const& path,
                         ErrorList& errors)
    {
        auto const list = tilemap.find("shadowTiles");
        if (list == tilemap.end())
        {
            return true;
        }
        if (!list->is_array())
        {
            errors.push_back(path + ".shadowTiles: expected an array of tile IDs, got " + list->dump());
            return false;
        }

        bool ok = true;
        for (std::size_t i = 0; i < list->size(); ++i)
        {
            nlohmann::json const& entry = (*list)[i];
            if (!entry.is_number_unsigned() || entry.get<std::size_t>() >= MAX_TILE_NUMBER)
            {
                errors.push_back(path + ".shadowTiles[" + std::to_string(i) + "]: expected a tile ID from 0 to " +
                                 std::to_string(MAX_TILE_NUMBER - 1) + ", got " + entry.dump());
                ok = false;
                continue;
            }
            ids.push_back(entry.get<int>());
        }
        return ok;
    }
}

SceneFactory::SceneFactory(TextureLoader load_texture) : m_loadTexture{ std::move(load_texture) } {}

void SceneFactory::RegisterComponent(std::string name, Component component)
{
    m_components.insert_or_assign(std::move(name), std::move(component));
}

void SceneFactory::AddPrefab(std::string name, nlohmann::json prefab)
{
    m_prefabs.insert_or_assign(std::move(name), std::move(prefab));
}

bool SceneFactory::LoadScene(Scene& scene, std::string const& file_name, ErrorList& errors)
{
    std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(FileSystem::ScenePath(file_name), errors);
    return json && BuildScene(scene, *json, errors);
}

bool SceneFactory::BuildScene(Scene& scene, nlohmann::json const& json, ErrorList& errors)
{
    std::size_t const before       = errors.size();
    auto const        log_new_errors = [&]
    {
        for (std::size_t i = before; i < errors.size(); ++i)
        {
            LOG_ERROR(LogCategory::Serialization, "SceneFactory::BuildScene: " + errors[i]);
        }
        return errors.size() == before;
    };

    if (!JsonUtils::CheckKeys(json, { "ambientLight", "tilemaps", "gameobjects", "lights" }, "scene", errors))
    {
        return log_new_errors();
    }

    // How bright lit sprites are where no light reaches them, per colour. A missing key keeps the scene's value.
    Vector3 ambient_light = scene.GetAmbientLight();
    if (JsonUtils::ReadVector3(json, "ambientLight", ambient_light, "scene", errors))
    {
        bool const in_range = ambient_light.x >= 0.0f && ambient_light.x <= 1.0f && ambient_light.y >= 0.0f &&
                              ambient_light.y <= 1.0f && ambient_light.z >= 0.0f && ambient_light.z <= 1.0f;
        if (in_range)
        {
            scene.SetAmbientLight(ambient_light);
        }
        else
        {
            errors.push_back("scene.ambientLight: each value must be from 0 to 1, got " + json["ambientLight"].dump());
        }
    }

    auto const for_each_instance = [&](char const* key, auto const& spawn)
    {
        auto const list = json.find(key);
        if (list == json.end())
        {
            return;
        }
        if (!list->is_array())
        {
            errors.push_back(std::string{ "scene." } + key + ": expected an array, got " + list->dump());
            return;
        }
        for (std::size_t i = 0; i < list->size(); ++i)
        {
            spawn((*list)[i], std::string{ key } + "[" + std::to_string(i) + "]");
        }
    };
    for_each_instance("tilemaps", [&](nlohmann::json const& instance, std::string const& path)
                    { SpawnTileMap(scene, instance, path, errors); });
    for_each_instance("gameobjects", [&](nlohmann::json const& instance, std::string const& path)
                    { SpawnGameObject(scene, instance, path, errors); });
    for_each_instance("lights", [&](nlohmann::json const& instance, std::string const& path)
                    { SpawnLight(scene, instance, path, errors); });

    LOG_INFO(LogCategory::Serialization, "SceneFactory::BuildScene: the scene now has " +
             std::to_string(scene.GetGameObjects().size()) + " gameobjects, " +
             std::to_string(scene.GetTileMaps().size()) + " tile maps and " +
             std::to_string(scene.GetLights().size()) + " lights");
    return log_new_errors();
}

bool SceneFactory::SpawnGameObject(Scene& scene, nlohmann::json const& instance, std::string const& path,
                                   ErrorList& errors)
{
    nlohmann::json merged = MergeWithPrefab(instance, path, errors);
    if (merged.is_null())
    {
        return false;
    }

    // Check the game's components first and take them out, leaving what GameObject reads itself.
    std::vector<std::pair<Component const*, nlohmann::json>> added;
    for (auto const& [name, component] : m_components)
    {
        auto const values = merged.find(name);
        if (values == merged.end())
        {
            continue;
        }
        if (!component.validate(*values, path + "." + name, errors))
        {
            return false;
        }
        added.emplace_back(&component, *values);
        merged.erase(values);
    }

    // Read into a stand-in, so a malformed instance adds nothing to the scene.
    GameObject read{ nullptr, Vector2{ 0.0f } };
    if (!read.Deserialize(merged, path, errors, [this](std::string const& name) { return LoadTexture(name); }))
    {
        return false;
    }

    GameObject& gameobject = scene.CreateGameObject(nullptr, Vector2{ 0.0f });
    gameobject             = std::move(read);
    for (auto const& [component, values] : added)
    {
        component->create(gameobject, values);
    }
    return true;
}

bool SceneFactory::SpawnTileMap(Scene& scene, nlohmann::json const& instance, std::string const& path,
                                ErrorList& errors)
{
    nlohmann::json const merged = MergeWithPrefab(instance, path, errors);
    if (merged.is_null() || !JsonUtils::CheckKeys(merged, { "tilemap", "transform" }, path, errors) ||
        !Require(merged, "tilemap", path, errors))
    {
        return false;
    }

    nlohmann::json const& tilemap     = merged["tilemap"];
    std::string const     tilemap_path = path + ".tilemap";
    if (!JsonUtils::CheckKeys(tilemap,
                              { "csv", "texture", "tileSizeInPixels", "cellSize", "tileTypes", "castsShadows",
                                "shadowTiles" },
                              tilemap_path, errors))
    {
        return false;
    }

    std::string   csv;
    std::string   texture_name;
    std::size_t   tile_size = 0;
    float         cell_size = 1.0f;
    TileTypeTable tile_types;
    Transform2D   transform;
    bool          ok = Require(tilemap, "csv", tilemap_path, errors);
    ok = Require(tilemap, "texture", tilemap_path, errors) && ok;
    ok = Require(tilemap, "tileSizeInPixels", tilemap_path, errors) && ok;
    ok = JsonUtils::ReadString(tilemap, "csv", csv, tilemap_path, errors) && ok;
    ok = JsonUtils::ReadString(tilemap, "texture", texture_name, tilemap_path, errors) && ok;
    ok = JsonUtils::ReadIndex(tilemap, "tileSizeInPixels", MAX_TILE_NUMBER, tile_size, tilemap_path, errors) && ok;
    ok = JsonUtils::ReadFloat(tilemap, "cellSize", cell_size, tilemap_path, errors) && ok;
    ok = ReadTileTypes(tilemap, tile_types, tilemap_path, errors) && ok;
    bool             casts_shadows = false;
    std::vector<int> shadow_tiles;
    ok = JsonUtils::ReadBool(tilemap, "castsShadows", casts_shadows, tilemap_path, errors) && ok;
    ok = ReadShadowTiles(tilemap, shadow_tiles, tilemap_path, errors) && ok;
    if (merged.contains("transform"))
    {
        ok = transform.Deserialize(merged["transform"], path + ".transform", errors) && ok;
    }
    if (tilemap.contains("tileSizeInPixels") && ok && tile_size == 0)
    {
        errors.push_back(tilemap_path + ".tileSizeInPixels: must be above 0");
        ok = false;
    }
    if (cell_size <= 0.0f)
    {
        errors.push_back(tilemap_path + ".cellSize: must be above 0");
        ok = false;
    }
    if (!ok)
    {
        return false;
    }

    // The image goes last, so it is only loaded once everything else is known to be fine.
    TexturePtr texture = LoadTexture(texture_name); // logs the reason if it can't be loaded
    if (!texture)
    {
        errors.push_back(tilemap_path + ": texture '" + texture_name + "' could not be loaded.");
        return false;
    }
    MaterialPtr material = std::make_shared<Material>();
    material->SetDiffuseTexture(std::move(texture));

    TileMapObject& created = scene.CreateTileMapObject(csv, std::move(material), static_cast<int>(tile_size),
                                                 transform.GetPosition(), cell_size);
    created.Map().SetTileTypes(std::move(tile_types));
    created.GetShadowCaster().castsShadows = casts_shadows;
    for (int const id : shadow_tiles)
    {
        created.GetShadowCaster().GetShadowTable().SetCastsShadow(id, true);
    }
    return true;
}

bool SceneFactory::SpawnLight(Scene& scene, nlohmann::json const& instance, std::string const& path,
                              ErrorList& errors)
{
    nlohmann::json const merged = MergeWithPrefab(instance, path, errors);
    if (merged.is_null() || !JsonUtils::CheckKeys(merged, { "transform", "light" }, path, errors) ||
        !Require(merged, "light", path, errors))
    {
        return false;
    }

    // Read into stand-ins, so a malformed light adds nothing to the scene.
    Transform2D    transform;
    LightComponent light;
    bool ok = !merged.contains("transform") ||
              transform.Deserialize(merged["transform"], path + ".transform", errors);
    ok = LightSerialization::Deserialize(merged["light"], path + ".light", light, errors) && ok;
    if (!ok)
    {
        return false;
    }

    LightObject& created    = scene.CreateLight(transform.GetPosition());
    created.GetTransform()  = transform;
    created.GetLight()      = light;
    return true;
}

nlohmann::json SceneFactory::MergeWithPrefab(nlohmann::json const& instance, std::string const& path,
                                             ErrorList& errors)
{
    if (!instance.is_object())
    {
        errors.push_back(path + ": expected an object, got " + instance.dump());
        return nullptr;
    }
    std::string name;
    if (!Require(instance, "prefab", path, errors) || !JsonUtils::ReadString(instance, "prefab", name, path, errors))
    {
        return nullptr;
    }
    nlohmann::json const* prefab = FindPrefab(name, errors);
    if (prefab == nullptr)
    {
        errors.push_back(path + ".prefab: '" + name + "' could not be loaded.");
        return nullptr;
    }

    nlohmann::json overrides = instance;
    overrides.erase("prefab");
    nlohmann::json merged = (*prefab)["components"];
    merged.merge_patch(overrides); // nested values are replaced one by one, the rest stay the prefab's
    return merged;
}

nlohmann::json const* SceneFactory::FindPrefab(std::string const& name, ErrorList& errors)
{
    auto found = m_prefabs.find(name);
    if (found == m_prefabs.end())
    {
        std::optional<nlohmann::json> json = SceneSerializer::ReadFile(FileSystem::PrefabPath(name), errors);
        if (!json)
        {
            return nullptr;
        }
        found = m_prefabs.emplace(name, *std::move(json)).first;
    }

    std::string const path = "prefab '" + name + "'";
    if (!JsonUtils::CheckKeys(found->second, { "components" }, path, errors) ||
        !Require(found->second, "components", path, errors))
    {
        return nullptr;
    }
    if (!found->second["components"].is_object())
    {
        errors.push_back(path + ".components: expected an object, got " + found->second["components"].dump());
        return nullptr;
    }
    return &found->second;
}

TexturePtr SceneFactory::LoadTexture(std::string const& name)
{
    auto [it, isNew] = m_textures.try_emplace(name);
    if (isNew)
    {
        it->second = m_loadTexture(name);
    }
    return it->second;
}
