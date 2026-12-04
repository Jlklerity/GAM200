/**
 * @file  LevelEditorPanel.cpp
 * @author Damian Lee & Teo Zijie
 * @brief DevTools panel for editing a scene file: place, move and tweak objects, and paint tile maps.
 */
#ifdef ENGINE_DEVTOOLS // the header includes imgui.h, which only DevTools builds have
#include "DevTools/LevelEditorPanel.hpp"
#include "Components/Scene.hpp"
#include "DevTools/DevTools.hpp"
#include "DevTools/JsonFormat.hpp"
#include "DevTools/ProjectFiles.hpp"
#include "Logging/Logger.hpp"
#include "DevTools/TileMapCsv.hpp"
#include <imgui_stdlib.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
    using Json = nlohmann::ordered_json;

    constexpr float       G_LIST_WIDTH = 260.0f;
    constexpr std::size_t G_MAX_UNDO = 100;
    constexpr int         G_EMPTY_TILE = -1;
    constexpr float       G_MIN_MARKER_PIXELS = 8.0f; // tiny objects still get a box this big to click

    ImU32 const g_MARKER_COLOR = IM_COL32(80, 200, 255, 160);
    ImU32 const g_HOVER_COLOR = IM_COL32(255, 255, 255, 230);
    ImU32 const g_SELECTED_COLOR = IM_COL32(255, 210, 60, 255);
    ImU32 const g_GHOST_COLOR = IM_COL32(120, 255, 120, 200);
    ImU32 const g_MAP_BOUNDS_COLOR = IM_COL32(255, 255, 255, 90);
    ImU32 const g_LABEL_COLOR = IM_COL32(255, 255, 255, 255);
    ImU32 const g_LABEL_BACKGROUND = IM_COL32(0, 0, 0, 160);
    ImVec4 const g_ERROR_COLOR{ 1.0f, 0.45f, 0.4f, 1.0f };

    // Saved positions are rounded to this many decimals, so files read 1.35, not 1.35000002.
    double RoundForFile(float value)
    {
        return std::round(static_cast<double>(value) * 10000.0) / 10000.0;
    }

    // [x, y] from a JSON array of two numbers, or nothing.
    bool ReadVector2(Json const& value, glm::vec2& out)
    {
        if (!value.is_array() || value.size() != 2 || !value[0].is_number() || !value[1].is_number())
        {
            return false;
        }
        out = glm::vec2{ value[0].get<float>(), value[1].get<float>() };
        return true;
    }

    std::string EntryPrefab(Json const& entry)
    {
        auto const it = entry.find("prefab");
        return it != entry.end() && it->is_string() ? it->get<std::string>() : std::string{};
    }

    void DrawLabel(ImDrawList* draw_list, ImVec2 position, std::string const& text)
    {
        ImVec2 const size = ImGui::CalcTextSize(text.c_str());
        ImVec2 const top_left{ position.x - size.x * 0.5f, position.y - size.y - 2.0f };
        draw_list->AddRectFilled(ImVec2(top_left.x - 2.0f, top_left.y - 1.0f),
                                 ImVec2(top_left.x + size.x + 2.0f, top_left.y + size.y + 1.0f), g_LABEL_BACKGROUND);
        draw_list->AddText(top_left, g_LABEL_COLOR, text.c_str());
    }
}

LevelEditorPanel::LevelEditorPanel()
{
    IsOpen = false; // opened from the Tools menu
    RefreshFileLists();
}

void LevelEditorPanel::Draw(Scene& scene)
{
    m_has_view = UpdateView(scene);
    m_scene = &scene;
    if (m_live_check_pending && !m_open_scene.empty())
    {
        // After an open or a save the game has (re)loaded the scene, so check that entries line up again.
        CheckLiveMatches();
        m_live_check_pending = false;
    }

    ImGuiInputFlags const global = ImGuiInputFlags_RouteGlobal;
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, global))
    {
        Undo();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, global))
    {
        Redo();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, global) && !m_open_scene.empty())
    {
        SaveScene();
    }

    DrawToolbar();

    if (!m_open_scene.empty() && ImGui::BeginTabBar("modes"))
    {
        if (ImGui::BeginTabItem("Objects"))
        {
            DrawObjectsTab();
            DrawObjectsInWorld();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Tiles"))
        {
            DrawTilesTab();
            DrawTilesInWorld();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    DrawUnsavedChangesPopup();
    CommitIfIdle();
}

// ---------------------------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------------------------

void LevelEditorPanel::RefreshFileLists()
{
    m_scene_files = ProjectFiles::ListFiles(ProjectFiles::DataSourceRoot() / "scenes", ".json");

    m_prefabs.clear();
    m_object_prefabs.clear();
    std::filesystem::path const prefab_root = ProjectFiles::DataSourceRoot() / "prefabs";
    for (std::filesystem::path const& file : ProjectFiles::ListFiles(prefab_root, ".json"))
    {
        std::optional<std::string> const text = ProjectFiles::ReadText(prefab_root / file);
        if (!text)
        {
            continue;
        }
        Json prefab = Json::parse(*text, nullptr, false);
        if (prefab.is_discarded() || !prefab.is_object())
        {
            continue;
        }

        std::string const name = file.stem().generic_string();
        Json components = prefab.contains("components") ? prefab["components"] : Json::object();
        if (!components.contains("tilemap"))
        {
            m_object_prefabs.push_back(name);
        }
        m_prefabs[name] = std::move(components);
    }
}

void LevelEditorPanel::RequestOpenScene(std::filesystem::path const& relative_path)
{
    if (relative_path == m_open_scene)
    {
        return;
    }
    if (m_document != m_saved_document)
    {
        m_pending_open = relative_path; // DrawUnsavedChangesPopup asks first
    }
    else
    {
        OpenScene(relative_path);
    }
}

void LevelEditorPanel::OpenScene(std::filesystem::path const& relative_path)
{
    std::filesystem::path const path = ProjectFiles::DataSourceRoot() / "scenes" / relative_path;
    std::optional<std::string> const text = ProjectFiles::ReadText(path);
    Json document = text ? Json::parse(*text, nullptr, false) : Json{};
    if (!text || document.is_discarded() || !document.is_object())
    {
        m_status = "Cannot open " + path.generic_string() + (text ? " (not valid JSON; fix it in the JSON Editor)" : "");
        return;
    }

    m_open_scene = relative_path;
    m_document = std::move(document);
    m_saved_document = m_document;
    m_use_crlf = ProjectFiles::UsesCrlf(*text);
    m_selected = -1;
    m_dragging = false;
    m_place_prefab.clear();
    m_status = "Opened " + relative_path.generic_string();
    m_live_check_pending = true; // sprites only follow if this is the scene the game is running

    m_tile_map_index = -1;
    m_tiles.clear();
    m_tileset.reset();
    if (!TileMaps().empty())
    {
        SelectTileMap(0);
    }
    ClearHistory();
}

bool LevelEditorPanel::SaveScene()
{
    std::filesystem::path const relative = std::filesystem::path{ "scenes" } / m_open_scene;
    std::string const error = ProjectFiles::SaveDataFile(relative, JsonFormat::Format(m_document, m_use_crlf));
    if (!error.empty())
    {
        m_status = "Not saved: " + error;
        LOG_ERROR(LogCategory::Serialization, "LevelEditorPanel: " + m_status);
        return false;
    }
    m_saved_document = m_document;
    m_status = "Saved " + m_open_scene.generic_string() + "; the scene reloaded with it";
    LOG_INFO(LogCategory::Serialization, "LevelEditorPanel: saved " + relative.generic_string());
    // Hot reload: rebuild the running scene from the saved file, so moved, added and removed objects
    // show in the game. Tile strokes don't need this; the game reloads a saved CSV by itself.
    DevTools::RequestSceneReload();
    m_live_check_pending = true; // the reloaded scene matches the file, so sprites can follow again
    return true;
}

// ---------------------------------------------------------------------------------------------
// Live sprites
// ---------------------------------------------------------------------------------------------

std::string LevelEditorPanel::EntryTexture(Json const& entry) const
{
    // The entry's own sprite texture wins over its prefab's, as in SceneFactory.
    auto const sprite = entry.find("sprite");
    if (sprite != entry.end() && sprite->is_object() && sprite->contains("texture") && (*sprite)["texture"].is_string())
    {
        return (*sprite)["texture"].get<std::string>();
    }

    Json const* const components = FindPrefabComponents(EntryPrefab(entry));
    if (components != nullptr && components->contains("sprite"))
    {
        Json const& prefab_sprite = (*components)["sprite"];
        if (prefab_sprite.contains("texture") && prefab_sprite["texture"].is_string())
        {
            return prefab_sprite["texture"].get<std::string>();
        }
    }
    return {};
}

namespace
{
    // The file a live GameObject's sprite was loaded from, or empty.
    std::string LiveTexture(GameObject const& gameobject)
    {
        MaterialPtr const& material = gameobject.GetSpriteRenderer().SpriteMaterial;
        TexturePtr const texture = material ? material->GetDiffuseTexture() : nullptr;
        return texture ? texture->GetFileName() : std::string{};
    }
}

void LevelEditorPanel::CheckLiveMatches()
{
    m_live_matches = false;
    if (m_scene == nullptr)
    {
        return;
    }

    Json& entries = GameObjects();
    std::deque<GameObject> const& live = m_scene->GetGameObjects();
    if (live.size() < entries.size())
    {
        return; // the game made fewer objects: another scene, or one was skipped
    }

    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (LiveTexture(live[i]) != EntryTexture(entries[i]))
        {
            return; // not the same object
        }
    }
    m_live_matches = true;
}

void LevelEditorPanel::SyncLiveObject(int index)
{
    if (!m_live_matches || m_scene == nullptr || index < 0)
    {
        return;
    }

    Json& entries = GameObjects();
    std::size_t const i = static_cast<std::size_t>(index);
    if (i >= entries.size() || i >= m_scene->GetGameObjects().size() ||
        LiveTexture(m_scene->GetGameObjects()[i]) != EntryTexture(entries[i]))
    {
        m_live_matches = false; // lined up no longer; the next save makes the game match the file again
        return;
    }

    Transform2D& transform = m_scene->GetGameObjects(i).GetTransform();
    transform.SetPosition(GetEntryVector(entries[i], "position", glm::vec2{ 0.0f }));
    transform.SetRotation(GetEntryRotation(entries[i]));
}

void LevelEditorPanel::DrawToolbar()
{
    bool const dirty = m_document != m_saved_document;
    std::string const preview = m_open_scene.empty() ? "(pick a scene)" : m_open_scene.generic_string() + (dirty ? " *" : "");
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::BeginCombo("##scene", preview.c_str()))
    {
        for (std::filesystem::path const& file : m_scene_files)
        {
            if (ImGui::Selectable(file.generic_string().c_str(), file == m_open_scene))
            {
                RequestOpenScene(file);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh"))
    {
        RefreshFileLists();
    }
    ImGui::SetItemTooltip("Re-read the scene and prefab lists");

    if (m_open_scene.empty())
    {
        if (!m_status.empty())
        {
            ImGui::TextWrapped("%s", m_status.c_str());
        }
        return;
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(!dirty);
    if (ImGui::Button("Save"))
    {
        SaveScene();
    }
    ImGui::SetItemTooltip("Ctrl+S");
    ImGui::SameLine();
    if (ImGui::Button("Revert"))
    {
        std::filesystem::path const scene = m_open_scene;
        m_open_scene.clear();
        OpenScene(scene);
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::BeginDisabled(m_undo.empty() && !m_has_uncommitted);
    if (ImGui::Button("Undo"))
    {
        Undo();
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Ctrl+Z");
    ImGui::SameLine();
    ImGui::BeginDisabled(m_redo.empty());
    if (ImGui::Button("Redo"))
    {
        Redo();
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Ctrl+Y");

    if (!m_status.empty())
    {
        ImGui::SameLine();
        ImGui::TextDisabled("| %s", m_status.c_str());
    }
    if (!m_has_view)
    {
        ImGui::TextColored(g_ERROR_COLOR, "The scene has no camera, so nothing can be shown or clicked in the world.");
    }
}

void LevelEditorPanel::DrawUnsavedChangesPopup()
{
    if (!m_pending_open.empty() && !ImGui::IsPopupOpen("Unsaved scene"))
    {
        ImGui::OpenPopup("Unsaved scene");
    }
    if (!ImGui::BeginPopupModal("Unsaved scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::Text("%s has unsaved object changes.", m_open_scene.generic_string().c_str());
    bool answered = false;
    if (ImGui::Button("Save"))
    {
        if (SaveScene())
        {
            OpenScene(m_pending_open);
        }
        answered = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Discard"))
    {
        OpenScene(m_pending_open);
        answered = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        answered = true;
    }

    if (answered)
    {
        m_pending_open.clear();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

// ---------------------------------------------------------------------------------------------
// Prefabs and entries
// ---------------------------------------------------------------------------------------------

LevelEditorPanel::Json const* LevelEditorPanel::FindPrefabComponents(std::string const& prefab_name) const
{
    auto const it = m_prefabs.find(prefab_name);
    return it != m_prefabs.end() ? &it->second : nullptr;
}

glm::vec2 LevelEditorPanel::GetEntryVector(Json const& entry, char const* key, glm::vec2 fallback) const
{
    // The entry's own value wins over its prefab's, as in SceneFactory.
    glm::vec2 value = fallback;
    auto const transform = entry.find("transform");
    if (transform != entry.end() && transform->contains(key) && ReadVector2((*transform)[key], value))
    {
        return value;
    }

    Json const* const components = FindPrefabComponents(EntryPrefab(entry));
    if (components != nullptr && components->contains("transform"))
    {
        Json const& prefab_transform = (*components)["transform"];
        if (prefab_transform.contains(key))
        {
            ReadVector2(prefab_transform[key], value);
        }
    }
    return value;
}

void LevelEditorPanel::SetEntryPosition(Json& entry, glm::vec2 position)
{
    Json& transform = entry["transform"];
    if (!transform.is_object())
    {
        transform = Json::object();
    }
    transform["position"] = Json::array({ RoundForFile(position.x), RoundForFile(position.y) });
    MarkEdited();
}

float LevelEditorPanel::GetEntryRotation(Json const& entry) const
{
    // The entry's own value wins over its prefab's, as in SceneFactory.
    auto const transform = entry.find("transform");
    if (transform != entry.end() && transform->contains("rotation") && (*transform)["rotation"].is_number())
    {
        return (*transform)["rotation"].get<float>();
    }

    Json const* const components = FindPrefabComponents(EntryPrefab(entry));
    if (components != nullptr && components->contains("transform"))
    {
        Json const& prefab_transform = (*components)["transform"];
        if (prefab_transform.contains("rotation") && prefab_transform["rotation"].is_number())
        {
            return prefab_transform["rotation"].get<float>();
        }
    }
    return 0.0f;
}

void LevelEditorPanel::SetEntryRotation(Json& entry, float radians)
{
    Json& transform = entry["transform"];
    if (!transform.is_object())
    {
        transform = Json::object();
    }
    // Radians, like Transform2D. More decimals than positions so 90 degrees reads back as 90.0.
    transform["rotation"] = std::round(static_cast<double>(radians) * 1000000.0) / 1000000.0;
    MarkEdited();
}

LevelEditorPanel::Json& LevelEditorPanel::GameObjects()
{
    Json& list = m_document["gameobjects"];
    if (!list.is_array())
    {
        list = Json::array();
    }
    return list;
}

LevelEditorPanel::Json& LevelEditorPanel::TileMaps()
{
    Json& list = m_document["tilemaps"];
    if (!list.is_array())
    {
        list = Json::array();
    }
    return list;
}

glm::vec2 LevelEditorPanel::Snap(glm::vec2 position) const
{
    if (!m_snap || m_snap_step <= 0.0f)
    {
        return position;
    }
    return glm::vec2{ std::round(position.x / m_snap_step) * m_snap_step, std::round(position.y / m_snap_step) * m_snap_step };
}

// ---------------------------------------------------------------------------------------------
// World <-> screen
// ---------------------------------------------------------------------------------------------

bool LevelEditorPanel::UpdateView(Scene const& scene)
{
    if (scene.GetCameras().empty())
    {
        return false;
    }

    ImGuiIO const& io = ImGui::GetIO();
    m_framebuffer_scale = io.DisplayFramebufferScale;
    int const width = static_cast<int>(io.DisplaySize.x * m_framebuffer_scale.x);
    int const height = static_cast<int>(io.DisplaySize.y * m_framebuffer_scale.y);
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    // The first camera shows the world; later ones are usually UI overlays.
    Camera2D const& camera = scene.GetCameras().front();
    m_view_projection = camera.GetViewProjection(width, height);
    m_inverse_view_projection = glm::inverse(m_view_projection);
    glm::ivec4 const pixels = camera.GetViewportPixels(width, height);
    m_viewport = glm::vec4{ pixels };
    m_framebuffer_height = static_cast<float>(height);
    return m_viewport.z > 0.0f && m_viewport.w > 0.0f;
}

ImVec2 LevelEditorPanel::WorldToScreen(glm::vec2 world) const
{
    glm::vec4 const clip = m_view_projection * glm::vec4{ world, 0.0f, 1.0f };
    float const pixel_x = m_viewport.x + (clip.x * 0.5f + 0.5f) * m_viewport.z;
    float const pixel_y_up = m_viewport.y + (clip.y * 0.5f + 0.5f) * m_viewport.w;
    return ImVec2(pixel_x / m_framebuffer_scale.x, (m_framebuffer_height - pixel_y_up) / m_framebuffer_scale.y);
}

glm::vec2 LevelEditorPanel::ScreenToWorld(ImVec2 screen) const
{
    float const pixel_x = screen.x * m_framebuffer_scale.x;
    float const pixel_y_up = m_framebuffer_height - screen.y * m_framebuffer_scale.y;
    glm::vec4 const ndc{ (pixel_x - m_viewport.x) / m_viewport.z * 2.0f - 1.0f,
                         (pixel_y_up - m_viewport.y) / m_viewport.w * 2.0f - 1.0f, 0.0f, 1.0f };
    glm::vec4 const world = m_inverse_view_projection * ndc;
    return glm::vec2{ world.x, world.y };
}

bool LevelEditorPanel::IsMouseOverWorld() const
{
    // The middle of the DevTools dock space lets the mouse through to the game; panels capture it.
    return m_has_view && !ImGui::GetIO().WantCaptureMouse && ImGui::IsMousePosValid();
}

// ---------------------------------------------------------------------------------------------
// Objects
// ---------------------------------------------------------------------------------------------

void LevelEditorPanel::DrawObjectsTab()
{
    if (ImGui::IsKeyPressed(ImGuiKey_Escape) || (IsMouseOverWorld() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
    {
        m_place_prefab.clear();
    }
    if (!ImGui::GetIO().WantTextInput && m_selected >= 0)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Delete))
        {
            DeleteSelected();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D, ImGuiInputFlags_RouteGlobal))
        {
            DuplicateSelected();
        }
    }

    ImGui::BeginChild("lists", ImVec2(G_LIST_WIDTH, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
    DrawPrefabList();
    DrawEntryList();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("inspector");
    DrawInspector();
    ImGui::EndChild();
}

void LevelEditorPanel::DrawPrefabList()
{
    ImGui::SeparatorText("Place");
    ImGui::Checkbox("Snap", &m_snap);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.0f);
    ImGui::DragFloat("##snap_step", &m_snap_step, 0.005f, 0.005f, 10.0f, "%.3f");
    ImGui::SameLine();
    ImGui::Checkbox("Labels", &m_show_labels);

    if (m_place_prefab.empty())
    {
        ImGui::TextDisabled("Pick a prefab, then click in the world.");
    }
    else
    {
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "Placing %s (select it again to stop)", m_place_prefab.c_str());
    }

    ImGui::BeginChild("prefabs", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 6.0f), ImGuiChildFlags_FrameStyle);
    for (std::string const& name : m_object_prefabs)
    {
        if (ImGui::Selectable(name.c_str(), name == m_place_prefab))
        {
            m_place_prefab = name == m_place_prefab ? std::string{} : name;
        }
    }
    if (m_object_prefabs.empty())
    {
        ImGui::TextDisabled("No object prefabs in data/prefabs");
    }
    ImGui::EndChild();
}

void LevelEditorPanel::DrawEntryList()
{
    Json& entries = GameObjects();
    ImGui::SeparatorText(("Objects (" + std::to_string(entries.size()) + ")").c_str());
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##entry_filter", "filter by prefab", &m_entry_filter);

    ImGui::BeginChild("entries", ImVec2(0.0f, 0.0f), ImGuiChildFlags_FrameStyle);
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        std::string const prefab = EntryPrefab(entries[i]);
        if (!m_entry_filter.empty() && prefab.find(m_entry_filter) == std::string::npos)
        {
            continue;
        }

        glm::vec2 const position = GetEntryVector(entries[i], "position", glm::vec2{ 0.0f });
        char label[160];
        std::snprintf(label, sizeof(label), "%zu  %s  (%.2f, %.2f)##%zu", i, prefab.c_str(),
                      static_cast<double>(position.x), static_cast<double>(position.y), i);
        bool const selected = static_cast<int>(i) == m_selected;
        if (ImGui::Selectable(label, selected))
        {
            m_selected = static_cast<int>(i);
        }
        if (selected && ImGui::IsWindowAppearing())
        {
            ImGui::SetScrollHereY();
        }
    }
    ImGui::EndChild();
}

void LevelEditorPanel::DrawInspector()
{
    Json& entries = GameObjects();
    if (m_selected < 0 || m_selected >= static_cast<int>(entries.size()))
    {
        m_selected = -1;
        ImGui::TextDisabled("Select an object in the list or click its box in the world.");
        ImGui::TextDisabled("Delete removes it, Ctrl+D duplicates it, drag it to move it.");
        return;
    }
    Json& entry = entries[static_cast<std::size_t>(m_selected)];

    ImGui::Text("Object %d", m_selected);
    ImGui::SameLine();
    if (ImGui::SmallButton("Duplicate"))
    {
        // Inserting the copy can move every entry, so `entry` may no longer be valid; draw the copy next frame.
        DuplicateSelected();
        return;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Delete"))
    {
        DeleteSelected();
        return;
    }

    std::string const prefab = EntryPrefab(entry);
    if (ImGui::BeginCombo("Prefab", prefab.c_str()))
    {
        for (std::string const& name : m_object_prefabs)
        {
            if (ImGui::Selectable(name.c_str(), name == prefab))
            {
                entry["prefab"] = name;
                MarkEdited();
                SyncLiveObject(m_selected); // a different sprite no longer lines up, so this stops following
            }
        }
        ImGui::EndCombo();
    }

    glm::vec2 position = GetEntryVector(entry, "position", glm::vec2{ 0.0f });
    if (ImGui::DragFloat2("Position", &position.x, 0.01f, 0.0f, 0.0f, "%.3f"))
    {
        SetEntryPosition(entry, position);
        SyncLiveObject(m_selected);
    }

    // Shown in degrees, saved in radians; counter-clockwise is positive, as in Transform2D.
    float const rotation_degrees = glm::degrees(GetEntryRotation(entry));
    float edited_degrees = rotation_degrees;
    bool rotation_changed = ImGui::DragFloat("Rotation", &edited_degrees, 0.5f, 0.0f, 0.0f, "%.1f deg");
    ImGui::SameLine();
    if (ImGui::SmallButton("-90")) { edited_degrees = rotation_degrees - 90.0f; rotation_changed = true; }
    ImGui::SameLine();
    if (ImGui::SmallButton("+90")) { edited_degrees = rotation_degrees + 90.0f; rotation_changed = true; }
    if (rotation_changed)
    {
        // Kept between -180 and 180, so turning past a full circle doesn't grow the number.
        SetEntryRotation(entry, glm::radians(std::remainder(edited_degrees, 360.0f)));
        SyncLiveObject(m_selected);
    }
    ImGui::TextDisabled(m_live_matches ? "Its sprite in the game follows; save to apply it fully (AI, spawn point)."
                                       : "Objects were added, removed or changed: sprites follow again after you save.");

    ImGui::SeparatorText("All values of this entry");
    ImGui::TextDisabled("Values here replace the prefab's. Right-click to add or remove one.");
    if (m_inspector_tree.Draw("entry", entry, prefab.empty() ? "entry" : prefab.c_str()))
    {
        MarkEdited();
        SyncLiveObject(m_selected);
    }
}

void LevelEditorPanel::DrawObjectsInWorld()
{
    if (!m_has_view)
    {
        return;
    }

    ImDrawList* const draw_list = ImGui::GetBackgroundDrawList();
    Json& entries = GameObjects();
    bool const mouse_over_world = IsMouseOverWorld();
    ImVec2 const mouse = ImGui::GetMousePos();
    glm::vec2 const mouse_world = ScreenToWorld(mouse);

    auto const build_boxes = [&]()
    {
        std::vector<ScreenBox> result;
        result.reserve(entries.size());
        for (Json const& entry : entries)
        {
            result.push_back(MakeScreenBox(GetEntryVector(entry, "position", glm::vec2{ 0.0f }),
                                           GetEntryVector(entry, "scale", glm::vec2{ 1.0f }), GetEntryRotation(entry)));
        }
        return result;
    };

    // The topmost entry under the mouse is hovered.
    int hovered = -1;
    std::vector<ScreenBox> boxes = build_boxes();
    for (std::size_t i = 0; i < boxes.size(); ++i)
    {
        // Later entries are drawn on top, so the last match wins.
        if (mouse_over_world && boxes[i].Contains(mouse))
        {
            hovered = static_cast<int>(i);
        }
    }

    // Mouse: place, select, drag.
    if (mouse_over_world && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (!m_place_prefab.empty())
        {
            Json entry = Json::object();
            entry["prefab"] = m_place_prefab;
            entries.push_back(std::move(entry));
            m_selected = static_cast<int>(entries.size()) - 1;
            m_live_matches = false; // the game has no object for it until the scene is saved
            SetEntryPosition(entries.back(), Snap(mouse_world));
        }
        else
        {
            m_selected = hovered;
            if (hovered >= 0)
            {
                m_dragging = true;
                m_drag_offset = GetEntryVector(entries[static_cast<std::size_t>(hovered)], "position", glm::vec2{ 0.0f }) - mouse_world;
            }
        }
    }
    if (m_dragging)
    {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || m_selected < 0 || m_selected >= static_cast<int>(entries.size()))
        {
            m_dragging = false;
        }
        else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f))
        {
            Json& entry = entries[static_cast<std::size_t>(m_selected)];
            glm::vec2 const target = Snap(mouse_world + m_drag_offset);
            if (target != GetEntryVector(entry, "position", glm::vec2{ 0.0f }))
            {
                SetEntryPosition(entry, target);
                SyncLiveObject(m_selected); // the sprite follows the box
            }
        }
    }

    // Placing adds an entry and dragging moves one, so the boxes are worked out again for drawing:
    // drawing with the old list read past its end for a just-placed entry and crashed.
    boxes = build_boxes();

    // Draw: all boxes, then hovered and selected on top, then the ghost of the prefab being placed.
    for (std::size_t i = 0; i < boxes.size(); ++i)
    {
        int const index = static_cast<int>(i);
        if (index == m_selected || index == hovered)
        {
            continue;
        }
        boxes[i].Draw(draw_list, g_MARKER_COLOR, 1.0f);
        if (m_show_labels)
        {
            DrawLabel(draw_list, boxes[i].LabelAnchor(), EntryPrefab(entries[i]));
        }
    }
    for (int const index : { hovered, m_selected })
    {
        if (index < 0 || index >= static_cast<int>(boxes.size()))
        {
            continue;
        }
        ScreenBox const& box = boxes[static_cast<std::size_t>(index)];
        box.Draw(draw_list, index == m_selected ? g_SELECTED_COLOR : g_HOVER_COLOR, 2.0f);
        if (index == m_selected)
        {
            box.DrawUpTick(draw_list, g_SELECTED_COLOR); // shows which way it is turned
        }
        DrawLabel(draw_list, box.LabelAnchor(), std::to_string(index) + " " + EntryPrefab(entries[static_cast<std::size_t>(index)]));
    }
    if (!m_place_prefab.empty() && mouse_over_world)
    {
        Json ghost = Json::object();
        ghost["prefab"] = m_place_prefab;
        ScreenBox const box = MakeScreenBox(Snap(mouse_world), GetEntryVector(ghost, "scale", glm::vec2{ 1.0f }),
                                            GetEntryRotation(ghost));
        box.Draw(draw_list, g_GHOST_COLOR, 2.0f);
        DrawLabel(draw_list, box.LabelAnchor(), m_place_prefab);
    }
}

LevelEditorPanel::ScreenBox LevelEditorPanel::MakeScreenBox(glm::vec2 position, glm::vec2 scale, float rotation) const
{
    // At least g_MIN_MARKER_PIXELS across on screen, so tiny objects can still be clicked.
    float const pixels_per_unit = std::abs(WorldToScreen(position + glm::vec2{ 1.0f, 0.0f }).x - WorldToScreen(position).x);
    float const min_half = pixels_per_unit > 0.0f ? G_MIN_MARKER_PIXELS * 0.5f / pixels_per_unit : 0.0f;
    glm::vec2 const half = glm::max(glm::abs(scale) * 0.5f, glm::vec2{ min_half });

    // Corners turned by the rotation (counter-clockwise, as Transform2D), starting at the top-left.
    float const cos_r = std::cos(rotation);
    float const sin_r = std::sin(rotation);
    auto const corner = [&](float x, float y)
    { return WorldToScreen(position + glm::vec2{ cos_r * x - sin_r * y, sin_r * x + cos_r * y }); };

    ScreenBox box;
    box.Corners = { corner(-half.x, half.y), corner(half.x, half.y), corner(half.x, -half.y), corner(-half.x, -half.y) };
    box.Centre = WorldToScreen(position);
    return box;
}

bool LevelEditorPanel::ScreenBox::Contains(ImVec2 point) const
{
    // Inside a convex shape: the point is on the same side of every edge.
    bool has_positive = false;
    bool has_negative = false;
    for (std::size_t i = 0; i < Corners.size(); ++i)
    {
        ImVec2 const a = Corners[i];
        ImVec2 const b = Corners[(i + 1) % Corners.size()];
        float const cross = (b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x);
        has_positive = has_positive || cross > 0.0f;
        has_negative = has_negative || cross < 0.0f;
    }
    return !(has_positive && has_negative);
}

void LevelEditorPanel::ScreenBox::Draw(ImDrawList* draw_list, ImU32 color, float thickness) const
{
    draw_list->AddQuad(Corners[0], Corners[1], Corners[2], Corners[3], color, thickness);
}

void LevelEditorPanel::ScreenBox::DrawUpTick(ImDrawList* draw_list, ImU32 color) const
{
    // From the centre to the middle of the object's own top edge.
    ImVec2 const top{ (Corners[0].x + Corners[1].x) * 0.5f, (Corners[0].y + Corners[1].y) * 0.5f };
    draw_list->AddLine(Centre, top, color, 2.0f);
}

ImVec2 LevelEditorPanel::ScreenBox::LabelAnchor() const
{
    // Above the highest corner on screen, centred on the box.
    float top = Corners[0].y;
    for (ImVec2 const& c : Corners)
    {
        top = std::min(top, c.y);
    }
    return ImVec2(Centre.x, top);
}

void LevelEditorPanel::DuplicateSelected()
{
    Json& entries = GameObjects();
    if (m_selected < 0 || m_selected >= static_cast<int>(entries.size()))
    {
        return;
    }

    Json copy = entries[static_cast<std::size_t>(m_selected)];
    glm::vec2 const offset{ m_snap && m_snap_step > 0.0f ? m_snap_step : 0.05f, 0.0f };
    glm::vec2 const position = GetEntryVector(copy, "position", glm::vec2{ 0.0f }) + offset;
    auto const insert_at = entries.begin() + m_selected + 1;
    entries.insert(insert_at, std::move(copy));
    ++m_selected;
    SetEntryPosition(entries[static_cast<std::size_t>(m_selected)], position);
    m_live_matches = false; // entries after the copy moved up one, so they no longer line up until a save
}

void LevelEditorPanel::DeleteSelected()
{
    Json& entries = GameObjects();
    if (m_selected < 0 || m_selected >= static_cast<int>(entries.size()))
    {
        return;
    }
    entries.erase(static_cast<std::size_t>(m_selected));
    m_selected = -1;
    m_dragging = false;
    m_live_matches = false; // the game still has the deleted object until a save
    MarkEdited();
}

// ---------------------------------------------------------------------------------------------
// Tiles
// ---------------------------------------------------------------------------------------------

void LevelEditorPanel::SelectTileMap(int index)
{
    CommitIfIdle();
    Json& maps = TileMaps();
    if (index < 0 || index >= static_cast<int>(maps.size()))
    {
        return;
    }

    Json const& entry = maps[static_cast<std::size_t>(index)];
    Json const* const components = FindPrefabComponents(EntryPrefab(entry));
    Json settings = components != nullptr && components->contains("tilemap") ? (*components)["tilemap"] : Json::object();
    if (entry.contains("tilemap") && entry["tilemap"].is_object())
    {
        for (auto it = entry["tilemap"].begin(); it != entry["tilemap"].end(); ++it)
        {
            settings[it.key()] = it.value();
        }
    }

    TileMapInfo info;
    info.Csv = settings.value("csv", std::string{});
    info.TextureName = settings.value("texture", std::string{});
    info.TileSizeInPixels = std::max(1, settings.value("tileSizeInPixels", 32));
    info.CellSize = settings.value("cellSize", 1.0f);
    info.Position = GetEntryVector(entry, "position", glm::vec2{ 0.0f });

    m_tile_map_index = index;
    m_tile_map = info;
    m_tileset = info.TextureName.empty() ? nullptr : Texture::Load(info.TextureName);
    m_brush_tile = 0;
    LoadTiles();
    ClearHistory(); // undo steps hold one map's tiles, so they don't carry over to another map
}

bool LevelEditorPanel::LoadTiles()
{
    m_tiles.clear();
    m_map_size = glm::ivec2{ 0 };
    if (m_tile_map.Csv.empty())
    {
        m_status = "This tile map has no \"csv\"";
        return false;
    }
    std::filesystem::path const path = ProjectFiles::TileMapReadPath(m_tile_map.Csv);
    std::optional<std::string> const text = ProjectFiles::ReadText(path);
    if (!text || !TileMapCsv::Parse(*text, m_tiles, m_map_size))
    {
        m_tiles.clear();
        m_map_size = glm::ivec2{ 0 };
        m_status = "Cannot read " + path.generic_string() + (text ? " (rows of different lengths)" : "");
        return false;
    }
    m_tiles_use_crlf = ProjectFiles::UsesCrlf(*text);
    return true;
}

void LevelEditorPanel::DrawTilesTab()
{
    Json& maps = TileMaps();
    if (maps.empty())
    {
        ImGui::TextDisabled("This scene has no \"tilemaps\" entries.");
        return;
    }

    std::string const preview = m_tile_map_index >= 0 ? std::to_string(m_tile_map_index) + "  " +
                                                            EntryPrefab(maps[static_cast<std::size_t>(m_tile_map_index)])
                                                      : std::string{ "(pick a tile map)" };
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::BeginCombo("Tile map", preview.c_str()))
    {
        for (std::size_t i = 0; i < maps.size(); ++i)
        {
            std::string const label = std::to_string(i) + "  " + EntryPrefab(maps[i]);
            if (ImGui::Selectable(label.c_str(), static_cast<int>(i) == m_tile_map_index))
            {
                SelectTileMap(static_cast<int>(i));
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload CSV"))
    {
        SelectTileMap(m_tile_map_index);
    }

    if (m_tiles.empty())
    {
        ImGui::TextColored(g_ERROR_COLOR, "No tiles loaded. %s", m_status.c_str());
        return;
    }

    ImGui::TextDisabled("%s  |  %d x %d cells  |  %d px tiles  |  cell %.2f  |  saved to the CSV after each stroke",
                        m_tile_map.Csv.c_str(), m_map_size.x, m_map_size.y, m_tile_map.TileSizeInPixels,
                        static_cast<double>(m_tile_map.CellSize));
    ImGui::TextDisabled("Left-click paints, right-click erases, Alt+click picks the tile under the mouse.");

    ImGui::Text("Brush: %d", m_brush_tile);
    ImGui::SameLine();
    if (m_tileset)
    {
        ImVec2 const cursor = ImGui::GetCursorScreenPos();
        float const size = ImGui::GetTextLineHeight() * 1.5f;
        DrawTileImage(ImGui::GetWindowDrawList(), m_brush_tile, cursor, ImVec2(cursor.x + size, cursor.y + size), IM_COL32_WHITE);
        ImGui::Dummy(ImVec2(size, size));
        ImGui::SameLine();
    }
    ImGui::SetNextItemWidth(120.0f);
    ImGui::SliderFloat("Palette zoom", &m_palette_zoom, 0.5f, 3.0f, "%.1fx");

    DrawTilePalette();
}

void LevelEditorPanel::DrawTilePalette()
{
    if (!m_tileset)
    {
        ImGui::TextColored(g_ERROR_COLOR, "Cannot load tileset image '%s' from images/.", m_tile_map.TextureName.c_str());
        return;
    }

    int const tile = m_tile_map.TileSizeInPixels;
    int const columns = std::max(1, m_tileset->GetWidth() / tile);
    int const rows = std::max(1, m_tileset->GetHeight() / tile);
    float const cell = static_cast<float>(tile) * m_palette_zoom;

    ImGui::BeginChild("palette", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
    ImVec2 const origin = ImGui::GetCursorScreenPos();
    // Textures are flipped when they load, so the image's top is at v = 1.
    ImGui::Image(static_cast<ImTextureID>(m_tileset->Handle()),
                 ImVec2(cell * static_cast<float>(columns), cell * static_cast<float>(rows)), ImVec2(0.0f, 1.0f),
                 ImVec2(1.0f, 0.0f));

    ImDrawList* const draw_list = ImGui::GetWindowDrawList();
    auto const tile_rect = [&](int id) {
        ImVec2 const top_left{ origin.x + static_cast<float>(id % columns) * cell, origin.y + static_cast<float>(id / columns) * cell };
        return std::pair{ top_left, ImVec2(top_left.x + cell, top_left.y + cell) };
    };

    if (ImGui::IsItemHovered())
    {
        ImVec2 const mouse = ImGui::GetMousePos();
        int const column = std::clamp(static_cast<int>((mouse.x - origin.x) / cell), 0, columns - 1);
        int const row = std::clamp(static_cast<int>((mouse.y - origin.y) / cell), 0, rows - 1);
        int const id = row * columns + column;
        auto const [top_left, bottom_right] = tile_rect(id);
        draw_list->AddRect(top_left, bottom_right, g_HOVER_COLOR);
        ImGui::SetTooltip("Tile %d", id);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            m_brush_tile = id;
        }
    }
    if (m_brush_tile >= 0 && m_brush_tile < columns * rows)
    {
        auto const [top_left, bottom_right] = tile_rect(m_brush_tile);
        draw_list->AddRect(top_left, bottom_right, g_SELECTED_COLOR, 0.0f, 0, 2.0f);
    }
    ImGui::EndChild();
}

void LevelEditorPanel::DrawTilesInWorld()
{
    if (!m_has_view || m_tiles.empty())
    {
        return;
    }

    ImDrawList* const draw_list = ImGui::GetBackgroundDrawList();
    float const cell_size = m_tile_map.CellSize;
    glm::vec2 const origin = m_tile_map.Position;
    auto const cell_rect = [&](glm::ivec2 cell) {
        glm::vec2 const min = origin + glm::vec2{ cell } * cell_size;
        return std::pair{ WorldToScreen(glm::vec2{ min.x, min.y + cell_size }), WorldToScreen(glm::vec2{ min.x + cell_size, min.y }) };
    };

    // Map bounds.
    draw_list->AddRect(WorldToScreen(origin + glm::vec2{ 0.0f, static_cast<float>(m_map_size.y) * cell_size }),
                       WorldToScreen(origin + glm::vec2{ static_cast<float>(m_map_size.x) * cell_size, 0.0f }), g_MAP_BOUNDS_COLOR);

    // Cells changed in the stroke being painted (the game shows them once the stroke is saved).
    if (m_painting && m_committed.Tiles.size() == m_tiles.size())
    {
        for (int y = 0; y < m_map_size.y; ++y)
        {
            for (int x = 0; x < m_map_size.x; ++x)
            {
                glm::ivec2 const cell{ x, y };
                int const tile = GetTile(cell);
                std::size_t const index = static_cast<std::size_t>((m_map_size.y - 1 - y) * m_map_size.x + x);
                if (tile == m_committed.Tiles[index])
                {
                    continue;
                }
                auto const [top_left, bottom_right] = cell_rect(cell);
                if (tile == G_EMPTY_TILE)
                {
                    draw_list->AddRectFilled(top_left, bottom_right, IM_COL32(0, 0, 0, 200));
                }
                else
                {
                    DrawTileImage(draw_list, tile, top_left, bottom_right, IM_COL32_WHITE);
                }
            }
        }
    }

    if (!IsMouseOverWorld() && !m_painting)
    {
        return;
    }

    glm::ivec2 const cell = WorldToCell(ScreenToWorld(ImGui::GetMousePos()));
    bool const inside = IsCellInside(cell);
    if (inside)
    {
        auto const [top_left, bottom_right] = cell_rect(cell);
        if (!ImGui::GetIO().KeyAlt)
        {
            DrawTileImage(draw_list, m_brush_tile, top_left, bottom_right, IM_COL32(255, 255, 255, 150));
        }
        draw_list->AddRect(top_left, bottom_right, ImGui::GetIO().KeyAlt ? g_GHOST_COLOR : g_SELECTED_COLOR, 0.0f, 0, 2.0f);
        DrawLabel(draw_list, ImVec2((top_left.x + bottom_right.x) * 0.5f, top_left.y),
                  "(" + std::to_string(cell.x) + ", " + std::to_string(cell.y) + ")  " + std::to_string(GetTile(cell)));
    }

    // Alt+click picks the tile under the mouse.
    if (ImGui::GetIO().KeyAlt)
    {
        if (inside && IsMouseOverWorld() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && GetTile(cell) != G_EMPTY_TILE)
        {
            m_brush_tile = GetTile(cell);
        }
        return;
    }

    // Left paints, right erases; a stroke lasts while the button is held.
    bool const left = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    bool const right = ImGui::IsMouseDown(ImGuiMouseButton_Right);
    if (!m_painting && IsMouseOverWorld() && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
    {
        m_painting = true;
        m_last_paint_cell = cell;
    }
    if (m_painting)
    {
        if (!left && !right)
        {
            m_painting = false; // CommitIfIdle saves the stroke
            return;
        }
        PaintLine(m_last_paint_cell, cell, left ? m_brush_tile : G_EMPTY_TILE);
        m_last_paint_cell = cell;
    }
}

void LevelEditorPanel::PaintLine(glm::ivec2 from, glm::ivec2 to, int tile_id)
{
    // Every cell between the last and this frame's mouse position, so fast strokes leave no gaps.
    glm::ivec2 const delta = to - from;
    int const steps = std::max(std::abs(delta.x), std::abs(delta.y));
    for (int step = 0; step <= steps; ++step)
    {
        float const t = steps == 0 ? 0.0f : static_cast<float>(step) / static_cast<float>(steps);
        glm::vec2 const point = glm::vec2{ from } + glm::vec2{ delta } * t;
        SetTile(glm::ivec2{ static_cast<int>(std::round(point.x)), static_cast<int>(std::round(point.y)) }, tile_id);
    }
}

void LevelEditorPanel::SetTile(glm::ivec2 cell, int tile_id)
{
    if (!IsCellInside(cell))
    {
        return;
    }
    // Cell y counts up from the bottom; the CSV's first line is the top row.
    int& tile = m_tiles[static_cast<std::size_t>((m_map_size.y - 1 - cell.y) * m_map_size.x + cell.x)];
    if (tile == tile_id)
    {
        return;
    }
    tile = tile_id;
    MarkEdited();
}

int LevelEditorPanel::GetTile(glm::ivec2 cell) const
{
    if (!IsCellInside(cell))
    {
        return G_EMPTY_TILE;
    }
    return m_tiles[static_cast<std::size_t>((m_map_size.y - 1 - cell.y) * m_map_size.x + cell.x)];
}

bool LevelEditorPanel::IsCellInside(glm::ivec2 cell) const
{
    return cell.x >= 0 && cell.y >= 0 && cell.x < m_map_size.x && cell.y < m_map_size.y;
}

glm::ivec2 LevelEditorPanel::WorldToCell(glm::vec2 world) const
{
    // Same as TileMapObject::WorldToCell: the map's bottom-left corner is at its position.
    glm::vec2 const local = (world - m_tile_map.Position) / m_tile_map.CellSize;
    return glm::ivec2{ static_cast<int>(std::floor(local.x)), static_cast<int>(std::floor(local.y)) };
}

void LevelEditorPanel::DrawTileImage(ImDrawList* draw_list, int tile_id, ImVec2 top_left, ImVec2 bottom_right, ImU32 tint) const
{
    if (!m_tileset || tile_id < 0)
    {
        return;
    }
    int const tile = m_tile_map.TileSizeInPixels;
    int const columns = std::max(1, m_tileset->GetWidth() / tile);
    int const rows = std::max(1, m_tileset->GetHeight() / tile);
    if (tile_id >= columns * rows)
    {
        return;
    }

    // Rows count down from the image's top, which is v = 1 because textures are flipped when they load.
    float const u0 = static_cast<float>(tile_id % columns) / static_cast<float>(columns);
    float const u1 = static_cast<float>(tile_id % columns + 1) / static_cast<float>(columns);
    float const v_top = 1.0f - static_cast<float>(tile_id / columns) / static_cast<float>(rows);
    float const v_bottom = 1.0f - static_cast<float>(tile_id / columns + 1) / static_cast<float>(rows);
    draw_list->AddImage(static_cast<ImTextureID>(m_tileset->Handle()), top_left, bottom_right, ImVec2(u0, v_top),
                        ImVec2(u1, v_bottom), tint);
}

bool LevelEditorPanel::WriteTiles()
{
    if (m_tiles.empty())
    {
        return true;
    }
    std::string const error = ProjectFiles::SaveTileMapFile(m_tile_map.Csv, TileMapCsv::Format(m_tiles, m_map_size, m_tiles_use_crlf));
    if (!error.empty())
    {
        m_status = "Tiles not saved: " + error;
        LOG_ERROR(LogCategory::Serialization, "LevelEditorPanel: " + m_status);
        return false;
    }
    m_status = "Saved " + m_tile_map.Csv;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Undo
// ---------------------------------------------------------------------------------------------

void LevelEditorPanel::MarkEdited()
{
    m_has_uncommitted = true;
}

void LevelEditorPanel::CommitIfIdle()
{
    // A change is finished once no widget is being edited and no mouse button is held, so a whole
    // drag or brush stroke becomes one undo step.
    if (!m_has_uncommitted || ImGui::IsAnyItemActive() || m_dragging || m_painting)
    {
        return;
    }
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseDown(ImGuiMouseButton_Right))
    {
        return;
    }

    if (m_tiles != m_committed.Tiles)
    {
        WriteTiles();
    }
    m_undo.push_back(std::move(m_committed));
    if (m_undo.size() > G_MAX_UNDO)
    {
        m_undo.erase(m_undo.begin());
    }
    m_redo.clear();
    m_committed = Snapshot{ m_document, m_tiles };
    m_has_uncommitted = false;
}

void LevelEditorPanel::Undo()
{
    m_dragging = false;
    m_painting = false;
    CommitIfIdle();
    if (m_has_uncommitted || m_undo.empty())
    {
        return;
    }
    m_redo.push_back(Snapshot{ m_document, m_tiles });
    Snapshot const previous = std::move(m_undo.back());
    m_undo.pop_back();
    Restore(previous);
}

void LevelEditorPanel::Redo()
{
    if (m_has_uncommitted || m_redo.empty())
    {
        return;
    }
    m_undo.push_back(Snapshot{ m_document, m_tiles });
    Snapshot const next = std::move(m_redo.back());
    m_redo.pop_back();
    Restore(next);
}

void LevelEditorPanel::Restore(Snapshot const& snapshot)
{
    bool const tiles_changed = snapshot.Tiles != m_tiles;
    Json const before = GameObjects();
    m_document = snapshot.Document;
    m_tiles = snapshot.Tiles;
    m_committed = snapshot;
    if (tiles_changed)
    {
        WriteTiles();
    }
    if (m_selected >= static_cast<int>(GameObjects().size()))
    {
        m_selected = -1;
    }

    // Undoing a move puts the sprite back too. Undo that adds or removes objects can't be lined up
    // with the game, so sprites stop following until the next save.
    Json const& after = GameObjects();
    if (after.size() != before.size())
    {
        m_live_matches = false;
        return;
    }
    for (std::size_t i = 0; i < after.size(); ++i)
    {
        if (after[i] != before[i])
        {
            SyncLiveObject(static_cast<int>(i));
        }
    }
}

void LevelEditorPanel::ClearHistory()
{
    m_undo.clear();
    m_redo.clear();
    m_committed = Snapshot{ m_document, m_tiles };
    m_has_uncommitted = false;
}

#endif // ENGINE_DEVTOOLS
