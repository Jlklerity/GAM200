/**
 * @file  JsonEditorPanel.cpp
 * @author Damian Lee
 * @brief DevTools panel that opens, edits and saves any JSON file under data/ (prefabs, scenes, settings).
 */
#include "DevTools/JsonEditorPanel.hpp"
#include "DevTools/DevTools.hpp"

#ifdef ENGINE_DEVTOOLS
#include "DevTools/JsonFormat.hpp"
#include "DevTools/ProjectFiles.hpp"
#include "Logging/Logger.hpp"
#include <imgui.h>
#include <imgui_stdlib.h>

namespace
{
    constexpr float G_FILE_LIST_WIDTH = 240.0f;
    ImVec4 const    g_ERROR_COLOR{ 1.0f, 0.45f, 0.4f, 1.0f };
}

JsonEditorPanel::JsonEditorPanel()
{
    RefreshFileList();
}

void JsonEditorPanel::Draw(Scene& /*scene*/)
{
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S) && m_dirty)
    {
        SaveFile();
    }

    ImGui::BeginChild("files", ImVec2(G_FILE_LIST_WIDTH, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
    DrawFileList();
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("editor");
    DrawEditor();
    ImGui::EndChild();

    DrawUnsavedChangesPopup();
}

void JsonEditorPanel::RefreshFileList()
{
    m_files = ProjectFiles::ListFiles(ProjectFiles::DataSourceRoot(), ".json");
}

void JsonEditorPanel::RequestOpen(std::filesystem::path const& relative_path)
{
    if (relative_path == m_open_file)
    {
        return;
    }
    if (m_dirty)
    {
        m_pending_open = relative_path; // DrawUnsavedChangesPopup opens the prompt at the panel's ID level
        return;
    }
    OpenFile(relative_path);
}

void JsonEditorPanel::OpenFile(std::filesystem::path const& relative_path)
{
    std::filesystem::path const full_path = ProjectFiles::DataSourceRoot() / relative_path;
    std::optional<std::string> const text = ProjectFiles::ReadText(full_path);
    if (!text)
    {
        m_status = "Cannot open " + full_path.generic_string();
        return;
    }

    m_open_file = relative_path;
    m_use_crlf = ProjectFiles::UsesCrlf(*text);
    m_dirty = false;
    try
    {
        m_document = Json::parse(*text);
        m_raw_error.clear();
        m_raw_stale = true;
        m_status = "Opened " + relative_path.generic_string();
    }
    catch (Json::parse_error const& parse_error)
    {
        // Show the broken text in the Raw tab so it can be fixed there.
        m_document = Json::object();
        m_raw_text = *text;
        m_raw_error = parse_error.what();
        m_raw_stale = false;
        m_select_raw_tab = true;
        m_status = relative_path.generic_string() + " is not valid JSON; fix it in the Raw tab";
    }
}

bool JsonEditorPanel::SaveFile()
{
    if (!m_raw_error.empty())
    {
        m_status = "Not saved: the Raw tab has a JSON error";
        return false;
    }

    std::string const error = ProjectFiles::SaveDataFile(m_open_file, JsonFormat::Format(m_document, m_use_crlf));
    if (!error.empty())
    {
        m_status = "Not saved: " + error;
        LOG_ERROR(LogCategory::Serialization, "JsonEditorPanel: " + m_status);
        return false;
    }
    m_status = "Saved " + m_open_file.generic_string() + "; the scene reloaded with it";
    LOG_INFO(LogCategory::Serialization, "JsonEditorPanel: saved " + m_open_file.generic_string());
    m_dirty = false;
    // Hot reload: the game reads data/ only while its scene starts, so start it again with the new file.
    DevTools::RequestSceneReload();
    return true;
}

void JsonEditorPanel::RevertFile()
{
    std::filesystem::path const file = m_open_file;
    m_open_file.clear();
    OpenFile(file);
}

void JsonEditorPanel::DrawFileList()
{
    if (ImGui::Button("Refresh"))
    {
        RefreshFileList();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##filter", "filter", &m_file_filter);
    ImGui::Separator();

    std::filesystem::path current_folder;
    bool first = true;
    for (std::filesystem::path const& file : m_files)
    {
        std::string const name = file.generic_string();
        if (!m_file_filter.empty() && name.find(m_file_filter) == std::string::npos)
        {
            continue;
        }

        // A heading for each folder (prefabs, scenes, settings, ...).
        if (first || file.parent_path() != current_folder)
        {
            current_folder = file.parent_path();
            first = false;
            ImGui::SeparatorText(current_folder.empty() ? "data" : current_folder.generic_string().c_str());
        }

        std::string const label = file.filename().generic_string() + (file == m_open_file && m_dirty ? " *" : "");
        if (ImGui::Selectable((label + "##" + name).c_str(), file == m_open_file))
        {
            RequestOpen(file);
        }
        ImGui::SetItemTooltip("%s", (ProjectFiles::DataSourceRoot() / file).generic_string().c_str());
    }

    if (m_files.empty())
    {
        ImGui::TextDisabled("No .json files in %s", ProjectFiles::DataSourceRoot().generic_string().c_str());
    }
}

void JsonEditorPanel::DrawEditor()
{
    if (m_open_file.empty())
    {
        ImGui::TextDisabled("Pick a file on the left.");
        if (!m_status.empty())
        {
            ImGui::TextWrapped("%s", m_status.c_str());
        }
        return;
    }

    DrawToolbar();

    if (ImGui::BeginTabBar("views"))
    {
        if (ImGui::BeginTabItem("Tree"))
        {
            ImGui::TextDisabled("Right-click a field to add, remove or change its type.");
            if (m_tree.Draw("tree", m_document, m_open_file.filename().generic_string().c_str()))
            {
                m_dirty = true;
                m_raw_stale = true;
            }
            ImGui::EndTabItem();
        }
        ImGuiTabItemFlags const raw_flags = m_select_raw_tab ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        m_select_raw_tab = false;
        if (ImGui::BeginTabItem("Raw", nullptr, raw_flags))
        {
            DrawRawTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void JsonEditorPanel::DrawToolbar()
{
    ImGui::BeginDisabled(!m_dirty);
    if (ImGui::Button("Save"))
    {
        SaveFile();
    }
    ImGui::SetItemTooltip("Ctrl+S");
    ImGui::SameLine();
    if (ImGui::Button("Revert"))
    {
        RevertFile();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::Text("%s%s", m_open_file.generic_string().c_str(), m_dirty ? " *" : "");
    if (!m_status.empty())
    {
        ImGui::SameLine();
        ImGui::TextDisabled("| %s", m_status.c_str());
    }
}

void JsonEditorPanel::DrawRawTab()
{
    if (m_raw_stale)
    {
        m_raw_text = JsonFormat::Format(m_document, false);
        m_raw_error.clear();
        m_raw_stale = false;
    }

    if (m_raw_error.empty())
    {
        ImGui::TextDisabled("Valid JSON. Edits apply as you type.");
    }
    else
    {
        ImGui::TextColored(g_ERROR_COLOR, "%s", m_raw_error.c_str());
    }

    if (ImGui::InputTextMultiline("##raw", &m_raw_text, ImVec2(-FLT_MIN, -FLT_MIN), ImGuiInputTextFlags_AllowTabInput))
    {
        m_dirty = true;
        try
        {
            m_document = Json::parse(m_raw_text);
            m_raw_error.clear();
        }
        catch (Json::parse_error const& parse_error)
        {
            m_raw_error = parse_error.what();
        }
    }
}

void JsonEditorPanel::DrawUnsavedChangesPopup()
{
    if (!m_pending_open.empty() && !ImGui::IsPopupOpen("Unsaved changes"))
    {
        ImGui::OpenPopup("Unsaved changes");
    }
    if (!ImGui::BeginPopupModal("Unsaved changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::Text("%s has unsaved changes.", m_open_file.generic_string().c_str());
    bool answered = false;
    if (ImGui::Button("Save"))
    {
        if (SaveFile())
        {
            OpenFile(m_pending_open); // a failed save keeps the current file open
        }
        answered = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Discard"))
    {
        OpenFile(m_pending_open);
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

#endif // ENGINE_DEVTOOLS
