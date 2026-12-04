/**
 * @file  Font.hpp
 * @author Jeremy Lim
 * @brief Font: every letter of a font file drawn into one texture, and where each letter is in it.
 */
#pragma once
#include "Core/Vector.hpp"
#include "Renderer/Texture/Texture.hpp"
#include <array>

class Font;
using FontPtr = std::shared_ptr<Font>;

class Font
{
public:
    [[nodiscard]] static FontPtr Load(std::string const& file_name);

    Font(Font const&)            = delete;
    Font& operator=(Font const&) = delete;

private:
    friend class TextObject;
    Font()                               = default;

    static constexpr int AtlasPixelSize = 32;
    static constexpr char FirstChar      = ' ';
    static constexpr char LastChar       = '~';
    static constexpr int  GlyphCount     = LastChar - FirstChar + 1;


    struct Glyph
    {
        Vector2 uvMin{0.0f};    // the letter's bottom-left corner in the texture, in UVs
        Vector2 uvMax{0.0f};    // and its top-right corner
        Vector2 size{0.0f};     // width and height of the letter's image; 0 for a space
        Vector2 bearing{0.0f};  // from the pen on the baseline to the image's top-left corner (y up)
        float   advance = 0.0f; // how far the pen moves right after this letter
    };

    [[nodiscard]] constexpr TexturePtr const& GetAtlas() const noexcept
    { 
        return m_atlas;
    }

    [[nodiscard]] Glyph const& GetGlyph(char c) const noexcept;

    [[nodiscard]] constexpr float GetLineHeight() const noexcept
    {
        return m_lineHeight; 
    }

    [[nodiscard]] constexpr float GetAscender() const noexcept 
    {
        return m_ascender; 
    }

    TexturePtr m_atlas;
    std::array<Glyph, GlyphCount> m_glyphs{};
    float                         m_lineHeight = 0.0f;
    float                         m_ascender   = 0.0f;

};
