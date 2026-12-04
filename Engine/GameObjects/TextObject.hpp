#pragma once
#include "Renderer/Text/Font.hpp"
#include "Components/Transform.hpp"
#include "Components/TextRenderer.hpp"
#include "Renderer/Material/Material.hpp" 
#include <string>

class TextObject
{
public:
    TextObject(FontPtr font, std::string text, Vector2 position, float font_size = 1.0f,
               SortingLayer layer = SortingLayer::Objects);

    TextObject(TextObject const&)            = delete;
    TextObject& operator=(TextObject const&) = delete;

    [[nodiscard]] constexpr Transform2D& Transform() noexcept 
    {
        return m_transform;
    }

    // What the text says, its font, size and visibility.
    [[nodiscard]] constexpr TextRenderer& Text() noexcept 
    { 
        return m_text; 
    }   

    void EditText(std::string newtext) noexcept 
    { 
        m_text.text = std::move(newtext);
    }

private:
    friend class Application;

    void Submit() const;

    MaterialPtr  m_material;
    Transform2D  m_transform;
    TextRenderer m_text;
};