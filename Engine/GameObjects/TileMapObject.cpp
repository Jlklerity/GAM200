#include "GameObjects/TileMapObject.hpp"
#include "Logging/Logger.hpp"
#include "Core/TileSystem/TileMapParser.hpp"
#include "Core/Platform/FileSystem/FileSystem.hpp"
#include "Components/Transform.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Components/SpriteRenderer.hpp"
#include <fstream>
#include <iterator>
#include <utility>

namespace
{
    // Reads a whole file, or nothing if it can't be opened right now. Unlike FileSystem::ReadTextFile
    // it lets other programs keep the file open while it reads, so a CSV that is still open in an
    // editor that holds on to it (Excel does) can be read.
    std::optional<std::string> ReadSharedFile(std::string const& path)
    {
        std::ifstream file{path, std::ios::binary};
        if (!file)
        {
            return std::nullopt;
        }

        return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }

    Vector2 LocalToWorldPoint(Matrix4x4 const& matrix, Vector2 point) noexcept
    {
        Vector4 const result = matrix * Vector4{point.x, point.y, 0.0f, 1.0f};
        return Vector2{result.x, result.y};
    }

    bool CastsShadowAt(TileMap const& map, TileShadowTable const& table, Vector2Int cell) noexcept
    {
        return map.HasTile(cell) && map.IsTileVisible(cell) && table.IsTileIDShadowCast(map.GetTile(cell));
    }

    void AppendShadowEdges(TileMap const& map, TileShadowTable const& table, GridComponent const& grid,
                           Matrix4x4 const& world, std::vector<Renderer2D::ShadowEdge>& edges)
    {
        bool const       flipped  = world[0][0] * world[1][1] - world[1][0] * world[0][1] < 0.0f;
        Vector2 const    cell_size = grid.GetCellSize();
        Vector2Int const size     = map.GetSize();

        auto const add_edge = [&](Vector2 local_a, Vector2 local_b)
        {
            Vector2 const a = LocalToWorldPoint(world, local_a);
            Vector2 const b = LocalToWorldPoint(world, local_b);

            if (flipped)
            {
                edges.push_back(Renderer2D::ShadowEdge{b, a});
            }
            else
            {
                edges.push_back(Renderer2D::ShadowEdge{a, b});
            }
        };

        for (int y = 0; y < size.y; ++y)
        {
            for (int x = 0; x < size.x; ++x)
            {
                if (!CastsShadowAt(map, table, Vector2Int{x, y}))
                {
                    continue;
                }

                Vector2 const bl = grid.CellToLocal(Vector2Int{x, y});
                Vector2 const br{bl.x + cell_size.x, bl.y};
                Vector2 const tr{bl.x + cell_size.x, bl.y + cell_size.y};
                Vector2 const tl{bl.x, bl.y + cell_size.y};

                if (!CastsShadowAt(map, table, Vector2Int{x, y - 1}))
                {
                    add_edge(bl, br);
                }
                if (!CastsShadowAt(map, table, Vector2Int{x + 1, y}))
                {
                    add_edge(br, tr);
                }
                if (!CastsShadowAt(map, table, Vector2Int{x, y + 1}))
                {
                    add_edge(tr, tl);
                }
                if (!CastsShadowAt(map, table, Vector2Int{x - 1, y}))
                {
                    add_edge(tl, bl);
                }
            }
        }
    }

}

TileMapObject::TileMapObject(TileMap map, MaterialPtr material, int tile_size_in_pixels, SortingLayer layer)
    : TileMapObject{std::make_shared<GridObject>(), std::move(map), std::move(material), tile_size_in_pixels, layer}
{

}


TileMapObject::TileMapObject(GridObjectPtr grid, TileMap map, MaterialPtr material, int tile_size_in_pixels,
                             SortingLayer layer)
    : m_grid{grid ? std::move(grid) : std::make_shared<GridObject>()},
      m_map{std::move(map)},
      m_tilemaprenderer{.material = std::move(material), .layer = layer}
{
    if (!m_tilemaprenderer.material || !m_tilemaprenderer.material->GetDiffuseTexture())
    {
        LOG_ERROR(LogCategory::Render, "TileMapObject: material or texture is null, so the map will not be drawn");
        return;
    }
    if (tile_size_in_pixels <= 0)
    {
        LOG_ERROR(LogCategory::Render, "TileMapObject: tileSizeInPixels must be greater than 0");
        return;
    }

    TexturePtr const tex    = m_tilemaprenderer.material->GetDiffuseTexture();
    int const  width  = tex->GetWidth();
    int const  height = tex->GetHeight();

    if (width % tile_size_in_pixels != 0 || height % tile_size_in_pixels != 0)
    {
        LOG_WARNING(LogCategory::Render, "TileMapObject: the image size is not a multiple of the tile size, "
                                         "so tiles may be cut slightly off");
    }

    m_tilemaprenderer.tileSet = TileSet{width / tile_size_in_pixels, height / tile_size_in_pixels};
}

TileMap& TileMapObject::Map() noexcept
{
    return m_map;
}

TileMap const& TileMapObject::Map() const noexcept
{
    return m_map;
}

GridObject& TileMapObject::Grid() noexcept 
{
    return *m_grid; 
}

GridObject const& TileMapObject::Grid() const noexcept 
{
    return *m_grid; 
}

Transform2D& TileMapObject::Transform() noexcept 
{
    return m_transform; 
}

Transform2D const& TileMapObject::Transform() const noexcept 
{
    return m_transform; 
}

TileMapShadowCaster2D& TileMapObject::GetShadowCaster() noexcept
{
    return m_shadowCaster;
}

TileMapShadowCaster2D const& TileMapObject::GetShadowCaster() const noexcept
{
    return m_shadowCaster;
}

Matrix4x4 TileMapObject::GetWorldMatrix() const noexcept
{
    // Grid first, then this layer, so the grid's transform carries through to every layer.
    return m_grid->transformcomponent.GetModelMatrix() * m_transform.GetModelMatrix();
}

Vector2Int TileMapObject::WorldToCell(Vector2 world) const noexcept
{
    glm::vec4 const local = glm::inverse(GetWorldMatrix()) * glm::vec4{world.x, world.y, 0.0f, 1.0f};
    return m_grid->gridcomponent.LocalToCell(Vector2{local.x, local.y});
}

Vector2 TileMapObject::CellToWorld(Vector2Int cell) const noexcept
{
    return LocalToWorldPoint(GetWorldMatrix(), m_grid->gridcomponent.CellToLocal(cell));
}

Vector2 TileMapObject::GetCellCenterWorld(Vector2Int cell) const noexcept
{
    return LocalToWorldPoint(GetWorldMatrix(), m_grid->gridcomponent.GetCellCenterLocal(cell));
}

void TileMapObject::WatchFile(std::string const& csv_file_name)
{
    m_watchedPath = FileSystem::TileMapSourcePath(csv_file_name);
    if (m_watchedPath.empty())
    {
        LOG_WARNING(LogCategory::Serialization, "TileMapObject::WatchFile: no source path found for '" + csv_file_name + "', hot reload is off.");
        return;
    }

    std::error_code error;
    m_lastWriteTime = std::filesystem::last_write_time(m_watchedPath, error);
    if (error)
    {
        LOG_WARNING(LogCategory::Serialization, "TileMapObject::WatchFile: cannot read the save time of '" + m_watchedPath + "' (" +
                    error.message() + "), hot reload is off.");
        m_watchedPath.clear(); // the file is not in the project folder: nothing to watch
    }

    LOG_INFO(LogCategory::Serialization, "TileMapObject: watching '" + m_watchedPath + "' for change.");
}

void TileMapObject::ReloadIfFileChanged()
{
    if (m_watchedPath.empty())
    {
        return;
    }

    // Only the file's last-saved time is read here, which is cheap. The file itself is read only
    // when that time has changed.
    std::error_code                       error;
    std::filesystem::file_time_type const write_time = std::filesystem::last_write_time(m_watchedPath, error);
    if (error || write_time == m_lastWriteTime)
    {
        return;
    }

    std::optional<std::string> const text = ReadSharedFile(m_watchedPath);
    if (!text)
    {

        LOG_DEBUG(LogCategory::Serialization, "TileMapObject::ReloadIfFileChanged: '" + m_watchedPath +

                  "' changed but could not be opened yet, will retry.");
        return;
    }
    m_lastWriteTime = write_time; // this save has been read: only a newer one is loaded again


    std::optional<TileMapData> const data = TileMapParser::ParseCSV(*text, m_watchedPath);
    if (!data)
    {
        return; // the reason is already logged; keep the tiles the map had
    }

    m_map.SetTiles(*data);
    LOG_INFO(LogCategory::Serialization, "TileMapObject: reloaded '" + m_watchedPath + "'");
}

void TileMapObject::Submit() const
{
    if (m_shadowCaster.castsShadows)
    {
        std::vector<Renderer2D::ShadowEdge> edges;
        AppendShadowEdges(m_map, m_shadowCaster.GetShadowTable(), m_grid->gridcomponent, GetWorldMatrix(), edges);
        Renderer2D::SubmitShadowEdges(edges);
    }

    // Nothing to draw without a visible renderer that has a texture.
    if (!m_tilemaprenderer.visible || !m_tilemaprenderer.material)
    {
        return;
    }

    TexturePtr const tex = m_tilemaprenderer.material->GetDiffuseTexture();
    if (!tex)
    {
        return;
    }

    int const tex_width  = tex->GetWidth();
    int const tex_height = tex->GetHeight();
    if (tex_width <= 0 || tex_height <= 0)
    {
        return;
    }

    float const inset_u = K_TEXEL_INSET / static_cast<float>(tex_width);
    float const inset_v = K_TEXEL_INSET / static_cast<float>(tex_height);

    Vector2 const cell_size   = m_grid->gridcomponent.GetCellSize();
    Vector2 const grid_scale  = m_grid->transformcomponent.GetScale();
    Vector2 const layer_scale = m_transform.GetScale();

    // Every tile is drawn as a sprite, one cell wide, cut from the tilesheet. One transform and one
    // sprite are reused for all tiles: Renderer2D copies what it needs each time Submit is called.
    Transform2D tile_transform;
    tile_transform.SetScale(Vector2{cell_size.x * grid_scale.x * layer_scale.x, cell_size.y * grid_scale.y * layer_scale.y});
    tile_transform.SetRotation(m_grid->transformcomponent.GetRotation() + m_transform.GetRotation());

    struct TileState
    {
        MaterialPtr  SpriteMaterial;
        SortingLayer Layer;
        bool         Visible;
        Vector2      UvMin;
        Vector2      UvMax;
    };

    TileState tile_state
    {
        .SpriteMaterial = m_tilemaprenderer.material,
        .Layer = m_tilemaprenderer.layer,
        .Visible = true
    };

    TileSet const&   tile_set = m_tilemaprenderer.tileSet;
    Vector2Int const size    = m_map.GetSize();

    for (int y = 0; y < size.y; ++y)
    {
        for (int x = 0; x < size.x; ++x)
        {
            Vector2Int const cell{ x, y };

            // Skip empty cells, IDs that are not on the tilesheet, and tiles hidden with SetTileVisible.
            int const id = m_map.GetTile(cell);
            if (!tile_set.IsValidTile(id) || !m_map.IsTileVisible(cell))
            {
                continue;
            }

            TileUVRect const uv = tile_set.GetTileUVRect(id);
            tile_state.UvMin     = Vector2{uv.min.x + inset_u, uv.min.y + inset_v};
            tile_state.UvMax     = Vector2{uv.max.x - inset_u, uv.max.y - inset_v};
            tile_transform.SetPosition(GetCellCenterWorld(cell));

            Renderer2D::Submit(tile_transform, tile_state);
        }
    }
}
