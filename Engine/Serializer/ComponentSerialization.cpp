// Serialize/Deserialize for every engine component, kept together in one file. Each component
// still serializes itself (they are member functions, declared in each component's header), but
// all the JSON code lives here. Game components are in Game/GameSerialization.cpp.
#include "Serializer/JsonUtils.hpp"
#include "GameObjects/GameObject.hpp"
#include "Components/Transform.hpp"
#include "Components/SpriteRenderer.hpp"
#include "Serializer/SortingLayerNames.hpp"


namespace
{
    constexpr std::array<std::pair<ColliderType, std::string_view>, 3> COLLIDER_NAMES{{
        {ColliderType::Rectangle, "Rectangle"},
        {ColliderType::Circle, "Circle"},
        {ColliderType::Point, "Point"},
    }};
}

// ---------------------------------------------------------------------------------------------
// Transform2D
// ---------------------------------------------------------------------------------------------

void Transform2D::Serialize(nlohmann::json& out) const
{
    out = { { "position", JsonUtils::ToJson(m_position) },
            { "rotation", m_rotation },
            { "scale", JsonUtils::ToJson(m_scale) },
            { "radius", m_radius } };
}

bool Transform2D::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors)
{
    // Read into a copy, so a half-valid transform changes nothing.
    Transform2D read = *this;
    bool        ok   = JsonUtils::CheckKeys(in, { "position", "rotation", "scale", "radius" }, path, errors);
    if (in.is_object())
    {
        ok = JsonUtils::ReadVector2(in, "position", read.m_position, path, errors) && ok;
        ok = JsonUtils::ReadFloat(in, "rotation", read.m_rotation, path, errors) && ok;
        ok = JsonUtils::ReadVector2(in, "scale", read.m_scale, path, errors) && ok;
        ok = JsonUtils::ReadFloat(in, "radius", read.m_radius, path, errors) && ok;
    }
    if (ok)
    {
        *this = read;
    }
    return ok;
}

// ---------------------------------------------------------------------------------------------
// SpriteRenderer
// ---------------------------------------------------------------------------------------------

void SpriteRenderer::Serialize(nlohmann::json& out) const
{
    nlohmann::json texture_json = nullptr;
    if (SpriteMaterial && SpriteMaterial->GetDiffuseTexture())
    {
        texture_json = SpriteMaterial->GetDiffuseTexture()->GetFileName();
    }

    out = {{"texture", texture_json},
           {"layer", JsonUtils::NameOf(Layer, SORTING_LAYER_NAMES)},
           {"visible", Visible},
           {"uvMin", JsonUtils::ToJson(UvMin)},
           {"uvMax", JsonUtils::ToJson(UvMax)}};
    if (SpriteMaterial && SpriteMaterial->GetDiffuseTexture()) // shine needs a texture, see Deserialize
    {
        out["specular"]  = JsonUtils::ToJson(SpriteMaterial->GetSpecular());
        out["shininess"] = SpriteMaterial->GetShininess();
    }
}

bool SpriteRenderer::Deserialize(nlohmann::json const& in, std::string const& path,
                                 std::vector<std::string>& errors, TextureLoader const& load_texture)
{
    // Read into a copy, so a half-valid sprite changes nothing.
    SpriteRenderer read = *this;
    bool ok = JsonUtils::CheckKeys(in, { "texture", "layer", "visible", "uvMin", "uvMax", "specular", "shininess" },
                                   path, errors);
    if (!in.is_object())
    {
        return false;
    }
    ok = JsonUtils::ReadEnum(in, "layer", read.Layer, SORTING_LAYER_NAMES, path, errors) && ok;
    ok = JsonUtils::ReadBool(in, "visible", read.Visible, path, errors) && ok;
    ok = JsonUtils::ReadVector2(in, "uvMin", read.UvMin, path, errors) && ok;
    ok = JsonUtils::ReadVector2(in, "uvMax", read.UvMax, path, errors) && ok;

    // How shiny the sprite is under lights. Missing keys keep the current material's values.
    Material const current = SpriteMaterial ? *SpriteMaterial : Material{};
    Vector3        specular  = current.GetSpecular();
    float          shininess = current.GetShininess();
    ok = JsonUtils::ReadVector3(in, "specular", specular, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "shininess", shininess, path, errors) && ok;
    bool const has_shine = in.contains("specular") || in.contains("shininess");

    // null = no texture; a name = load it, but only once everything else is known to be valid.
    std::string texture_name;
    bool const  has_texture = in.contains("texture") && !in["texture"].is_null();
    if (has_texture)
    {
        ok = JsonUtils::ReadString(in, "texture", texture_name, path, errors) && ok;
    }
    if (!ok)
    {
        return false;
    }

    if (has_texture)
    {
        TexturePtr const loaded_texture = load_texture(texture_name); // logs the reason if it can't be loaded
        if (!loaded_texture)
        {
            errors.push_back(path + ": texture '" + texture_name + "' could not be loaded.");
            return false;
        }
        read.SpriteMaterial = std::make_shared<Material>();
        read.SpriteMaterial->SetDiffuseTexture(loaded_texture);
    }
    else if (in.contains("texture"))
    {
        read.SpriteMaterial = nullptr;
    }

    if (has_shine)
    {
        if (!read.SpriteMaterial)
        {
            errors.push_back(path + ": 'specular' and 'shininess' need a texture.");
            return false;
        }
        if (read.SpriteMaterial == SpriteMaterial)
        {
            // Materials can be shared (Material::Load caches them), so change a copy.
            read.SpriteMaterial = std::make_shared<Material>(*read.SpriteMaterial);
        }
        read.SpriteMaterial->SetSpecular(specular);
        read.SpriteMaterial->SetShininess(shininess);
    }
    *this = std::move(read);
    return true;
}

// ---------------------------------------------------------------------------------------------
// ColliderComponent
// ---------------------------------------------------------------------------------------------

void ColliderComponent::Serialize(nlohmann::json& out) const
{
    out = { { "type", JsonUtils::NameOf(type, COLLIDER_NAMES) },
            { "enabled", isEnabled },
            { "velocity", JsonUtils::ToJson(velocity) } };
}

bool ColliderComponent::Deserialize(nlohmann::json const& in, std::string const& path,
                                    std::vector<std::string>& errors)
{
    // Read into a copy, so a half-valid collider changes nothing.
    ColliderComponent read = *this;
    bool              ok   = JsonUtils::CheckKeys(in, { "type", "enabled", "velocity" }, path, errors);
    if (in.is_object())
    {
        ok = JsonUtils::ReadEnum(in, "type", read.type, COLLIDER_NAMES, path, errors) && ok;
        ok = JsonUtils::ReadBool(in, "enabled", read.isEnabled, path, errors) && ok;
        ok = JsonUtils::ReadVector2(in, "velocity", read.velocity, path, errors) && ok;
    }
    if (ok)
    {
        *this = read;
    }
    return ok;
}

// ---------------------------------------------------------------------------------------------
// GameObject
// ---------------------------------------------------------------------------------------------

void GameObject::Serialize(nlohmann::json& out) const
{
    out = nlohmann::json::object();
    m_transform.Serialize(out["transform"]);
    m_spriterenderer.Serialize(out["sprite"]);
    ColliderShape.Serialize(out["collider"]);
    out["castsShadows"] = GetShadowCaster().castsShadows;
}

bool GameObject::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors,
                         TextureLoader const& load_texture)
{
    if (!JsonUtils::CheckKeys(in, {"transform", "sprite", "collider", "castsShadows"}, path, errors))
    {
        return false;
    }
    // Whether the GameObject blocks light; a missing key keeps the current value.
    bool casts_shadows = GetShadowCaster().castsShadows;
    if (!JsonUtils::ReadBool(in, "castsShadows", casts_shadows, path, errors))
    {
        return false;
    }

    // Read into copies, so a half-valid GameObject changes nothing. The sprite goes last, so its
    // texture is only loaded once the transform and collider are known to be fine.
    Transform2D transform = m_transform;
    if (in.contains("transform") && !transform.Deserialize(in["transform"], path + ".transform", errors))
    {
        return false;
    }
    ColliderComponent collider = ColliderShape;
    if (in.contains("collider") && !collider.Deserialize(in["collider"], path + ".collider", errors))
    {
        return false;
    }
    SpriteRenderer sprite = m_spriterenderer;
    if (in.contains("sprite") && !sprite.Deserialize(in["sprite"], path + ".sprite", errors, load_texture))
    {
        return false;
    }

    m_transform   = transform;
    ColliderShape = collider;
    m_spriterenderer      = std::move(sprite);
    GetShadowCaster().castsShadows = casts_shadows;
    return true;
}
