#include "GameSave.hpp"
#include "DifficultyType.hpp"
#include <optional>
#include <unordered_map>
#include "Logging/ScopedTimer.hpp"

namespace
{
    // Position of `gameobject` in the scene's gameobject list, or nothing if it is not in this scene.
    std::optional<std::size_t> IndexOf(Scene const& scene, GameObject const* gameobject)
    {
        std::deque<GameObject> const& gameobjects = scene.GetGameObjects();
        for (std::size_t i = 0; i < gameobjects.size(); ++i)
        {
            if (&gameobjects[i] == gameobject)
            {
                return i;
            }
        }
        return std::nullopt;
    }

    // What the "game" section says, with every index already checked against the gameobject count.
    struct GameSection
    {
        std::optional<std::size_t> Player;
        std::optional<Difficulty>  DifficultyLevel; // nothing if the save doesn't say
        std::vector<std::pair<std::size_t, nlohmann::json>> Enemies; // gameobject index, enemy values
    };

    // Reads the "game" section, checking each enemy against a stand-in scene built from the same
    // gameobjects, so a bad enemy is found before the real scene is touched.
    std::optional<GameSection> ReadGameSection(nlohmann::json const& json, Scene& validated, ErrorList& errors)
    {
        GameSection section;
        auto const  game = json.find("game");
        if (game == json.end())
        {
            return section; // a plain scene file: no player, no enemies
        }
        if (!JsonUtils::CheckKeys(*game, { "player", "difficulty", "enemies" }, "game", errors))
        {
            return std::nullopt;
        }

        std::size_t const count = validated.GetGameObjects().size();
        bool              ok    = true;
        if (game->contains("difficulty"))
        {
            Difficulty difficulty = Difficulty::Easy;
            ok = JsonUtils::ReadEnum(*game, "difficulty", difficulty, DIFFICULTY_NAMES, "game", errors);
            if (ok)
            {
                section.DifficultyLevel = difficulty;
            }
        }
        if (game->contains("player") && !(*game)["player"].is_null())
        {
            std::size_t index = 0;
            bool const read = JsonUtils::ReadIndex(*game, "player", count, index, "game", errors);
            if (read)
            {
                section.Player = index;
            }
            ok = read && ok;
        }

        auto const enemies = game->find("enemies");
        if (enemies != game->end() && !enemies->is_array())
        {
            errors.push_back("game.enemies: expected an array, got " + enemies->dump());
            return std::nullopt;
        }
        for (std::size_t i = 0; enemies != game->end() && i < enemies->size(); ++i)
        {
            std::string const    path  = "game.enemies[" + std::to_string(i) + "]";
            nlohmann::json const& entry = (*enemies)[i];
            if (!JsonUtils::CheckKeys(entry, { "gameobject", "enemy" }, path, errors))
            {
                ok = false;
                continue;
            }
            if (!entry.contains("gameobject"))
            {
                errors.push_back(path + ": missing 'gameobject'");
                ok = false;
                continue;
            }
            std::size_t index = 0;
            if (!JsonUtils::ReadIndex(entry, "gameobject", count, index, path, errors))
            {
                ok = false;
                continue;
            }
            nlohmann::json const values = entry.value("enemy", nlohmann::json::object());
            Enemy                check{ validated.GetGameObjects(index) };
            if (!check.Deserialize(values, path + ".enemy", errors))
            {
                ok = false;
                continue;
            }
            section.Enemies.emplace_back(index, values);
        }
        return ok ? std::optional{ std::move(section) } : std::nullopt;
    }
}

nlohmann::json GameSave::Save(Scene const& scene, GameObject const* player, std::vector<Enemy> const& enemies,
                              Difficulty difficulty)
{
    nlohmann::json json = SceneSerializer::Save(scene);
    nlohmann::json game = { { "player", nullptr },
                            { "difficulty", JsonUtils::NameOf(difficulty, DIFFICULTY_NAMES) },
                            { "enemies", nlohmann::json::array() } };

    if (player != nullptr && !IndexOf(scene, player))
    {
        LOG_ERROR(LogCategory::Serialization, "GameSave::Save: the player's gameobject is not in the scene, the player is not saved.");
    }

    if (std::optional<std::size_t> const index = IndexOf(scene, player))
    {
        game["player"] = *index;
    }
    for (Enemy const& enemy : enemies)
    {
        std::optional<std::size_t> const index = IndexOf(scene, &enemy.GetGameObject());
        if (!index)
        {
            LOG_ERROR(LogCategory::Serialization, "GameSave::Save: an enemy's gameobject is not in the scene; that enemy is not saved");
            continue;
        }
        nlohmann::json& entry = game["enemies"].emplace_back();
        entry["gameobject"]       = *index;
        enemy.Serialize(entry["enemy"]);
    }
    json["game"] = std::move(game);
    return json;
}

bool GameSave::Load(Scene& scene, nlohmann::json const& json, GameObject*& player, std::vector<Enemy>& enemies,
                    Difficulty& difficulty, ErrorList& errors, TextureLoader const& load_texture)
{
    PROFILE_SCOPE("GameSave::Load");
    // Each image is loaded once and used by both passes below. The check pass needs the real images,
    // because a texture that can't be loaded is an error, and it must be found before the scene is
    // touched.
    std::unordered_map<std::string, TexturePtr> textures;
    TextureLoader const                         load_once = [&](std::string const& name)
    {
        auto [it, isNew] = textures.try_emplace(name);
        if (isNew)
        {
            it->second = load_texture(name);
        }
        return it->second;
    };

    // Check everything on a stand-in scene first.
    Scene validated;
    if (!SceneSerializer::Load(validated, json, errors, load_once))
    {
        return false;
    }
    std::size_t const                before  = errors.size();
    std::optional<GameSection> const section = ReadGameSection(json, validated, errors);
    if (!section)
    {
        for (std::size_t i = before; i < errors.size(); ++i)
        {
            LOG_ERROR(LogCategory::Serialization, "GameSave::Load: " + errors[i]);
        }
        return false;
    }

    // Everything is valid, so replace the real scene. GameObjects come back in the same order, so the
    // checked indices point at the same GameObjects.
    enemies.clear();
    player = nullptr;
    scene.DestroyAllGameObjects();
    if (!SceneSerializer::Load(scene, json, errors, load_once))
    {
        LOG_WARNING(LogCategory::Serialization, "GameSave::Load: the scene loaded with errors, the game section is still applied.");
    }

    if (section->Player)
    {
        player = &scene.GetGameObjects(*section->Player);
    }
    if (section->DifficultyLevel)
    {
        difficulty = *section->DifficultyLevel;
    }
    for (auto const& [index, values] : section->Enemies)
    {
        Enemy& enemy = enemies.emplace_back(scene.GetGameObjects(index));
        if (!enemy.Deserialize(values, "game.enemies", errors)) // already checked, so it should not fail
        {
            LOG_ERROR(LogCategory::Serialization, "GameSave::Load: enemy on gameobject " + std::to_string(index) +
                      " failed to load after validation passed, this is a bug");
        }
    }

    LOG_INFO(LogCategory::Serialization, "GameSave::Load: loaded " + std::to_string(scene.GetGameObjects().size()) + " gameobjects. " +
             std::to_string(enemies.size()) + " enemies" + (player ? ", with a player" : ", no player"));
    return true;
}
