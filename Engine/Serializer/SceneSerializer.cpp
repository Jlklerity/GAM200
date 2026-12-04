#include "Serializer/SceneSerializer.hpp"
#include "Components/Scene.hpp"
#include <fstream>
#include <sstream>
#include <unordered_map>
#include "Logging/Logger.hpp"
#include "Logging/ScopedTimer.hpp"

nlohmann::json SceneSerializer::Save(Scene const& scene)
{
    nlohmann::json gameobjects = nlohmann::json::array();
    for (GameObject const& gameobject : scene.GetGameObjects())
    {
        gameobject.Serialize(gameobjects.emplace_back());
    }
    return {{"version", Version}, {"gameobjects", std::move(gameobjects)}};
}

bool SceneSerializer::SaveToFile(Scene const& scene, std::string const& path, ErrorList& errors)
{
    return WriteFile(Save(scene), path, errors);
}

bool SceneSerializer::WriteFile(nlohmann::json const& json, std::string const& path, ErrorList& errors)
{
    std::ofstream file{ path, std::ios::binary | std::ios::trunc };
    if (file)
    {
        file << json.dump(4) << '\n';
    }
    if (!file)
    {
        errors.push_back(path + ": cannot write file");
        LOG_ERROR(LogCategory::Serialization, "SceneSerializer::WriteFile: " + errors.back());
        return false;
    }
    return true;
}

std::optional<nlohmann::json> SceneSerializer::ReadFile(std::string const& path, ErrorList& errors)
{
    std::ifstream const file{ path, std::ios::binary };
    if (!file)
    {
        errors.push_back(path + ": cannot open file");
        LOG_ERROR(LogCategory::Serialization, "SceneSerializer::ReadFile: " + errors.back());
        return std::nullopt;
    }
    std::stringstream text;
    text << file.rdbuf();

    try
    {
        return nlohmann::json::parse(text.str());
    }
    catch (nlohmann::json::parse_error const& error)
    {
        // what() already says where: "parse error at line 3, column 12: ..."
        errors.push_back(path + ": not valid JSON: " + error.what());
        LOG_ERROR(LogCategory::Serialization, "SceneSerializer::ReadFile: " + errors.back());
        return std::nullopt;
    }
}

bool SceneSerializer::Load(Scene& scene, nlohmann::json const& json, ErrorList& errors,
                           TextureLoader const& load_texture)
{
    std::size_t const before = errors.size();
    auto const        log_new_errors = [&]
    {
        for (std::size_t i = before; i < errors.size(); ++i)
        {
            LOG_ERROR(LogCategory::Serialization, "SceneSerializer::Load: " + errors[i]);
        }
        return errors.size() == before;
    };

    // The version comes first: a file in another format has other keys, and saying its version is
    // wrong is clearer than listing them as unknown.
    if (auto const version = json.find("version"); version != json.end() && *version != Version)
    {
        errors.push_back("scene.version: expected " + std::to_string(Version) + ", got " + version->dump());
        return log_new_errors();
    }
    // "game" belongs to the game (see the header), so it is allowed but not read here.
    if (!JsonUtils::CheckKeys(json, { "version", "gameobjects", "game" }, "scene", errors))
    {
        return log_new_errors();
    }
    auto const gameobjects = json.find("gameobjects");
    if (gameobjects == json.end() || !gameobjects->is_array())
    {
        errors.push_back("scene.gameobjects: expected an array of gameobjects");
        return log_new_errors();
    }

    // Load each image once, so gameobjects that shared a texture when saved share it again.
    std::unordered_map<std::string, TexturePtr> loaded;
    TextureLoader const shared = [&](std::string const& name)
    {
        auto [it, isNew] = loaded.try_emplace(name);
        if (isNew)
        {
            it->second = load_texture(name);
        }
        return it->second;
    };

    for (std::size_t i = 0; i < gameobjects->size(); ++i)
    {
        GameObject read{ nullptr, Vector2{ 0.0f } };
        if (read.Deserialize((*gameobjects)[i], "gameobjects[" + std::to_string(i) + "]", errors, shared))
        {
            scene.CreateGameObject(nullptr, Vector2{ 0.0f }) = std::move(read);
        }
    }
    return log_new_errors();
}

bool SceneSerializer::LoadFromFile(Scene& scene, std::string const& path, ErrorList& errors,
                                   TextureLoader const& load_texture)
{
    PROFILE_SCOPE("SceneSerializer::LoadFromFile");
    std::optional<nlohmann::json> const json = ReadFile(path, errors);
    
    if (!json)
    {
        return false;
    }

    if (!Load(scene, *json, errors, load_texture))
    {
        LOG_ERROR(LogCategory::Serialization, "SceneSerializer::LoadFromFile: '" + path + "' loaded with errors.");
        return false;
    }

    LOG_INFO(LogCategory::Serialization, "SceneSerializer::LoadFromFile: loaded '" + path + "' (" + std::to_string(scene.GetGameObjects().size()) +
             " gameobjects)");

    return true;
}
