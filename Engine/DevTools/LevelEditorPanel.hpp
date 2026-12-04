/**
 * @file  LevelEditorPanel.hpp
 * @author Damian Lee
 * @brief DevTools panel for editing a scene file: place, move and tweak objects, and paint tile maps.
 */
#pragma once
#include "DevTools/DevPanel.hpp"
#include "DevTools/JsonTreeView.hpp"
#include "Renderer/Texture/Texture.hpp"
#include <glm/glm.hpp>
#include <imgui.h>
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Edits a scene file from data/scenes/ on top of the running game, seen through the scene's first camera.
//
// Objects tab: every "gameobjects" entry is drawn as a box (its prefab's scale) at its position.
// Click a box to select it, drag to move it, or pick a prefab and click in the world to place a
// copy. The inspector edits the selected entry's prefab, position and any other values. Saving
// writes the scene file and reloads the running scene from it (DevTools::RequestSceneReload).
//
// Tiles tab: paint the CSV of one of the scene's tile maps with tiles picked from its tileset.
// Left-click paints, right-click erases, Alt+click picks the tile under the mouse. Each stroke is
// written to the CSV when the mouse is released, and the running game reloads it straight away.
//
// Ctrl+Z / Ctrl+Y undo and redo both kinds of change; Ctrl+S saves the scene file.
class LevelEditorPanel final : public DevPanel
{
public:
    LevelEditorPanel();

    [[nodiscard]] char const* GetName() const override { return "Level Editor"; }
    void Draw(Scene& scene) override;

private:
    using Json = nlohmann::ordered_json;

    // A tile map entry of the scene, with its prefab's values and the entry's own values on top.
    struct TileMapInfo
    {
        std::string Csv;
        std::string TextureName;
        int         TileSizeInPixels = 32;
        float       CellSize = 1.0f;
        glm::vec2   Position{ 0.0f };
    };

    // An object's outline on screen: its scale around its position, turned by its rotation.
    struct ScreenBox
    {
        std::array<ImVec2, 4> Corners;  // top-left, top-right, bottom-right, bottom-left of the object
        ImVec2                Centre;

        [[nodiscard]] bool   Contains(ImVec2 point) const;
        void                 Draw(ImDrawList* draw_list, ImU32 color, float thickness) const;
        // A line from the centre to the object's own top edge, showing which way it faces.
        void                 DrawUpTick(ImDrawList* draw_list, ImU32 color) const;
        [[nodiscard]] ImVec2 LabelAnchor() const;
    };

    // Everything undo can restore.
    struct Snapshot
    {
        Json             Document;
        std::vector<int> Tiles;
    };

    // ---- files ----
    void RefreshFileLists();
    void RequestOpenScene(std::filesystem::path const& relative_path);
    void OpenScene(std::filesystem::path const& relative_path);
    bool SaveScene();
    void DrawToolbar();
    void DrawUnsavedChangesPopup();

    // ---- prefabs and entries ----
    [[nodiscard]] Json const* FindPrefabComponents(std::string const& prefab_name) const;
    [[nodiscard]] glm::vec2   GetEntryVector(Json const& entry, char const* key, glm::vec2 fallback) const;
    void                      SetEntryPosition(Json& entry, glm::vec2 position);
    // The entry's "rotation" in radians (its own, else its prefab's, else 0), as Transform2D stores it.
    [[nodiscard]] float       GetEntryRotation(Json const& entry) const;
    void                      SetEntryRotation(Json& entry, float radians);
    [[nodiscard]] Json&       GameObjects();
    [[nodiscard]] Json&       TileMaps();
    [[nodiscard]] glm::vec2   Snap(glm::vec2 position) const;

    // ---- world <-> screen through the scene's first camera ----
    bool                    UpdateView(Scene const& scene);
    [[nodiscard]] ImVec2    WorldToScreen(glm::vec2 world) const;
    [[nodiscard]] glm::vec2 ScreenToWorld(ImVec2 screen) const;
    [[nodiscard]] bool      IsMouseOverWorld() const;
    // The outline of an object at `position` with this scale and rotation (radians).
    [[nodiscard]] ScreenBox MakeScreenBox(glm::vec2 position, glm::vec2 scale, float rotation) const;

    // ---- objects ----
    void DrawObjectsTab();
    void DrawPrefabList();
    void DrawEntryList();
    void DrawInspector();
    void DrawObjectsInWorld();
    void DuplicateSelected();
    void DeleteSelected();

    // ---- tiles ----
    void SelectTileMap(int index);
    bool LoadTiles();
    void DrawTilesTab();
    void DrawTilePalette();
    void DrawTilesInWorld();
    void PaintLine(glm::ivec2 from, glm::ivec2 to, int tile_id);
    void SetTile(glm::ivec2 cell, int tile_id);
    [[nodiscard]] int  GetTile(glm::ivec2 cell) const;
    [[nodiscard]] bool IsCellInside(glm::ivec2 cell) const;
    [[nodiscard]] glm::ivec2 WorldToCell(glm::vec2 world) const;
    void DrawTileImage(ImDrawList* draw_list, int tile_id, ImVec2 top_left, ImVec2 bottom_right, ImU32 tint) const;
    bool WriteTiles();

    // ---- live sprites ----
    // Until the scene is saved (and reloaded), "gameobjects" entry i is the scene's GameObject i, as
    // SceneFactory creates them in order. Checks that every entry still lines up (enough objects,
    // same sprite texture) and remembers the answer in m_live_matches.
    void CheckLiveMatches();
    // Moves the live GameObject of entry `index` to the entry's position and rotation, so its sprite
    // follows the box. Stops following (until the next save) if the object no longer lines up.
    void SyncLiveObject(int index);
    [[nodiscard]] std::string EntryTexture(Json const& entry) const;

    // ---- undo ----
    void MarkEdited();
    void CommitIfIdle();
    void Undo();
    void Redo();
    void Restore(Snapshot const& snapshot);
    void ClearHistory();

    // Files
    std::vector<std::filesystem::path> m_scene_files;     // relative to data/scenes/
    std::filesystem::path              m_open_scene;       // relative to data/scenes/; empty if none
    std::filesystem::path              m_pending_open;     // scene to open once the unsaved prompt is answered
    Json                               m_document;
    Json                               m_saved_document;   // as last loaded or saved, to tell if there are changes
    bool                               m_use_crlf = false;
    std::string                        m_status;

    // Prefabs: name -> "components" of data/prefabs/<name>.json
    std::map<std::string, Json> m_prefabs;
    std::vector<std::string>    m_object_prefabs;          // prefabs without a tile map
    std::string                 m_place_prefab;            // prefab placed by clicking the world; empty = select mode
    std::string                 m_entry_filter;

    // View
    bool      m_has_view = false;
    glm::mat4 m_view_projection{ 1.0f };
    glm::mat4 m_inverse_view_projection{ 1.0f };
    glm::vec4 m_viewport{ 0.0f };                          // camera area in framebuffer pixels, from the bottom-left
    ImVec2    m_framebuffer_scale{ 1.0f, 1.0f };
    float     m_framebuffer_height = 0.0f;

    // Objects
    int          m_selected = -1;                          // index into "gameobjects"; -1 = none
    bool         m_dragging = false;
    glm::vec2    m_drag_offset{ 0.0f };                    // entry position minus mouse position when the drag started
    bool         m_snap = true;
    float        m_snap_step = 0.05f;
    bool         m_show_labels = false;
    JsonTreeView m_inspector_tree;

    // Tiles
    int              m_tile_map_index = -1;                // index into "tilemaps"; -1 = none
    TileMapInfo      m_tile_map;
    TexturePtr       m_tileset;
    std::vector<int> m_tiles;                              // CSV order: first line first, so row 0 is the top
    glm::ivec2       m_map_size{ 0 };                      // columns, rows
    bool             m_tiles_use_crlf = true;
    int              m_brush_tile = 0;
    float            m_palette_zoom = 1.0f;
    bool             m_painting = false;
    glm::ivec2       m_last_paint_cell{ 0 };

    // Live sprites
    Scene* m_scene = nullptr;            // the running scene, set at the start of each Draw
    bool   m_live_matches = false;       // entries line up with the scene's GameObjects
    bool   m_live_check_pending = true;  // check again next frame (a scene was opened, saved or reloaded)

    // Undo
    std::vector<Snapshot> m_undo;
    std::vector<Snapshot> m_redo;
    Snapshot              m_committed;                     // state after the last finished change
    bool                  m_has_uncommitted = false;
};
