#include "SpriteBatch.hpp"

namespace
{
    // Unit quad centred on the origin, corners in counter-clockwise order from the bottom-left.
    constexpr std::array<glm::vec2, SpriteBatch::VerticesPerQuad> const QUAD_CORNERS = {
        glm::vec2{ -0.5f, -0.5f }, glm::vec2{ 0.5f, -0.5f }, glm::vec2{ 0.5f, 0.5f }, glm::vec2{ -0.5f, 0.5f }
    };
    constexpr std::array<glm::vec2, SpriteBatch::VerticesPerQuad> const QUAD_U_VS = {
        glm::vec2{ 0.0f, 0.0f }, glm::vec2{ 1.0f, 0.0f }, glm::vec2{ 1.0f, 1.0f }, glm::vec2{ 0.0f, 1.0f }
    };
}

SpriteBatch::SpriteBatch()
{
    m_vertices.reserve(MaxVertices);
}

bool SpriteBatch::Add(QuadCommand const& quad)
{
    if (m_vertices.size() >= MaxVertices)
    {
        return false;
    }

    GLuint texture_id = 0; 

    if (quad.material != nullptr && quad.material->GetDiffuseTexture() != nullptr)
    {
        texture_id = quad.material->GetDiffuseTexture()->Handle();
    }

    // 2. Acquire the slot for this texture ID
    int const slot = acquireSlot(texture_id);
    if (slot == -1)
    {
        return false;
    }

    float const tex_index = static_cast<float>(slot);
    for (std::size_t i = 0; i < VerticesPerQuad; ++i)
    {
        glm::vec4 const world = quad.model * glm::vec4(QUAD_CORNERS[i], 0.0f, 1.0f);
        glm::vec2 const uv = quad.uvMin + QUAD_U_VS[i] * (quad.uvMax - quad.uvMin);
        m_vertices.push_back(BatchVertex{glm::vec2{world.x, world.y}, uv, tex_index});
    }
    return true;
}

void SpriteBatch::Clear() noexcept
{
    m_vertices.clear();
    m_usedSlots = 0;
}

bool SpriteBatch::Empty() const noexcept
{
    return m_vertices.empty();
}

std::span<BatchVertex const> SpriteBatch::Vertices() const noexcept
{
    return m_vertices;
}

std::span<GLuint const> SpriteBatch::Textures() const noexcept
{
    return std::span<GLuint const>(m_slotTextures.data(), static_cast<std::size_t>(m_usedSlots));
}

int SpriteBatch::acquireSlot(GLuint texture) noexcept
{
    for (int slot = 0; slot < m_usedSlots; ++slot)
    {
        if (m_slotTextures[slot] == texture)
        {
            return slot;
        }
    }

    if (m_usedSlots == MaxTextureSlots)
    {
        return -1;
    }

    m_slotTextures[m_usedSlots] = texture;
    return m_usedSlots++;
}
