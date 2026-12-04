/**
 * @file  JsonTreeView.hpp
 * @author Damian Lee
 * @brief ImGui widget that shows a JSON value as an editable tree (used by the JSON editor and level editor).
 */
#pragma once
#include <nlohmann/json.hpp>
#include <cstddef>
#include <string>

// Draws a JSON value as a two-column table (key, value) with a typed widget per value. Right-click a
// row to add a field, add an array element (a copy of the last), change its type or remove it.
// Keep one JsonTreeView per place it is drawn: it remembers the right-click menu's inputs.
class JsonTreeView
{
public:
    using Json = nlohmann::ordered_json;

    // Draws `root` under the name `root_label`. `width` and `height` size the table (0 = fill the space left).
    // Returns true if anything in `root` changed this frame.
    bool Draw(char const* table_id, Json& root, char const* root_label, float width = 0.0f, float height = 0.0f);

private:
    enum class ActionKind { None, Remove, AddField, AddElement, SetType };

    // A change to the tree's structure, made after the tree is drawn so no loop runs over a
    // container while it changes.
    struct PendingAction
    {
        ActionKind  Kind = ActionKind::None;
        Json*       Target = nullptr; // node to change (AddField, AddElement, SetType)
        Json*       Parent = nullptr; // container to remove from (Remove)
        std::string Key;              // field name (AddField; Remove from an object)
        std::size_t Index = 0;        // element index (Remove from an array)
        Json        Value;            // new field's or node's value (AddField, SetType)
    };

    void DrawNode(char const* label, Json& node, Json* parent, std::string const& key, std::size_t index);
    void DrawValue(Json& node);
    void DrawContextMenu(Json& node, Json* parent, std::string const& key, std::size_t index);
    bool ApplyPendingAction();

    PendingAction m_pending_action;
    std::string   m_new_key;   // "Add field" inputs in the right-click menu
    int           m_new_type = 0;
    bool          m_changed = false;
};
