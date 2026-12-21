/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file StorageView.cpp
/// @author Alexandru Delegeanu
/// @version 0.2
/// @brief Implementation of @see StorageView.hpp.
///

#include "StorageView.hpp"

#include <cstdio>

#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"
#include "IconsCodicons.h"
#include "imgui.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::StorageView);
USE_LOG_SCOPE(Beaver::Application::Views::StorageView);

namespace Beaver::Application::Views {

namespace {

std::string FormatFileSize(std::uintmax_t bytes)
{
    constexpr char const* suffixes[]{"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    std::size_t suffix{};

    while (value >= 1024.0 && suffix + 1 < std::size(suffixes))
    {
        value /= 1024.0;
        ++suffix;
    }

    char buffer[32]{};
    if (suffix == 0)
    {
        std::snprintf(buffer, sizeof(buffer), "%ju B", bytes);
    }
    else
    {
        std::snprintf(buffer, sizeof(buffer), "%.1f %s", value, suffixes[suffix]);
    }
    return buffer;
}

} // namespace

std::string_view StorageView::GetViewName() noexcept
{
    return "StorageView";
}

std::string_view StorageView::GetName() const noexcept
{
    return GetViewName();
}

StorageView::StorageView(
    BeaverApplication::Ptr application,
    Graphite::Application::Views::RenderPriority const render_priority)
    : TSoftCloseableView{std::move(application), render_priority}
{
    LOG_SCOPE("::StorageView()");
}

void StorageView::OnAdd()
{
    LOG_SCOPE("::OnAdd()");
    m_reimport_dialog.SetSelectionCallback([this](Graphite::Common::UI::FileDialogResult const& result) {
        if (result.was_selected && m_reimport_target)
        {
            auto target = *m_reimport_target;
            m_application->As<BeaverApplication>()->RequestLogsImport(result.path, target.plugin_path);
            m_reimport_target.reset();
        }
    });
}

void StorageView::OnIterate()
{
    LOG_SCOPE("::OnIterate()");
}

void StorageView::OnRender()
{
    LOG_SCOPE("::OnRender()");

    auto& app_state = m_application->GetApplicationState();
    ImGui::Begin(ICON_CI_ARCHIVE " Storage", &app_state.views_active.storage);

    auto const logs = m_application->As<BeaverApplication>()->GetImportedLogs();
    auto const failed_message =
        m_application->As<BeaverApplication>()->GetFailedStorageOperationMessage();
    if (!failed_message.empty())
    {
        ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.25f, 1.0f), "%s", failed_message.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(ICON_CI_REFRESH " Retry"))
        {
            m_application->As<BeaverApplication>()->RetryFailedStorageOperation();
        }
    }
    if (logs.empty())
    {
        ImGui::TextDisabled("Logs you import will appear here.");
    }
    else if (
        ImGui::BeginTable(
            "##imported-logs",
            4,
            ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg |
                ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY))
    {
        ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Plugin", ImGuiTableColumnFlags_WidthFixed, 170.0f);
        ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (std::size_t index = 0; index < logs.size(); ++index)
        {
            auto const& log = logs[index];
            auto const source_status = Data::Logs::GetSourceFileStatus(log);
            bool const plugin_available =
                log.plugin_path.empty()
                    ? app_state.logs_plugin.GetDisplayName() == log.plugin_display_name
                    : std::filesystem::is_regular_file(log.plugin_path);

            if (!plugin_available && !log.plugin_path.empty() &&
                m_notified_missing_plugins.insert(log.plugin_path.string()).second)
            {
                m_application->As<BeaverApplication>()->PushNotification(
                    "Logs plugin is no longer available: " + log.plugin_path.string());
            }
            if (source_status == Data::Logs::ESourceFileStatus::Changed &&
                m_notified_source_files.insert(log.path.string() + ":changed").second)
            {
                m_application->As<BeaverApplication>()->PushNotification(
                    "Source log changed since import. Reimport to refresh parsed storage: " +
                    log.path.string());
            }
            else if (
                source_status == Data::Logs::ESourceFileStatus::Missing &&
                m_notified_source_files.insert(log.path.string() + ":missing").second)
            {
                m_application->As<BeaverApplication>()->PushNotification(
                    "Source log is missing. Select a replacement to reimport: " + log.path.string());
            }

            ImGui::TableNextRow();
            ImGui::PushID(static_cast<int>(index));

            ImGui::TableSetColumnIndex(0);
            ImGui::BeginDisabled(app_state.logs_progress.operation != ELogsOperation::None);
            if (Graphite::Common::UI::IconButton(ICON_CI_PLAY, "Load cached parsed logs", []() {}))
            {
                m_application->As<BeaverApplication>()->RequestLogsImport(
                    log.path, log.plugin_path, true, log.plugin_configuration);
            }

            if (source_status == Data::Logs::ESourceFileStatus::Changed ||
                source_status == Data::Logs::ESourceFileStatus::Missing)
            {
                ImGui::SameLine();
                if (Graphite::Common::UI::IconButton(
                        source_status == Data::Logs::ESourceFileStatus::Changed ? ICON_CI_REFRESH
                                                                                : ICON_CI_REPO_PULL,
                        source_status == Data::Logs::ESourceFileStatus::Changed
                            ? "Source changed: reimport from disk"
                            : "Select replacement source and reimport",
                        []() {}))
                {
                    if (source_status == Data::Logs::ESourceFileStatus::Changed)
                    {
                        m_application->As<BeaverApplication>()->RequestLogsImport(
                            log.path, log.plugin_path);
                    }
                    else
                    {
                        m_reimport_target = log;
                        m_reimport_dialog.Open(
                            "Select Replacement Log",
                            Graphite::Common::UI::EFileDialogMode::OpenFile,
                            m_application->As<BeaverApplication>()->GetHomePath(),
                            log.path.parent_path().empty()
                                ? m_application->As<BeaverApplication>()->GetHomePath()
                                : log.path.parent_path(),
                            {{"Log Files", {".log", ".txt"}}, {"All Files", {".*"}}});
                    }
                }
            }
            ImGui::EndDisabled();

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.12f, 0.12f, 1.0f));
            ImGui::BeginDisabled(app_state.logs_progress.operation != ELogsOperation::None);
            if (Graphite::Common::UI::IconButton(ICON_CI_TRASH, "Delete parsed logs storage", []() {}))
            {
                if (m_application->As<BeaverApplication>()->RemoveImportedLog(log))
                {
                    m_application->As<BeaverApplication>()->PushNotification(
                        "Deleted parsed logs storage. Source log remains intact.");
                }
            }
            ImGui::EndDisabled();
            ImGui::PopStyleColor();

            ImGui::TableSetColumnIndex(1);
            auto const size = FormatFileSize(
                m_application->As<BeaverApplication>()->GetImportedLogsStorageSize(log));
            ImGui::TextDisabled("%s", size.c_str());

            ImGui::TableSetColumnIndex(2);
            if (!plugin_available)
            {
                ImGui::TextColored(
                    ImVec4(0.9f, 0.35f, 0.35f, 1.0f), "%s (missing)", log.plugin_display_name.c_str());
            }
            else
            {
                ImGui::TextUnformatted(log.plugin_display_name.c_str());
            }
            Graphite::Common::UI::ItemHoverTooltip(log.plugin_path.string().c_str());

            ImGui::TableSetColumnIndex(3);
            auto const path = log.path.string();
            if (source_status == Data::Logs::ESourceFileStatus::Missing)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.35f, 0.35f, 1.0f));
            }
            else if (source_status == Data::Logs::ESourceFileStatus::Changed)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.65f, 0.2f, 1.0f));
            }
            ImGui::TextUnformatted(
                (path + (source_status == Data::Logs::ESourceFileStatus::Missing   ? " (missing)"
                         : source_status == Data::Logs::ESourceFileStatus::Changed ? " (changed)"
                                                                                   : ""))
                    .c_str());
            if (source_status == Data::Logs::ESourceFileStatus::Missing ||
                source_status == Data::Logs::ESourceFileStatus::Changed)
            {
                ImGui::PopStyleColor();
            }
            Graphite::Common::UI::ItemHoverTooltip(path.c_str());

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    m_reimport_dialog.Render();
    ImGui::End();
}

void StorageView::OnRemove()
{
    LOG_SCOPE("::OnRemove()");
}

bool StorageView::IsActive() const noexcept
{
    return m_application->GetApplicationState().views_active.storage;
}

void StorageView::SetIsActive(bool const active)
{
    m_application->GetApplicationState().views_active.storage = active;
}

std::string_view StorageView::GetDisplayName() const noexcept
{
    return "Storage";
}

} // namespace Beaver::Application::Views
