#pragma once
#include "Core/Pch.hpp"
#include "Core/Vector.hpp"
#include "Renderer/Texture/Texture.hpp"
#include <memory>

class Material;
using MaterialPtr = std::shared_ptr<Material>;

class Material
{
public:
    Material() = default;
    ~Material() = default;

    static MaterialPtr Load(std::string const& file_path);

    void SetDiffuseTexture(TexturePtr texture) noexcept 
    {
        m_diffuseTexture = texture;
    }

    [[nodiscard]] TexturePtr GetDiffuseTexture() const noexcept 
    { 
        return m_diffuseTexture; 
    }

    void SetNormalTexture(TexturePtr texture) noexcept 
    {
        m_normalTexture = texture; 
    }

    [[nodiscard]] TexturePtr GetNormalTexture() const noexcept 
    {
        return m_normalTexture; 
    }

    constexpr void SetShader(GLuint shaderprogram) noexcept
    {
        m_shaderprogram = shaderprogram;
    }

    [[nodiscard]] constexpr GLuint GetShader() const noexcept 
    { 
        return m_shaderprogram;
    }

    void SetAmbient(Vector3 ambient) noexcept 
    {
        m_ambient = ambient;
    }

    [[nodiscard]] Vector3 GetAmbient() const noexcept 
    {
        return m_ambient;
    }

    void SetDiffuse(Vector3 diffuse) noexcept 
    {
        m_diffuse = diffuse; 
    }

    [[nodiscard]] Vector3 GetDiffuse() const noexcept 
    {
        return m_diffuse; 
    }

    void SetSpecular(Vector3 specular) noexcept 
    {
        m_specular = specular; 
    }

    [[nodiscard]] Vector3 GetSpecular() const noexcept 
    { 
        return m_specular; 
    }

    constexpr void SetShininess(float shininess) noexcept 
    {
        m_shininess = shininess;
    }

    [[nodiscard]] constexpr float GetShininess() const noexcept 
    {
        return m_shininess; 
    }

    void Bind() const;

private: 
    
    GLuint     m_shaderprogram  = 0;
    TexturePtr m_diffuseTexture = nullptr;
    TexturePtr m_normalTexture  = nullptr;

    // Defaults for every material that is not given its own values.
    Vector3 m_ambient{1.0f};
    Vector3 m_diffuse{1.0f};
    Vector3 m_specular{0.5f};
    float   m_shininess = 32.0f;
};

