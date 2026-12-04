/**
 * @file  JsonTreeView.cpp
 * @author Damian Lee
 * @brief ImGui widget that shows a JSON value as an editable tree (used by the JSON editor and level editor).
 */
#include "DevTools/JsonTreeView.hpp"

#ifdef ENGINE_DEVTOOLS
#include <imgui.h>
#include <imgui_stdlib.h>
#include <array>
#include <cstdint>

namespace
{
    using Json = nlohmann::ordered_json;

    ImVec4 const g_ERROR_COLOR{ 1.0f, 0.45f, 0.4f, 1.0f };

    // Types offered by "Add field" and "Change type", with the value a new node of that type starts with.
    constexpr std::array<char const*, 7> G_TYPE_NAMES{ "string", "number (float)", "number (int)", "bool", "object", "array", "null" };

    Json MakeDefaultValue(int type_index)
    {
        switch (type_index)
        {
        case 0: return Json("");
        case 1: return Json(0.0);
        case 2: return Json(0);
        case 3: return Json(false);
        case 4: return Json::object();
        case 5: return Json::array();
        default: return Json(nullptr);
        }
    }

    // A short hint for an object in a list, e.g. the prefab of a scene entry, so array items are told apart.
    std::string DescribeObject(Json const& node)
    {
        for (char const* key : { "prefab", "name", "id" })
        {
            auto const it = node.find(key);
            if (it != node.end() && (it->is_string() || it->is_number()))
            {
                return std::string{ key } + ": " + (it->is_string() ? it->get<std::string>() : it->dump());
            }
        }
        return {};
    }
}

bool JsonTreeView::Draw(char const* table_id, Json& root, char const* root_label, float width, float height)
{
    m_changed = false;
    ImGuiTableFlags const flags = ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                  ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable(table_id, 2, flags, ImVec2(width, height)))
    {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 0.4f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.6f);
        ImGui::TableHeadersRow();
        DrawNode(root_label, root, nullptr, {}, 0);
        ImGui::EndTable();
    }
    if (ApplyPendingAction())
    {
        m_changed = true;
    }
    return m_changed;
}

void JsonTreeView::DrawNode(char const* label, Json& node, Json* parent, std::string const& key, std::size_t index)
{
    ImGui::PushID(label);
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);

    bool const is_container = node.is_object() || node.is_array();
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
    if (!is_container)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Bullet;
    }
    if (parent == nullptr)
    {
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
    }
    bool const open = ImGui::TreeNodeEx("node", flags, "%s", label);
    DrawContextMenu(node, parent, key, index);

    ImGui::TableSetColumnIndex(1);
    if (node.is_object())
    {
        std::string const hint = DescribeObject(node);
        ImGui::TextDisabled("{ %zu fields }  %s", node.size(), hint.c_str());
    }
    else if (node.is_array())
    {
        ImGui::TextDisabled("[ %zu items ]", node.size());
    }
    else
    {
        DrawValue(node);
    }

    if (is_container && open)
    {
        if (node.is_object())
        {
            for (auto it = node.begin(); it != node.end(); ++it)
            {
                DrawNode(it.key().c_str(), it.value(), &node, it.key(), 0);
            }
        }
        else
        {
            for (std::size_t i = 0; i < node.size(); ++i)
            {
                DrawNode(std::to_string(i).c_str(), node[i], &node, {}, i);
            }
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void JsonTreeView::DrawValue(Json& node)
{
    ImGui::SetNextItemWidth(-FLT_MIN);
    switch (node.type())
    {
    case Json::value_t::boolean:
    {
        bool value = node.get<bool>();
        if (ImGui::Checkbox("##value", &value)) { node = value; m_changed = true; }
        break;
    }
    case Json::value_t::number_integer:
    case Json::value_t::number_unsigned:
    {
        std::int64_t value = node.get<std::int64_t>();
        if (ImGui::DragScalar("##value", ImGuiDataType_S64, &value, 1.0f)) { node = value; m_changed = true; }
        break;
    }
    case Json::value_t::number_float:
    {
        double value = node.get<double>();
        if (ImGui::DragScalar("##value", ImGuiDataType_Double, &value, 0.01f, nullptr, nullptr, "%.6g",
                              ImGuiSliderFlags_NoRoundToFormat))
        {
            node = value;
            m_changed = true;
        }
        break;
    }
    case Json::value_t::string:
    {
        std::string value = node.get<std::string>();
        if (ImGui::InputText("##value", &value)) { node = value; m_changed = true; }
        break;
    }
    default:
        ImGui::TextDisabled("null");
        break;
    }
}

void JsonTreeView::DrawContextMenu(Json& node, Json* parent, std::string const& key, std::size_t index)
{
    if (!ImGui::BeginPopupContextItem("context"))
    {
        return;
    }

    if (node.is_object())
    {
        ImGui::SetNextItemWidth(140.0f);
        ImGui::InputTextWithHint("##new_key", "new field name", &m_new_key);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(130.0f);
        ImGui::Combo("##new_type", &m_new_type, G_TYPE_NAMES.data(), static_cast<int>(G_TYPE_NAMES.size()));
        ImGui::SameLine();
        bool const exists = node.contains(m_new_key);
        ImGui::BeginDisabled(m_new_key.empty() || exists);
        if (ImGui::Button("Add field"))
        {
            m_pending_action = { ActionKind::AddField, &node, nullptr, m_new_key, 0, MakeDefaultValue(m_new_type) };
            m_new_key.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        if (exists)
        {
            ImGui::TextColored(g_ERROR_COLOR, "'%s' already exists", m_new_key.c_str());
        }
        ImGui::Separator();
    }

    if (node.is_array())
    {
        if (ImGui::MenuItem(node.empty() ? "Add element" : "Add element (copy of last)"))
        {
            m_pending_action = { ActionKind::AddElement, &node, nullptr, {}, 0, {} };
        }
    }

    if (ImGui::BeginMenu("Change type"))
    {
        for (int i = 0; i < static_cast<int>(G_TYPE_NAMES.size()); ++i)
        {
            if (ImGui::MenuItem(G_TYPE_NAMES[static_cast<std::size_t>(i)]))
            {
                m_pending_action = { ActionKind::SetType, &node, nullptr, {}, 0, MakeDefaultValue(i) };
            }
        }
        ImGui::EndMenu();
    }

    if (parent != nullptr && ImGui::MenuItem("Remove"))
    {
        m_pending_action = { ActionKind::Remove, nullptr, parent, key, index, {} };
    }

    ImGui::EndPopup();
}

bool JsonTreeView::ApplyPendingAction()
{
    PendingAction& action = m_pending_action;
    switch (action.Kind)
    {
    case ActionKind::Remove:
        if (action.Parent->is_object())
        {
            action.Parent->erase(action.Key);
        }
        else
        {
            action.Parent->erase(action.Index);
        }
        break;
    case ActionKind::AddField:
        (*action.Target)[action.Key] = action.Value;
        break;
    case ActionKind::AddElement:
        action.Target->push_back(action.Target->empty() ? Json(nullptr) : action.Target->back());
        break;
    case ActionKind::SetType:
        *action.Target = action.Value;
        break;
    case ActionKind::None:
        return false;
    }
    m_pending_action = {};
    return true;
}

#endif // ENGINE_DEVTOOLS
