/**
 * @file  JsonEditorPanel.hpp
 * @author Damian Lee
 * @brief DevTools panel that opens, edits and saves any JSON file under data/ (prefabs, scenes, settings).
 */
#pragma once
#include "DevTools/DevPanel.hpp"
#include "DevTools/JsonTreeView.hpp"
#include <filesystem>
#include <string>
#include <vector>

// Lists every .json file under data/ and edits the chosen one, either as a tree of typed fields
// (right-click a field to add, remove or change its type) or as raw text that is checked as you type.
//
// Saving writes the project's own data/ folder and the copy next to the executable (see ProjectFiles),
// in the hand-written layout (see JsonFormat), keeping key order and line endings.
class JsonEditorPanel final : public DevPanel
{
public:
    JsonEditorPanel();

    [[nodiscard]] char const* GetName() const override { return "JSON Editor"; }
    void Draw(Scene& scene) override;

private:
    using Json = nlohmann::ordered_json;

    void RefreshFileList();
    void RequestOpen(std::filesystem::path const& relative_path);
    void OpenFile(std::filesystem::path const& relative_path);
    bool SaveFile();
    void RevertFile();

    void DrawFileList();
    void DrawEditor();
    void DrawToolbar();
    void DrawRawTab();
    void DrawUnsavedChangesPopup();

    std::vector<std::filesystem::path> m_files;          // relative to the data/ folder, sorted
    std::string                        m_file_filter;

    std::filesystem::path m_open_file;      // relative path of the file being edited; empty if none
    std::filesystem::path m_pending_open;   // file to open once the unsaved-changes prompt is answered
    Json                  m_document;
    JsonTreeView          m_tree;
    bool                  m_dirty = false;
    bool                  m_use_crlf = false;       // the file had Windows line endings; save it the same way

    std::string m_raw_text;
    std::string m_raw_error;
    bool        m_raw_stale = true;          // m_raw_text no longer matches m_document
    bool        m_select_raw_tab = false;    // switch to the Raw tab next frame (file did not parse)

    std::string m_status;
};
