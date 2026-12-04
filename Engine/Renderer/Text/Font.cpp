#include "Font.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "ft2build.h"
#include FT_FREETYPE_H
#include <algorithm>
#include <cstdint>
#include <vector>

namespace
{
    struct LetterImage
    {
        int Width = 0;
        int Height = 0;
        std::vector<std::uint8_t> Alpha;

    };

    // Close FreeType's library and font face on every way out of Load, including early returns.
    struct LibraryDeleter
    {
        void operator()(FT_Library library) const noexcept 
        {
            FT_Done_FreeType(library);
        }
    };

    struct FaceDeleter
    {
        void operator()(FT_Face face) const noexcept 
        {
            FT_Done_Face(face);
        }
    };

    // One letter as FreeType draws it: coverage from 0 (empty) to 255 (solid), top row first.

    LetterImage CopyBitMap(FT_Bitmap const& bitmap)
    { 
        LetterImage image;
        image.Width = static_cast<int>(bitmap.width);
        image.Height = static_cast<int>(bitmap.rows);
        image.Alpha.resize(static_cast<std::size_t>(image.Width) * static_cast<std::size_t>(image.Height));

        for (int y = 0; y < image.Height; ++y)
        {
            unsigned char const* row = bitmap.buffer + y * bitmap.pitch;
            for (int x = 0; x < image.Width; ++x)
            {
                std::uint8_t value = 0;
                if (bitmap.pixel_mode == FT_PIXEL_MODE_MONO)
                {
                    bool const on = (row[x / 8] & (0x80 >> (x % 8))) != 0; // 1 bit per pixel, leftmost first
                    value         = on ? std::uint8_t{255} : std::uint8_t{0};
                }
                else
                {
                    value = row[x]; // 8-bit grey: 0 to 255 already
                }
                image.Alpha[static_cast<std::size_t>(y * image.Width + x)] = value;
            }
        }
        return image;
    }

}

FontPtr Font::Load(std::string const& file_name)
{
    std::string const path  = FileSystem::FontPath(file_name);
    std::string const bytes = FileSystem::ReadTextFile(path); // logs if the file can't be read
    if (bytes.empty())
    {
        return nullptr;
    }

    FT_Library raw_library = nullptr;
    if (FT_Init_FreeType(&raw_library) != 0)
    {
        LOG_ERROR(LogCategory::Render, "Font::Load: FreeType failed to start");
        return nullptr;
    }
    std::unique_ptr<FT_LibraryRec_, LibraryDeleter> const library{raw_library};

    // FreeType reads the font from `bytes`, which stays alive until the face is closed below.
    FT_Face raw_face = nullptr;
    if (FT_New_Memory_Face(raw_library, reinterpret_cast<FT_Byte const*>(bytes.data()),
                           static_cast<FT_Long>(bytes.size()), 0, &raw_face) != 0)
    {
        LOG_ERROR(LogCategory::Serialization, "Font::Load: '" + path + "' is not a font FreeType can read");
        return nullptr;
    }
    std::unique_ptr<FT_FaceRec_, FaceDeleter> const face{raw_face};

    if (FT_Set_Pixel_Sizes(raw_face, 0, AtlasPixelSize) != 0)
    {
        LOG_ERROR(LogCategory::Render, "Font::Load: '" + path + "' can't be drawn at " + std::to_string(AtlasPixelSize) + " pixels");
        return nullptr;
    }

    FontPtr font{new Font()}; // private constructor, so no make_shared

    // 1. Draw every letter with hard pixel edges, and keep the largest size for the atlas grid.
    std::array<LetterImage, GlyphCount> letters{};
    int                                 largest_width  = 0;
    int                                 largest_height = 0;
    for (int i = 0; i < GlyphCount; ++i)
    {
        char const c = static_cast<char>(FirstChar + i);
        if (FT_Load_Char(raw_face, static_cast<FT_ULong>(c), FT_LOAD_RENDER | FT_LOAD_TARGET_MONO) != 0)
        {
            LOG_WARNING(LogCategory::Render, "Font::Load: '" + path + "' can't draw '" + std::string(1, c) + "'; it is left blank");
            continue;
        }
        FT_GlyphSlot const slot              = raw_face->glyph;
        letters[static_cast<std::size_t>(i)] = CopyBitMap(slot->bitmap);

        Glyph& glyph  = font->m_glyphs[static_cast<std::size_t>(i)];
        glyph.size    = Vector2{static_cast<float>(slot->bitmap.width), static_cast<float>(slot->bitmap.rows)};
        glyph.bearing = Vector2{static_cast<float>(slot->bitmap_left), static_cast<float>(slot->bitmap_top)};
        glyph.advance = static_cast<float>(slot->advance.x) / 64.0f; // FreeType counts in 1/64ths of a pixel

        largest_width  = std::max(largest_width, letters[static_cast<std::size_t>(i)].Width);
        largest_height = std::max(largest_height, letters[static_cast<std::size_t>(i)].Height);
    }

    if (largest_width == 0 || largest_height == 0)
    {
        LOG_ERROR(LogCategory::Render, "Font::Load: '" + path + "' has no drawable letters in the range " + std::to_string(FirstChar) +
                  " to " + std::to_string(LastChar));
        return nullptr;
    }

    font->m_lineHeight = static_cast<float>(raw_face->size->metrics.height) / 64.0f;
    font->m_ascender   = static_cast<float>(raw_face->size->metrics.ascender) / 64.0f;

    // 2. Pack the letters into a grid, 16 per row, with 1 empty pixel around each so a neighbour
    //    never shows at a letter's edge. Rows run bottom-up, as Texture::Create expects.
    constexpr int             COLUMNS     = 16;
    int const                 grid_rows    = (GlyphCount + COLUMNS - 1) / COLUMNS;
    int const                 slot_width   = largest_width + 2;
    int const                 slot_height  = largest_height + 2;
    int const                 atlas_width  = COLUMNS * slot_width;
    int const                 atlas_height = grid_rows * slot_height;
    std::size_t const         pixel_count = static_cast<std::size_t>(atlas_width) * static_cast<std::size_t>(atlas_height);
    std::vector<std::uint8_t> pixels(pixel_count * 4, 0); // RGBA, all transparent to start

    for (int i = 0; i < GlyphCount; ++i)
    {
        LetterImage const& letter = letters[static_cast<std::size_t>(i)];
        int const          left   = (i % COLUMNS) * slot_width + 1; // the letter's bottom-left pixel
        int const          bottom = (i / COLUMNS) * slot_height + 1;

        for (int y = 0; y < letter.Height; ++y)
        {
            int const atlas_y = bottom + (letter.Height - 1 - y); // FreeType's top row goes highest
            for (int x = 0; x < letter.Width; ++x)
            {
                std::size_t const at = (static_cast<std::size_t>(atlas_y) * static_cast<std::size_t>(atlas_width) +
                                        static_cast<std::size_t>(left + x)) *
                                       4;
                pixels[at + 0] = 255; // white, so the letter takes its look from the alpha
                pixels[at + 1] = 255;
                pixels[at + 2] = 255;
                pixels[at + 3] = letter.Alpha[static_cast<std::size_t>(y * letter.Width + x)];
            }
        }

        // UVs are the letter's pixel rectangle as fractions of the atlas, like TileSet::GetTileUVRect.
        Vector2 const atlas_size{static_cast<float>(atlas_width), static_cast<float>(atlas_height)};
        Glyph&        glyph = font->m_glyphs[static_cast<std::size_t>(i)];
        glyph.uvMin         = Vector2{static_cast<float>(left), static_cast<float>(bottom)} / atlas_size;
        glyph.uvMax =
            Vector2{static_cast<float>(left + letter.Width), static_cast<float>(bottom + letter.Height)} / atlas_size;
    }

    // 3. Upload. FreeType is closed when this function returns; the font only keeps the texture.
    font->m_atlas = Texture::Create(atlas_width, atlas_height, pixels);
    if (!font->m_atlas)
    {
        LOG_ERROR(LogCategory::Render, "Font::Load: could not create the  " + std::to_string(atlas_width) + "x" +
                  std::to_string(atlas_height) + " atlas for '" + path + "'");
        return nullptr; // Texture::Create has logged why
    }

    LOG_INFO(LogCategory::Render, "Font::Load: loaded '" + path + "' (" + std::to_string(AtlasPixelSize) + "px, atlas " +
             std::to_string(atlas_width) + "x" + std::to_string(atlas_height) + ")");
    return font;
}

Font::Glyph const& Font::GetGlyph(char c) const noexcept
{
    if (c < FirstChar || c > LastChar)
    {
        c = '?';
    }
    return m_glyphs[static_cast<std::size_t>(c - FirstChar)];
}