#include "GameObjects/TextObject.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Renderer/Material/Material.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

TextObject::TextObject(FontPtr font, std::string text, Vector2 position, float font_size, SortingLayer layer)
    : m_text{ .font = std::move(font), .text = std::move(text), .fontSize = font_size, .layer = layer }
{
    if (!m_text.font)
    {
        LOG_WARNING(LogCategory::Render, "TextObject: created without a font, the text '" + m_text.text + "' will not be drawn");
    }
    else if (m_text.font->GetAtlas())
    {
        m_material = std::make_shared<Material>();
        m_material->SetDiffuseTexture(m_text.font->GetAtlas());
    }
    if (font_size <= 0.0f)
    {
        LOG_WARNING(LogCategory::Render, "TextObject: fontSize must be greater than 0, currently " + std::to_string(font_size));
    }
    m_transform.SetPosition(position);
}

void TextObject::Submit() const
{ 
    if (!m_text.visible || !m_text.font || m_text.text.empty() || !m_material)
    {
        return;
    }

    Font const& font = *m_text.font;
    if (!font.GetAtlas() || font.GetLineHeight() <= 0.0f)
    {
        return;
    }

    // Measure the text in font pixels: its widest line and how many lines it has.
    float widest = 0.0f;
    float line_width = 0.0f;
    int   line_count = 1;
    for (char const c : m_text.text)
    {
        if (c == '\n')
        {
            widest = std::max(widest, line_width);
            line_width = 0.0f;
            ++line_count;
            continue;
        }
        line_width += font.GetGlyph(c).advance;
    }
    widest = std::max(widest, line_width);

    // Font pixels to world units: one line is fontSize tall. The transform's scale stretches that,
    // and its rotation turns every letter around the text's middle.
    Vector2 const unit = Vector2{m_text.fontSize / font.GetLineHeight()} * m_transform.GetScale();
    float const   rotation = m_transform.GetRotation();
    float const   cosine   = std::cos(rotation);
    float const   sine     = std::sin(rotation);

    Transform2D letter_transform;
    letter_transform.SetRotation(rotation);

    struct LetterState
    {
        MaterialPtr  SpriteMaterial;
        SortingLayer Layer;
        bool         Visible;
        Vector2      UvMin;
        Vector2      UvMax;
    };

    LetterState letter{.SpriteMaterial = m_material, .Layer = m_text.layer, .Visible = true};
    
    // Walk a pen along each line, from the top-left of the text, with the text's middle at (0, 0).
    // Lines start at the left edge, and each one's baseline sits ascender below its top.

    float const left = -widest * 0.5f;
    float       pen_x = left;
    float       baseline = static_cast<float>(line_count) * font.GetLineHeight() * 0.5f - font.GetAscender();
    for (char const c : m_text.text)
    {
        if (c == '\n')
        {
            pen_x = left;
            baseline -= font.GetLineHeight();
            continue;
        }

        Font::Glyph const& glyph = font.GetGlyph(c);
        if (glyph.size.x > 0.0f && glyph.size.y > 0.0f)
        {
            Vector2 const middle{pen_x + glyph.bearing.x + glyph.size.x * 0.5f,
                                 baseline + glyph.bearing.y - glyph.size.y * 0.5f};
            Vector2 const local = middle * unit;
            Vector2 const turned{local.x * cosine - local.y * sine, local.x * sine + local.y * cosine};

            letter_transform.SetPosition(m_transform.GetPosition() + turned);
            letter_transform.SetScale(glyph.size * unit);
            letter.UvMin = glyph.uvMin;
            letter.UvMax = glyph.uvMax;
            Renderer2D::Submit(letter_transform, letter);
        }
        pen_x += glyph.advance;
    }
}