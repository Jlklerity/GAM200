/**
 * @file  SpriteBatch.hpp
 * @author Jeremy Lim
 * @brief Collects quads into a batch of vertices for Renderer2D to draw. No GL calls.
 */
#pragma once
#include "Core/Pch.hpp"
#include "Renderer/Material/Material.hpp"
#include <array>
#include <span>

// One corner of a quad as the sprite shader receives it.
// The attribute locations in shaders/vertexshader.glsl follow the order of these fields.
struct BatchVertex
{
    glm::vec2 position{ 0.0f }; // world space: model matrix already applied
    glm::vec2 uv{ 0.0f };
    float     texIndex = 0.0f;  // which texture slot to sample
};

// One sprite waiting to be drawn: a unit quad placed by `model`, showing `texture`.
struct QuadCommand
{
    glm::mat4 model{ 1.0f };
    MaterialPtr material = nullptr;
    glm::vec2 uvMin{0.0f, 0.0f}; // part of the texture to show: bottom-left corner
    glm::vec2 uvMax{1.0f, 1.0f}; // and top-right corner

    glm::vec2 gridCellSize{1.0f, 1.0f};
    glm::vec4 gridColor{1.0f, 1.0f, 1.0f, 0.4f};
    float     gridThickness = 1.0f;
};

// Collects quads into one batch of vertices. It only prepares data and never calls OpenGL:
// Renderer2D reads the finished batch, uploads it and draws it.
// A batch holds up to MaxQuads quads using up to MaxTextureSlots different textures.
class SpriteBatch
{
public:
    static constexpr std::size_t MaxQuads        = 1000;
    static constexpr std::size_t VerticesPerQuad = 4;
    static constexpr std::size_t IndicesPerQuad  = 6;
    static constexpr std::size_t MaxVertices     = MaxQuads * VerticesPerQuad;
    static constexpr int         MaxTextureSlots = 16; // GLES 3.0 / WebGL2 minimum

    SpriteBatch();

    // Adds one quad. Returns false, and adds nothing, if the batch is out of room or texture slots:
    // draw the batch, call Clear(), then add the quad again.
    [[nodiscard]] bool Add(QuadCommand const& quad);
    // Empties the batch so it can collect the next one.
    void Clear() noexcept;

    [[nodiscard]] bool Empty() const noexcept;
    // Four vertices per quad, in the order the quads were added.
    [[nodiscard]] std::span<BatchVertex const> Vertices() const noexcept;
    // The textures in use; texture i is the one the vertices call slot i.
    [[nodiscard]] std::span<GLuint const> Textures() const noexcept;

private:
    // Texture slot for this texture, reusing one already in the batch. -1 if every slot is taken.
    [[nodiscard]] int acquireSlot(GLuint texture) noexcept;

    std::vector<BatchVertex>            m_vertices;
    std::array<GLuint, MaxTextureSlots> m_slotTextures{};
    int                                 m_usedSlots = 0;
};
