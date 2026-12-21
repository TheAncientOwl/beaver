/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file MainMenuView.cpp
/// @author Alexandru Delegeanu
/// @version 0.29
/// @brief Implementation of @see MainMenuView.hpp.
///

#include <filesystem>

#include "Beaver/Common/Utility/Math.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Common/Utility/Time.hpp"
#include "Graphite/Logger.hpp"
#include "MainMenuView.hpp"

#include "IconsCodicons.h"
#include "imgui.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::MainMenuView);
USE_LOG_SCOPE(Beaver::Application::Views::MainMenuView);

namespace Beaver::Application::Views {

std::string_view MainMenuView::GetViewName() noexcept
{
    return "MainMenuView";
}

std::string_view MainMenuView::GetName() const noexcept
{
    return MainMenuView::GetViewName();
}

MainMenuView::MainMenuView(
    BeaverApplication::BeaverApplication::Ptr application,
    Graphite::Application::Views::RenderPriority const render_priority)
    : TView{std::move(application), render_priority}
{
    LOG_SCOPE("::MainMenuView()");
}

void MainMenuView::OnAdd()
{
    LOG_SCOPE("::OnAdd()");

    // Initialize last visited path
    m_last_file_dialog_path = std::filesystem::current_path();

    // Configure file dialog for importing logs
    std::vector<Graphite::Common::UI::FileFilter> log_filters = {
        {"Log Files", {".log", ".txt"}}, {"All Files", {".*"}}};
    m_file_dialog.SetSelectionCallback([this](const Graphite::Common::UI::FileDialogResult& result) {
        if (result.was_selected)
        {
            LOG_INFO("Selected log file: \"{}\"", result.path);

            m_last_file_dialog_path = result.path.parent_path();
            m_application->As<Beaver::Application::BeaverApplication>()->RequestLogsImport(result.path);
        }
    });
    m_export_file_dialog.SetSelectionCallback(
        [this](Graphite::Common::UI::FileDialogResult const& result) {
            if (result.was_selected)
            {
                m_application->As<Beaver::Application::BeaverApplication>()->RequestLogsExport(
                    result.path);
            }
        });
}

void MainMenuView::OnIterate()
{
    LOG_SCOPE("::OnIterate()");
}

void MainMenuView::OnRender()
{
    LOG_SCOPE("::OnRender()");

    ImGui::BeginDisabled(
        m_application->GetApplicationState().logs_progress.operation !=
        Beaver::Application::ELogsOperation::None);
    m_file_dialog.Render();
    m_export_file_dialog.Render();
    ImGui::EndDisabled();

    RenderMenu();
}

void MainMenuView::OnRemove()
{
    LOG_SCOPE("::OnRemove()");
}

void MainMenuView::RenderMenu()
{
    LOG_SCOPE("::RenderMenu()");
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu(ICON_CI_CODE_OSS " File"))
        {
            if (ImGui::MenuItem(ICON_CI_ROCKET " Import Logs"))
            {
                m_file_dialog.Open(
                    ICON_CI_ROCKET " Select Logs File to Import",
                    Graphite::Common::UI::EFileDialogMode::OpenFile,
                    m_last_file_dialog_path);
            }
            ImGui::BeginDisabled(
                m_application->GetApplicationState().logs.table_header.empty() ||
                m_application->GetApplicationState().logs_progress.operation !=
                    Beaver::Application::ELogsOperation::None);
            if (ImGui::MenuItem(ICON_CI_EXPORT " Export Logs..."))
            {
                m_export_file_dialog.Open(
                    ICON_CI_EXPORT " Export Logs",
                    Graphite::Common::UI::EFileDialogMode::SaveFile,
                    m_last_file_dialog_path,
                    m_last_file_dialog_path,
                    {{"Text Files", {".txt"}}},
                    "logs.txt");
            }
            ImGui::EndDisabled();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(ICON_CI_SQUIRREL " Views"))
        {
            m_application->ForEachView<Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>>(
                [](Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>& menu_item,
                   bool const is_last) {
                    static char display_name_buffer[64];

                    const char* icon = menu_item.IsActive() ? ICON_CI_EYE : ICON_CI_EYE_CLOSED;
                    std::snprintf(
                        display_name_buffer,
                        sizeof(display_name_buffer),
                        "%s %.*s",
                        icon,
                        static_cast<int>(menu_item.GetDisplayName().size()),
                        menu_item.GetDisplayName().data());

                    if (ImGui::MenuItem(display_name_buffer))
                    {
                        menu_item.SetIsActive(!menu_item.IsActive());
                    }

                    if (!is_last)
                    {
                        ImGui::Separator();
                    }
                });

            ImGui::EndMenu();
        }

        auto& app_state{m_application->GetApplicationState()};

        // --- 1. Compute Right Side Stats Width Upfront ---
        char fps_text[16];
        std::snprintf(
            fps_text, sizeof(fps_text), "%.1f FPS", static_cast<double>(ImGui::GetIO().Framerate));

        std::string duration_text{};
        float right_side_width = ImGui::CalcTextSize(fps_text).x;

        if (static_cast<bool>(app_state.logs_progress.start_time))
        {
            auto const end_time{
                static_cast<bool>(app_state.logs_progress.end_time)
                    ? *app_state.logs_progress.end_time
                    : std::chrono::steady_clock::now()};

            duration_text =
                std::string(ICON_CI_CLOCKFACE) +
                (static_cast<bool>(app_state.logs_progress.end_time) ? " Took " : " Elapsed ") +
                Graphite::Common::Utility::Time::FormatDuration(
                    *app_state.logs_progress.start_time, end_time);

            auto const spacing = ImGui::GetStyle().ItemSpacing.x * 2.0f;
            right_side_width += ImGui::CalcTextSize(duration_text.c_str()).x + spacing;
        }

        float const right_side_x =
            ImGui::GetWindowWidth() - right_side_width - ImGui::GetStyle().ItemSpacing.x;

        // --- 2. Render Progress Section (Spanning to right_side_x) ---
        if (app_state.logs_progress.operation != Beaver::Application::ELogsOperation::None)
        {
            auto render_progress = [&,
                                    operation = app_state.logs_plugin.GetLogsOperationUnit() ==
                                                        Beaver::API::LogsPlugin::ELogsOperationUnit::Bytes
                                                    ? "bytes"
                                                    : "logs"](
                                       const char* icon, const char* action_name, std::size_t total) {
                auto const processed{app_state.logs_plugin.GetLogsOperationProgress()};
                auto const percentage{Beaver::Common::Utility::Math::Percentage(processed, total)};

                char overlay_buf[128];
                std::snprintf(
                    overlay_buf,
                    sizeof(overlay_buf),
                    "%s %s %zu/%zu %s (%.1f%%)",
                    icon,
                    action_name,
                    processed,
                    total,
                    operation,
                    static_cast<double>(percentage));

                ImGui::SameLine();
                auto const padding_side{10.0f};
                bool const is_cancellable =
                    app_state.logs_progress.operation == ELogsOperation::Import ||
                    app_state.logs_progress.operation == ELogsOperation::Filter ||
                    app_state.logs_progress.operation == ELogsOperation::DisableFilter ||
                    app_state.logs_progress.operation == ELogsOperation::Search;
                float const cancel_width =
                    is_cancellable ? ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x : 0.0f;
                float const remaining_width = right_side_x - ImGui::GetCursorPosX() -
                                              ImGui::GetStyle().ItemSpacing.x - padding_side * 2 -
                                              cancel_width;

                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + padding_side);
                Graphite::Common::UI::ProgressBar(
                    percentage, std::max(1.0f, remaining_width), overlay_buf);
            };

            switch (app_state.logs_progress.operation)
            {
            case Beaver::Application::ELogsOperation::Import:
                render_progress(
                    ICON_CI_ROCKET, "Imported", app_state.logs_plugin.GetLogsOperationTarget());
                break;

            case Beaver::Application::ELogsOperation::Filter:
                render_progress(
                    ICON_CI_WAND, "Filtered", app_state.logs_plugin.GetLogsOperationTarget());
                break;

            case Beaver::Application::ELogsOperation::DisableFilter:
                render_progress(
                    ICON_CI_WAND, "Removed filters", app_state.logs_plugin.GetLogsOperationTarget());
                break;

            case Beaver::Application::ELogsOperation::Search:
                render_progress(
                    ICON_CI_SEARCH, "Searched", app_state.logs_plugin.GetLogsOperationTarget());
                break;

            case Beaver::Application::ELogsOperation::Export:
                ImGui::SameLine();
                ImGui::TextUnformatted(ICON_CI_EXPORT " Exporting logs...");
                break;

            default:
                LOG_WARN(
                    "Not handled Beaver::Application::ELogsOperation::{}",
                    static_cast<std::uint8_t>(app_state.logs_progress.operation));
                break;
            }

            if (app_state.logs_progress.operation == ELogsOperation::Import ||
                app_state.logs_progress.operation == ELogsOperation::Filter ||
                app_state.logs_progress.operation == ELogsOperation::DisableFilter ||
                app_state.logs_progress.operation == ELogsOperation::Search)
            {
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.10f, 0.10f, 0.65f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.12f, 0.12f, 0.90f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.55f, 0.08f, 0.08f, 0.95f));
                ImGui::BeginDisabled(app_state.logs_plugin.IsOperationCancellationRequested());
                bool const cancel_clicked = ImGui::Button(ICON_CI_CLOSE "##cancel-logs-operation");
                ImGui::EndDisabled();
                Graphite::Common::UI::ItemHoverTooltip("Cancel operation");
                ImGui::PopStyleColor(3);
                if (cancel_clicked)
                {
                    m_application->As<BeaverApplication>()->CancelLogsOperation();
                }
            }
        }

        // --- 3. Render Right Side Stats at right_side_x ---
        ImGui::SetCursorPosX(right_side_x);

        if (!duration_text.empty())
        {
            ImGui::TextDisabled("%s", duration_text.c_str());
            ImGui::SameLine();
        }

        ImGui::TextColored(ImVec4(0.15f, 0.55f, 0.38f, 1.00f), "%s", fps_text);

        ImGui::EndMainMenuBar();
    }
}

} // namespace Beaver::Application::Views
