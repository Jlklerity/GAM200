/**
 * @file  GameObject.hpp
 * @author Jeremy Lim
 * @brief GameObject: an object in the world with a Transform2D and a SpriteRenderer.
 */
#pragma once
#include "Components/Transform.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Components/SpriteRenderer.hpp"
#include "Components/CollisionCore.hpp"
#include "Components/ShadowCaster2D.hpp"

// Something in the world that draws a sprite. Create them with Scene::CreateGameObject.
class GameObject
{
public:
    GameObject(MaterialPtr material, Vector2 position, Vector2 scale = Vector2{1.0f},
           SortingLayer layer = SortingLayer::Objects, ColliderType shape = ColliderType::Rectangle)
        : m_spriterenderer{.SpriteMaterial = std::move(material), .Layer = layer},  
          ColliderShape(shape, true)
    {
        m_transform.SetPosition(position);
        m_transform.SetScale(scale);
    }

    // Queues this GameObject for drawing. Called by the engine every frame.
    void Submit() const
    { 
        Renderer2D::Submit(m_transform, m_spriterenderer);
        Renderer2D::SubmitShadowCaster(m_transform, m_shadowCaster); // does nothing if castsShadows is false
    }

    [[nodiscard]] constexpr Transform2D& GetTransform() noexcept
    {
        return m_transform;
    }

    [[nodiscard]] constexpr Transform2D const& GetTransform() const noexcept
    {
        return m_transform;
    }

    [[nodiscard]] constexpr SpriteRenderer& GetSpriteRenderer() noexcept
    { return 
        m_spriterenderer;
    }

    [[nodiscard]] constexpr SpriteRenderer const& GetSpriteRenderer() const noexcept
    { 
        return m_spriterenderer;
    }

    // The shape that blocks light. Off by default: set GetShadowCaster().castsShadows = true to use it.
    [[nodiscard]] ShadowCaster2D& GetShadowCaster() noexcept
    {
        return m_shadowCaster;
    }

    [[nodiscard]] ShadowCaster2D const& GetShadowCaster() const noexcept
    {
        return m_shadowCaster;
    }

    ColliderComponent& GetCollider() 
    {
        return ColliderShape; 
    }
    
    const ColliderComponent& GetCollider() const 
    {
        return ColliderShape; 
    }

    // Writes { "transform": {...}, "sprite": {...}, "collider": {...} }: each component writes its own part.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes; each component reads its own part. If anything is malformed,
    // adds messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors,
                     TextureLoader const& load_texture = &Texture::Load);

private:
    
    Transform2D    m_transform;
    SpriteRenderer m_spriterenderer;
    ColliderComponent ColliderShape;
    ShadowCaster2D m_shadowCaster{.castsShadows = false};  
};
