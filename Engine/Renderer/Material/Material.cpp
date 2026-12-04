#include "Material.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Logging/Logger.hpp"
#include "Renderer/Shader/Shader.hpp"
#include <nlohmann/json.hpp>
#include <unordered_map>

namespace
{
    std::unordered_map<std::string, MaterialPtr> g_material_cache;
}

MaterialPtr Material::Load(std::string const& file_path)
{
    if (auto it = g_material_cache.find(file_path); it != g_material_cache.end())
    {
        return it->second;
    }

    if (file_path.ends_with(".png") || file_path.ends_with(".jpg") || file_path.ends_with(".jpeg"))
    {
        MaterialPtr material = std::make_shared<Material>();
        material->SetDiffuseTexture(Texture::Load(file_path));

        g_material_cache[file_path] = material; // Cache it
        return material;
    }

    std::string const json_text = FileSystem::ReadTextFile(file_path);
    if (json_text.empty())
    {
        LOG_ERROR(LogCategory::Render, "Material::Load: Failed to read or find " + file_path);
        return nullptr;
    }

    nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(json_text);
    }
    catch (std::exception const& e)
    {
        LOG_ERROR(LogCategory::Render, "Material::Load: JSON parse error in " + file_path + ": " + e.what());
        return nullptr;
    }

    MaterialPtr material = std::make_shared<Material>();

    if (json.contains("diffuse") && json["diffuse"].is_string())
    {
        material->SetDiffuseTexture(Texture::Load(json["diffuse"]));
    }

    if (json.contains("normal") && json["normal"].is_string())
    {
        material->SetNormalTexture(Texture::Load(json["normal"]));
    }

    if (json.contains("vertexShader") && json.contains("fragmentShader") && json["vertexShader"].is_string() &&
        json["fragmentShader"].is_string())
    {
        material->SetShader(Shader::LoadProgram(FileSystem::ShaderPath(json["vertexShader"]),
                                                FileSystem::ShaderPath(json["fragmentShader"])));
    }

    if (json.contains("shininess") && json["shininess"].is_number())
    {
        material->SetShininess(json["shininess"].get<float>());
    }

    g_material_cache[file_path] = material;
    return material;
}