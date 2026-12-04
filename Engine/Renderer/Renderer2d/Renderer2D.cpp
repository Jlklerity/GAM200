#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Components/Transform.hpp"
#include "Components/LightComponent.hpp"
#include "Components/ShadowCaster2D.hpp"
#include "Renderer/Shader/Shader.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Renderer/Renderer2d/SpriteBatch.hpp"
#include "Components/Camera2D.hpp"
#include "Renderer/RenderCommand/RenderCommand.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Renderer/Material/Material.hpp"
#include "Logging/ScopedTimer.hpp" 
#include <glm/gtc/type_ptr.hpp>
#include <array>
#include <cstddef>
#include <unordered_map>
#include <algorithm>  
#include <cmath>      

namespace
{
    constexpr std::size_t LAYER_COUNT = static_cast<std::size_t>(SortingLayer::Count);
    constexpr std::size_t MAX_LIGHTS     = 16;

    struct SurfaceLighting
    {
        Vector3 Ambient{1.0f};
        Vector3 Diffuse{1.0f};
        Vector3 Specular{0.5f};
        float   Shininess = 32.0f;

        bool operator==(SurfaceLighting const&) const = default;
    };

    SurfaceLighting const g_DEFAULT_SURFACE{};

    SurfaceLighting SurfaceOf(QuadCommand const& quad)
    {
        if (!quad.material)
        {
            return g_DEFAULT_SURFACE;
        }

        return SurfaceLighting{.Ambient   = quad.material->GetAmbient(),
                               .Diffuse   = quad.material->GetDiffuse(),
                               .Specular  = quad.material->GetSpecular(),
                               .Shininess = quad.material->GetShininess()};
    }

    GLuint      g_program     = 0;
    GLint       g_loc_view_proj = -1;

    int  g_window_width     = 1;
    int  g_window_height    = 1;
    bool g_warned_viewport  = false; // report a bad camera viewport once, not every frame

    // The GPU buffers the batch is drawn from.
    GLuint      g_vao = 0;
    GLuint      g_vbo = 0;
    GLuint      g_ibo = 0;

    SpriteBatch g_batch; // collects the quads; Renderer2D uploads and draws it

    // Sprites queued this frame: one list per layer, each in submission order.
    std::array<std::vector<QuadCommand>, LAYER_COUNT> g_layers;
    std::array<std::vector<QuadCommand>, LAYER_COUNT> g_screenlayers;

    struct GpuLight
    {
        int     Type = 1;       // 0 Directional, 1 Point, 2 Spotlight (same as Light::Type)
        Vector3 Position{0.0f}; // xy = world position, z = height above the 2D plane
        Vector2 Scale{1.0f};
        Vector2 Direction{0.0f};
        float   Radius = 0.0f;
        Vector4 Color{1.0f}; 
        float   Intensity = 1.0f;
        bool    CastsShadows   = false;
        float   ShadowStrength = 1.0f;
    };

    std::vector<GpuLight> g_lights;
    Vector3               g_ambient{1.0f};

    // Shadow caster shapes queued this frame: world-space corners, counter-clockwise.
    std::vector<std::vector<Vector2>> g_shadow_casters;
    std::vector<Renderer2D::ShadowEdge> g_shadow_edges;

    // Twice the signed area of triangle (v0, v1, v2):
    // (x1 - x0)(y2 - y0) - (x2 - x0)(y1 - y0). Positive = CCW, negative = CW, 0 = flat.
    float TwiceSignedArea(Vector2 v0, Vector2 v1, Vector2 v2)
    {
        return (v1.x - v0.x) * (v2.y - v0.y) - (v2.x - v0.x) * (v1.y - v0.y);
    }

    struct LightUniforms
    {
        struct Light
        {
            GLint Type      = -1;
            GLint Position  = -1;
            GLint Scale     = -1;
            GLint Direction = -1;
            GLint Radius    = -1;
            GLint Color     = -1;
            GLint Intensity = -1;
        };

        GLint                        MaterialAmbient  = -1;
        GLint                        MaterialDiffuse  = -1;
        GLint                        MaterialSpecular = -1;
        GLint                        Shininess        = -1;
        GLint                        GlobalAmbient    = -1;
        GLint                        NumLights        = -1;
        std::array<Light, MAX_LIGHTS> Lights{};
    };

    std::unordered_map<GLuint, LightUniforms> g_light_uniforms; //uniform cache

    void ClearLayers() noexcept
    {
        for (std::vector<QuadCommand>& layer : g_layers)
        {
            layer.clear();
        }

        for (std::vector<QuadCommand>& layer : g_screenlayers)
        {
            layer.clear();
        }
    }

    LightUniforms const& GetLightUniforms(GLuint program)
    {
        auto [it, isNew] = g_light_uniforms.try_emplace(program);
        if (isNew)
        {
            LightUniforms& u   = it->second;
            u.MaterialAmbient  = glGetUniformLocation(program, "MaterialAmbient");
            u.MaterialDiffuse  = glGetUniformLocation(program, "MaterialDiffuse");
            u.MaterialSpecular = glGetUniformLocation(program, "MaterialSpecular");
            u.Shininess        = glGetUniformLocation(program, "ShininessFactor");
            u.GlobalAmbient    = glGetUniformLocation(program, "GlobalAmbientLight");
            u.NumLights        = glGetUniformLocation(program, "u_NumLights");

            for (std::size_t i = 0; i < MAX_LIGHTS; ++i)
            {
                std::string const     base  = "u_Lights[" + std::to_string(i) + "].";
                LightUniforms::Light& light = u.Lights[i];
                light.Type                  = glGetUniformLocation(program, (base + "type").c_str());
                light.Position              = glGetUniformLocation(program, (base + "position").c_str());
                light.Scale                 = glGetUniformLocation(program, (base + "scale").c_str());
                light.Direction             = glGetUniformLocation(program, (base + "direction").c_str());
                light.Radius                = glGetUniformLocation(program, (base + "radius").c_str());
                light.Color                 = glGetUniformLocation(program, (base + "color").c_str());
                light.Intensity             = glGetUniformLocation(program, (base + "intensity").c_str());
            }

            LOG_INFO(LogCategory::Render, "Lighting uniforms for program " + std::to_string(program) +
                                              ": materialAmbient=" + std::to_string(u.MaterialAmbient) +
                                              ", globalAmbient=" + std::to_string(u.GlobalAmbient) +
                                              ", numLights=" + std::to_string(u.NumLights) +
                                              ", light0.position=" + std::to_string(u.Lights[0].Position));
        }
        return it->second;
    }

    void UploadLighting(GLuint program, bool lit)
    {
        LightUniforms const& u = GetLightUniforms(program);

        Vector3 const ambient = lit ? g_ambient : Vector3{1.0f};
        auto const    count   = lit ? std::min(g_lights.size(), MAX_LIGHTS) : std::size_t{0};

        glUniform3f(u.GlobalAmbient, ambient.x, ambient.y, ambient.z);
        glUniform1i(u.NumLights, static_cast<GLint>(count));

        for (std::size_t i = 0; i < count; ++i)
        {
            GpuLight const&             light = g_lights[i];
            LightUniforms::Light const& loc   = u.Lights[i];

            glUniform1i(loc.Type, light.Type);
            glUniform3f(loc.Position, light.Position.x, light.Position.y, light.Position.z);
            glUniform2f(loc.Scale, light.Scale.x, light.Scale.y);
            glUniform2f(loc.Direction, light.Direction.x, light.Direction.y);
            glUniform1f(loc.Radius, light.Radius);
            glUniform4f(loc.Color, light.Color.r, light.Color.g, light.Color.b, light.Color.a);
            glUniform1f(loc.Intensity, light.Intensity);
        }
    }

    void UploadSurface(GLuint program, SurfaceLighting const& surface)
    {
        LightUniforms const& u = GetLightUniforms(program);

        glUniform3f(u.MaterialAmbient, surface.Ambient.x, surface.Ambient.y, surface.Ambient.z);
        glUniform3f(u.MaterialDiffuse, surface.Diffuse.x, surface.Diffuse.y, surface.Diffuse.z);
        glUniform3f(u.MaterialSpecular, surface.Specular.x, surface.Specular.y, surface.Specular.z);
        glUniform1f(u.Shininess, surface.Shininess);
    }

    // Creates the GPU buffers and vertex layout. Needs a GL context.
    void CreateBuffers()
    {
        glGenVertexArrays(1, &g_vao);
        glGenBuffers(1, &g_vbo);
        glGenBuffers(1, &g_ibo);
        glBindVertexArray(g_vao);

        // Vertices change every frame: allocate once at full size, DrawBatch() overwrites the start.
        glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(SpriteBatch::MaxVertices * sizeof(BatchVertex)), nullptr,
                     GL_DYNAMIC_DRAW);

        // Every quad uses the same two triangles, so the index buffer is filled once, here.
        std::vector<GLuint> indices;
        indices.reserve(SpriteBatch::MaxQuads * SpriteBatch::IndicesPerQuad);
        for (std::size_t quad = 0; quad < SpriteBatch::MaxQuads; ++quad)
        {
            auto const first = static_cast<GLuint>(quad * SpriteBatch::VerticesPerQuad);
            indices.insert(indices.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
        }
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo); // remembered by the VAO
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)), indices.data(),
                     GL_STATIC_DRAW);

        // Vertex layout: locations 0, 1, 2 match BatchVertex and shaders/vertexshader.glsl.
        constexpr GLsizei STRIDE = sizeof(BatchVertex);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void const*>(offsetof(BatchVertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void const*>(offsetof(BatchVertex, uv)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void const*>(offsetof(BatchVertex, texIndex)));

        glBindVertexArray(0);
    }

    // Frees the GPU buffers. Safe to call more than once.
    void DestroyBuffers() noexcept
    {
        if (g_ibo != 0)
        {
            glDeleteBuffers(1, &g_ibo);
        }
        if (g_vbo != 0)
        {
            glDeleteBuffers(1, &g_vbo);
        }
        if (g_vao != 0)
        {
            glDeleteVertexArrays(1, &g_vao);
        }
        g_ibo = g_vbo = g_vao = 0;
    }

    // Uploads the batch and draws all of its quads in one call. The sprite shader must be in use.
    void DrawBatch()
    {
        if (g_batch.Empty())
        {
            return;
        }

        std::span<BatchVertex const> const vertices = g_batch.Vertices();
        std::span<GLuint const> const      textures = g_batch.Textures();

        glBindVertexArray(g_vao); // also binds the index buffer
        glBindBuffer(GL_ARRAY_BUFFER, g_vbo);

        for (std::size_t slot = 0; slot < textures.size(); ++slot)
        {
            glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(slot));
            glBindTexture(GL_TEXTURE_2D, textures[slot]);
        }

        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(vertices.size() * sizeof(BatchVertex)),
                        vertices.data());

        auto const index_count =
            static_cast<GLsizei>(vertices.size() / SpriteBatch::VerticesPerQuad * SpriteBatch::IndicesPerQuad);
        glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);

        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(0);
    }

    GLuint                   g_shadow_program = 0;
    std::vector<BatchVertex> g_shadow_vertices; // this light's shadow quads, 4 corners each

    
    float ShadowReach(GpuLight const& light)
    {
        if (light.Type == static_cast<int>(Light::Type::Directional))
        {
            return 1000.0f;
        }

        return light.Radius * std::max(std::abs(light.Scale.x), std::abs(light.Scale.y));
    }

    bool IsInsideShape(std::vector<Vector2> const& shape, Vector2 point)
    {
        for (std::size_t i = 0; i < shape.size(); ++i)
        {
            if (TwiceSignedArea(shape[i], shape[(i + 1) % shape.size()], point) <= 0.0f)
            {
                return false;
            }
        }
        return true;
    }

    // Adds one quad for every edge of `shape` that faces away from `light`:
    // the edge itself, plus the same edge pushed away from the light by `reach`.
    void AddShadowQuads(std::vector<Vector2> const& shape, GpuLight const& light, float reach)
    {
        bool const    directional = light.Type == static_cast<int>(Light::Type::Directional);
        Vector2 const light_pos{light.Position.x, light.Position.y};

        if (!directional && IsInsideShape(shape, light_pos))
        {
            return;
        }

        // Same as the main shader: the direction the light travels, (0, -1) if unset.
        Vector2 light_dir = light.Direction;
        if (glm::length(light_dir) < 0.0001f)
        {
            light_dir = Vector2{0.0f, -1.0f};
        }
        light_dir = glm::normalize(light_dir);

        for (std::size_t i = 0; i < shape.size(); ++i)
        {
            Vector2 const a = shape[i];
            Vector2 const b = shape[(i + 1) % shape.size()];

            // Shapes are counter-clockwise, so the outside of edge a->b is on its right.
            Vector2 const edge    = b - a;
            Vector2 const outward{edge.y, -edge.x};
            Vector2 const to_light = directional ? -light_dir : light_pos - (a + b) * 0.5f;

            if (glm::dot(outward, to_light) >= 0.0f) // faces the light, or edge-on: no shadow
            {
                continue;
            }

            // Each corner moves straight away from the light.
            Vector2 const away_a = directional ? light_dir : glm::normalize(a - light_pos);
            Vector2 const away_b = directional ? light_dir : glm::normalize(b - light_pos);

            if (g_shadow_vertices.size() + 4 > SpriteBatch::MaxVertices) // buffer full
            {
                return;
            }

            // Order a, b, far b, far a matches the index pattern 0,1,2 / 2,3,0.
            g_shadow_vertices.push_back(BatchVertex{a, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{b, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{b + away_b * reach, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{a + away_a * reach, Vector2{0.0f}, 0.0f});
        }
    }

    void AddEdgeShadowQuads(std::vector<Renderer2D::ShadowEdge> const& edges, GpuLight const& light, float reach)
    {
        bool const    directional = light.Type == static_cast<int>(Light::Type::Directional);
        Vector2 const light_pos{light.Position.x, light.Position.y};

        Vector2 light_dir = light.Direction;
        if (glm::length(light_dir) < 0.0001f)
        {
            light_dir = Vector2{0.0f, -1.0f};
        }
        light_dir = glm::normalize(light_dir);

        for (Renderer2D::ShadowEdge const& edge : edges)
        {
            Vector2 const a      = edge.a;
            Vector2 const b      = edge.b;
            Vector2 const middle = (a + b) * 0.5f;

            Vector2 to_light = -light_dir;
            if (!directional)
            {
                float const distance_to_middle = glm::length(middle - light_pos);
                float const half_length       = glm::length(b - a) * 0.5f;
                if (distance_to_middle - half_length > reach)
                {
                    continue;
                }

                to_light = light_pos - middle;
            }

            Vector2 const edge_dir = b - a;
            Vector2 const outward{edge_dir.y, -edge_dir.x};
            if (glm::dot(outward, to_light) >= 0.0f)
            {
                continue;
            }

            Vector2 away_a = light_dir;
            Vector2 away_b = light_dir;
            if (!directional)
            {
                away_a = glm::normalize(a - light_pos);
                away_b = glm::normalize(b - light_pos);
            }

            if (g_shadow_vertices.size() + 4 > SpriteBatch::MaxVertices)
            {
                return;
            }

            g_shadow_vertices.push_back(BatchVertex{a, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{b, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{b + away_b * reach, Vector2{0.0f}, 0.0f});
            g_shadow_vertices.push_back(BatchVertex{a + away_a * reach, Vector2{0.0f}, 0.0f});
        }
    }

    // Draws every caster's shadow, one light at a time. Called by RenderScene before the Objects layer.
    void DrawShadows(glm::mat4 const& view_projection)
    {
        if (g_shadow_program == 0 || (g_shadow_casters.empty() && g_shadow_edges.empty()))
        {
            return;
        }

        glUseProgram(g_shadow_program);
        glStencilFunc(GL_EQUAL, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glUniformMatrix4fv(glGetUniformLocation(g_shadow_program, "u_ViewProjection"), 1, GL_FALSE,
                           glm::value_ptr(view_projection));
        UploadLighting(g_shadow_program, true); // fills u_Lights[] the same way as the sprite shader

        GLint const loc_light_index = glGetUniformLocation(g_shadow_program, "u_LightIndex");
        GLint const loc_strength   = glGetUniformLocation(g_shadow_program, "u_ShadowStrength");

        glBindVertexArray(g_vao); // also binds the index buffer
        glBindBuffer(GL_ARRAY_BUFFER, g_vbo);

        std::size_t const light_count = std::min(g_lights.size(), MAX_LIGHTS);
        for (std::size_t i = 0; i < light_count; ++i)
        {
            GpuLight const& light = g_lights[i];
            if (!light.CastsShadows || light.ShadowStrength <= 0.0f)
            {
                continue;
            }

            g_shadow_vertices.clear();
            for (std::vector<Vector2> const& shape : g_shadow_casters)
            {
                AddShadowQuads(shape, light, ShadowReach(light));
            }
            AddEdgeShadowQuads(g_shadow_edges, light, ShadowReach(light));

            if (g_shadow_vertices.empty())
            {
                continue;
            }

            glUniform1i(loc_light_index, static_cast<GLint>(i));
            glUniform1f(loc_strength, light.ShadowStrength);

            glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(g_shadow_vertices.size() * sizeof(BatchVertex)),
                            g_shadow_vertices.data());

            auto const index_count = static_cast<GLsizei>(g_shadow_vertices.size() / 4 * 6);
            glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
        }

        glBindVertexArray(0);
    }
}

bool Renderer2D::Init()
{
    PROFILE_SCOPE("Renderer2D::Init");
    g_program = Shader::LoadProgram(FileSystem::ShaderPath("vertexshader.glsl"),
                                    FileSystem::ShaderPath("fragmentshader.glsl"));
    if (g_program == 0)
    {
        LOG_ERROR(LogCategory::Render, "Renderer2D::Init: sprite shader unavailable; sprites will not be drawn");
        return false;
    }
    g_loc_view_proj = glGetUniformLocation(g_program, "u_ViewProjection");
    if (g_loc_view_proj == -1) // returns -1 when uniform does not exist
    {
        LOG_ERROR(LogCategory::Render, "Renderer2d::Init: uniform 'u_ViewProjection' not found in the sprite shader, things might be positioned incorrectly.");
    }

    GLint const loc_textures = glGetUniformLocation(g_program, "u_Textures");
    if (loc_textures == -1) // returns -1 when uniform does not exist
    {
        LOG_ERROR(LogCategory::Render, "Renderer2D::Init: uniform 'u_Textures' not found in the sprite shader, textures will not be binded.");
    }

    // u_Textures[i] reads texture unit i.
    std::array<GLint, SpriteBatch::MaxTextureSlots> units{};
    for (int i = 0; i < SpriteBatch::MaxTextureSlots; ++i)
    {
        units[i] = i;
    }

    glUseProgram(g_program);
    glUniform1iv(glGetUniformLocation(g_program, "u_Textures"), SpriteBatch::MaxTextureSlots, units.data());
    glUseProgram(0);

    CreateBuffers();

    g_shadow_program = Shader::LoadProgram(FileSystem::ShaderPath("shadow_vertexshader.glsl"),
                                          FileSystem::ShaderPath("shadow_fragmentshader.glsl"));
    if (g_shadow_program == 0)
    {
        LOG_WARNING(LogCategory::Render, "Renderer2D::Init: shadow shader unavailable; shadows will not be drawn.");
    }
    LOG_INFO(LogCategory::Render, "Renderer2D::Init: Initialized.");
    return true;
}

void Renderer2D::Shutdown() noexcept
{
    ClearLayers();
    g_batch.Clear();
    DestroyBuffers();

    g_light_uniforms.clear();
    Shader::UnloadAll();
    g_program = 0;
    g_shadow_program = 0;  
}

void Renderer2D::SetWindowSize(int width, int height) noexcept
{
    g_window_width  = width > 0 ? width : 1;
    g_window_height = height > 0 ? height : 1;
}

void Renderer2D::ClearScene() noexcept 
{
    ClearLayers();
    g_lights.clear();
    g_shadow_casters.clear();
    g_shadow_edges.clear();
}
 
void Renderer2D::SubmitQuad(Transform2D const& transform, MaterialPtr const& material, SortingLayer layer,
                            Vector2 const& uv_min, Vector2 const& uv_max, Vector2 const& cell_size, Vector4 const& color, float thickness)         
{
    auto const layer_index = static_cast<std::size_t>(layer);
    if (layer_index >= LAYER_COUNT)
    {
        return;
    }

    QuadCommand cmd;
    cmd.model         = transform.GetModelMatrix();
    cmd.material      = material;
    cmd.uvMin         = uv_min;
    cmd.uvMax         = uv_max;
    cmd.gridCellSize  = cell_size;
    cmd.gridColor     = color;
    cmd.gridThickness = thickness;

    if (layer == SortingLayer::UI)
    {
        g_screenlayers[layer_index].push_back(cmd);
    }
    else
    {
        g_layers[layer_index].push_back(cmd);
    }
}

void Renderer2D::SubmitLight(Transform2D const& transform, LightComponent const& light)
{
    if (g_lights.size() >= MAX_LIGHTS)
    {
        return;
    }

    GpuLight gpu;
    gpu.Type      = static_cast<int>(light.GetLightType());
    gpu.Position  = Vector3{transform.GetPosition(), light.GetHeight()};
    gpu.Scale     = transform.GetScale();
    gpu.Intensity = light.GetIntensity();

    // The colour is stored as 0 to 255 bytes; the shader wants 0 to 1.
    Light::Color const color = light.GetColor();
    gpu.Color = Vector4{static_cast<float>(color.r), static_cast<float>(color.g), static_cast<float>(color.b),
                        static_cast<float>(color.a)} /
                255.0f;

    if (Light::PointLightData const* point = light.GetPointData())
    {
        gpu.Radius = point->radius;
    }
    else if (Light::SpotLightData const* spot = light.GetSpotData())
    {
        gpu.Direction = spot->direction;
        gpu.Radius    = spot->radius;
    }
    else if (Light::DirectionalLightData const* directional = light.GetDirectionalData())
    {
        gpu.Direction = directional->direction;
    }

    gpu.CastsShadows   = light.GetCastsShadows();
    gpu.ShadowStrength = light.GetShadowStrength();

    g_lights.push_back(gpu);
}

void Renderer2D::SubmitShadowCaster(Transform2D const& transform, ShadowCaster2D const& caster)
{
    if (!caster.castsShadows)
    {
        return;
    }

    // An empty shape means the sprite's whole rectangle.
    std::vector<Vector2> shape = caster.shapePath;
    if (shape.empty())
    {
        shape = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
    }

    if (shape.size() < 3)
    {
        return;
    }

    // Local corners to world space, with the same matrix the sprite is drawn with.
    Matrix4x4 const model = transform.GetModelMatrix();
    for (Vector2& corner : shape)
    {
        glm::vec4 const world = model * glm::vec4(corner, 0.0f, 1.0f);
        corner = Vector2(world.x, world.y);
    }

    // Add up the signed areas of the triangles (p0, p[i], p[i+1]).
    float twice_area = 0.0f;
    for (std::size_t i = 1; i + 1 < shape.size(); ++i)
    {
        twice_area += TwiceSignedArea(shape[0], shape[i], shape[i + 1]);
    }

    if (std::abs(twice_area) < 1e-6f) // flat: blocks nothing
    {
        return;
    }

    if (twice_area < 0.0f) // clockwise: reverse so every shape is counter-clockwise
    {
        std::reverse(shape.begin(), shape.end());
    }

    g_shadow_casters.push_back(shape);
}

void Renderer2D::SubmitShadowEdges(std::vector<ShadowEdge> const& edges)
{
    g_shadow_edges.insert(g_shadow_edges.end(), edges.begin(), edges.end());
}

void Renderer2D::SetAmbientLight(Vector3 const& ambient) noexcept 
{
    g_ambient = ambient;
}

void Renderer2D::RenderScene(Camera2D const& camera)
{
    
    PROFILE_SCOPE_ACCUM("Renderer2D::RenderScene");

    if (g_program == 0)
    {
        return;
    }

    // Draw only into this camera's part of the window; skip it if that part isn't on screen.
    glm::ivec4 const viewport = camera.GetViewportPixels(g_window_width, g_window_height);
    bool const on_screen = viewport.z > 0 && viewport.w > 0 && viewport.x < g_window_width &&
                          viewport.y < g_window_height && viewport.x + viewport.z > 0 && viewport.y + viewport.w > 0;
    if (!on_screen)
    {
        if (!g_warned_viewport)
        {
            LOG_WARNING(LogCategory::Render, "Renderer2D::RenderScene: camera viewport (" + std::to_string(viewport.x) + ", " +
                      std::to_string(viewport.y) + ", " + std::to_string(viewport.z) + ", " +
                      std::to_string(viewport.w) + ") is outside the " + std::to_string(g_window_width) + "x" +
                      std::to_string(g_window_height) + " window; check SetViewportRect");
            g_warned_viewport = true;
        }
        return;
    }
    RenderCommand::SetViewport(viewport.x, viewport.y, viewport.z, viewport.w);

    // Floor and FloorDecals write 1 into the stencil where they draw; shadows only draw there.
    glClearStencil(0);
    glClear(GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    glm::mat4 const view_projection = camera.GetViewProjection(g_window_width, g_window_height);
    GLuint          current_shader_program = 0;
    SurfaceLighting current_surface; // the material values last sent to currentShaderProgram
    bool            surface_uploaded = false;

    // Floor first, UI last; inside a layer, in the order the sprites were submitted.
    // The queue is kept, so the next camera can draw the same sprites.
    for (std::vector<QuadCommand> const& layer : g_layers)
    {
        // Shadows go on top of the floor and under the objects.
        if (&layer == &g_layers[static_cast<std::size_t>(SortingLayer::Objects)])
        {
            DrawBatch(); // finish the floor quads still waiting in the batch
            g_batch.Clear();

            DrawShadows(view_projection);
            glDisable(GL_STENCIL_TEST); // Objects and above draw normally
            current_shader_program = 0; // the next quad rebinds its shader and re-sends its uniforms
        }

        for (QuadCommand const& quad : layer)
        {
            GLuint quad_shader = 0;
            if (quad.material != nullptr)
            {
                quad_shader = quad.material->GetShader();
            }

            if (quad_shader == 0)
            {
                quad_shader = g_program;
            }

            if (quad_shader != current_shader_program)
            {
                if (!g_batch.Empty())
                {
                    DrawBatch(); // Flush with the old shader
                    g_batch.Clear();
                }

                glUseProgram(quad_shader);

                GLint const loc_view_proj = glGetUniformLocation(quad_shader, "u_ViewProjection");
                glUniformMatrix4fv(loc_view_proj, 1, GL_FALSE, glm::value_ptr(view_projection));

                std::array<GLint, SpriteBatch::MaxTextureSlots> units{};
                for (int i = 0; i < SpriteBatch::MaxTextureSlots; ++i)
                {
                    units[i] = i;
                }
                glUniform1iv(glGetUniformLocation(quad_shader, "u_Textures"), SpriteBatch::MaxTextureSlots,
                             units.data());
               
                UploadLighting(quad_shader, true); // uniforms belong to the program, so send them on every switch

                current_shader_program = quad_shader;
                surface_uploaded      = false;
            }

            SurfaceLighting const surface = SurfaceOf(quad);
            if (!surface_uploaded || surface != current_surface)
            {
                if (!g_batch.Empty())
                {
                    DrawBatch();
                    g_batch.Clear();
                }

                UploadSurface(quad_shader, surface);
                current_surface  = surface;
                surface_uploaded = true;
            }

            if (quad.uvMin.x < -900.0f)
            {
                // Ensure batch is flushed so the uniform applies cleanly to this quad
                if (!g_batch.Empty())
                {
                    DrawBatch();
                    g_batch.Clear();
                }

                glStencilOp(GL_KEEP, GL_KEEP, GL_ZERO);

                glUniform2f(glGetUniformLocation(quad_shader, "u_CellSize"), quad.gridCellSize.x, quad.gridCellSize.y);
                glUniform4f(glGetUniformLocation(quad_shader, "u_GridColor"), quad.gridColor.r, quad.gridColor.g,
                            quad.gridColor.b, quad.gridColor.a);
                glUniform1f(glGetUniformLocation(quad_shader, "u_Thickness"), quad.gridThickness);
            }

            // Add() returns false when the batch is full (too many quads or textures): draw it,
            // empty it, then this sprite starts the next batch. Rare in small scenes.
            if (!g_batch.Add(quad))
            {
                DrawBatch();
                g_batch.Clear();
                (void)g_batch.Add(quad);
            }

            if (quad.uvMin.x < -900.0f)
            {
                DrawBatch();
                g_batch.Clear();
                glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            }
        }
    }
    // Draw the quads still waiting in the last batch. Usually the only draw call per camera.
    DrawBatch();
    g_batch.Clear();

    glUseProgram(0);
}

void Renderer2D::RenderScreen()
{
    PROFILE_SCOPE_ACCUM("Renderer2D::RenderScreen");
    if (g_program == 0)
    {
        return;
    }

    // The whole window, 2 units tall with (0, 0) in the middle: like a camera at zoom 1 that never
    // moves, so screen sprites keep their place and size whatever the cameras do.
    float const     aspect     = static_cast<float>(g_window_width) / static_cast<float>(g_window_height);
    glm::mat4 const projection = glm::ortho(-aspect, aspect, -1.0f, 1.0f);

    RenderCommand::SetViewport(0, 0, g_window_width, g_window_height);
    GLuint current_shader_program = 0;

    for (std::vector<QuadCommand> const& screenlayer : g_screenlayers)
    {
        for (QuadCommand const& quad : screenlayer)
        {
            GLuint quad_shader = 0;
            if (quad.material != nullptr)
            {
                quad_shader = quad.material->GetShader();
            }

            // 2. Fall back to default shader for null materials (the grid)
            if (quad_shader == 0)
            {
                quad_shader = g_program;
            }

            if (quad_shader != current_shader_program)
            {
                if (!g_batch.Empty())
                {
                    DrawBatch(); 
                    g_batch.Clear();
                }

                // Bind the new shader
                glUseProgram(quad_shader);

                GLint const loc_view_proj = glGetUniformLocation(quad_shader, "u_ViewProjection");
                glUniformMatrix4fv(loc_view_proj, 1, GL_FALSE, glm::value_ptr(projection));

                std::array<GLint, SpriteBatch::MaxTextureSlots> units{};
                for (int i = 0; i < SpriteBatch::MaxTextureSlots; ++i)
                {
                    units[i] = i;
                }
                glUniform1iv(glGetUniformLocation(quad_shader, "u_Textures"), SpriteBatch::MaxTextureSlots,
                             units.data());

                UploadLighting(quad_shader, false); // the UI is never darkened by world lights

                current_shader_program = quad_shader;
            }

            if (quad.uvMin.x < -900.0f)
            {
                // Ensure batch is flushed so the uniform applies cleanly to this quad
                if (!g_batch.Empty())
                {
                    DrawBatch();
                    g_batch.Clear();
                }

                glUniform2f(glGetUniformLocation(quad_shader, "u_CellSize"), quad.gridCellSize.x, quad.gridCellSize.y);
                glUniform4f(glGetUniformLocation(quad_shader, "u_GridColor"), quad.gridColor.r, quad.gridColor.g,
                            quad.gridColor.b, quad.gridColor.a);
                glUniform1f(glGetUniformLocation(quad_shader, "u_Thickness"), quad.gridThickness);
            }

            if (!g_batch.Add(quad))
            {
                DrawBatch();
                g_batch.Clear();
                (void)g_batch.Add(quad);
            }
        }
    } 
    DrawBatch();
    g_batch.Clear();

    glUseProgram(0);
}

