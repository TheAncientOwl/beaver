/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file AllLogsView.cpp
/// @author Alexandru Delegeanu
/// @version 0.5
/// @brief Implementation of @see AllLogsView.hpp.

#include "AllLogsView.hpp"

#include "Beaver/Common/Utility/Math.hpp"
#include "Beaver/Data/Formatters.hpp" // IWYU pragma: keep
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

#include "IconsCodicons.h"
#include "imgui.h"
#include "imgui_internal.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::AllLogsView);
USE_LOG_SCOPE(Beaver::Application::Views::AllLogsView);

namespace Beaver::Application::Views {

std::string_view AllLogsView::GetViewName() noexcept
{
    return "AllLogsView";
}

std::string_view AllLogsView::GetName() const noexcept
{
    return GetViewName();
}

AllLogsView::AllLogsView(
    BeaverApplication::BeaverApplication::Ptr application,
    Graphite::Application::Views::RenderPriority const render_priority)
    : TSoftCloseableView{std::move(application), render_priority}
{
    LOG_SCOPE("::AllLogsView()");
}

void AllLogsView::OnAdd()
{
    LOG_SCOPE("::OnAdd()");
}

void AllLogsView::OnIterate()
{
    LOG_SCOPE("::OnIterate()");
    auto& app_state = m_application->GetApplicationState();
    if (app_state.logs_progress.operation == ELogsOperation::None)
    {
        app_state.logs.all_visible.SyncFrontBufferSwap();
        app_state.logs.located_log.SyncFrontBufferCopy();
    }
}

void AllLogsView::OnRender()
{
    LOG_SCOPE("::OnRender()");
    auto& app_state = m_application->GetApplicationState();

    ImGui::Begin(ICON_CI_OUTPUT " All Logs", &app_state.views_active.all_logs_view);

    if (!m_selected_row_text.empty() && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        ImGui::IsKeyPressed(ImGuiKey_C) && (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeySuper))
    {
        std::string selected_text;
        for (auto const& [_, text] : m_selected_row_text)
        {
            if (!selected_text.empty())
                selected_text += '\n';
            selected_text += text;
        }
        ImGui::SetClipboardText(selected_text.c_str());
    }

    if (app_state.logs_progress.operation != Beaver::Application::ELogsOperation::None &&
        app_state.logs_progress.operation != Beaver::Application::ELogsOperation::Search)
    {
        m_autofit_columns_on_load = true;
        auto const processed = app_state.logs_plugin.GetLogsOperationProgress();
        auto const total = app_state.logs_progress.operation == ELogsOperation::Import
                               ? app_state.logs_plugin.GetLogsOperationTarget()
                               : app_state.logs_plugin.GetTotalLogs(API::LogsPlugin::ELogsScope::All);
        ImGui::Text(
            ICON_CI_COFFEE " Operation in progress... %zu/%zu %s (%.1f%%)",
            processed,
            total,
            app_state.logs_plugin.GetLogsOperationUnit() == API::LogsPlugin::ELogsOperationUnit::Bytes
                ? "bytes"
                : "logs",
            static_cast<double>(Common::Utility::Math::Percentage(processed, total)));
    }
    else if (app_state.logs_plugin.GetTotalLogs(API::LogsPlugin::ELogsScope::All) > 0)
    {
        RenderLogsTable();
    }
    else
    {
        ImGui::TextUnformatted(ICON_CI_THINKING " No logs loaded...");
    }

    ImGui::End();
}

bool AllLogsView::IsActive() const noexcept
{
    return m_application->GetApplicationState().views_active.all_logs_view;
}

void AllLogsView::SetIsActive(bool const open)
{
    m_application->GetApplicationState().views_active.all_logs_view = open;
}

std::string_view AllLogsView::GetDisplayName() const noexcept
{
    return "All Logs";
}

void AllLogsView::RenderLogsTable()
{
    LOG_SCOPE("::RenderLogsTable()");
    auto& app_state = m_application->GetApplicationState();
    auto const header_span = app_state.logs_plugin.GetTableHeader();
    std::vector<API::LogsPlugin::ColumnDetails> table_header{header_span.begin(), header_span.end()};

    auto const raw_header =
        std::find_if(table_header.begin(), table_header.end(), [](auto const& header) {
            return header.display_name.starts_with("Raw Log");
        });
    std::optional<std::size_t> raw_column_index;
    if (raw_header != table_header.end())
    {
        raw_column_index = static_cast<std::size_t>(std::distance(table_header.begin(), raw_header));
        if (*raw_column_index > 0)
        {
            std::rotate(
                table_header.begin(),
                table_header.begin() + static_cast<std::ptrdiff_t>(*raw_column_index),
                table_header.begin() + static_cast<std::ptrdiff_t>(*raw_column_index) + 1);
        }
    }

    static Graphite::Common::Utility::UniqueID s_index_id{
        Graphite::Common::Utility::UniqueID::Generate()};
    if (app_state.app_options.show_logs_table_idx)
    {
        table_header.insert(
            table_header.begin() + (raw_column_index ? 1 : 0),
            API::LogsPlugin::ColumnDetails{.id = s_index_id, .display_name = "Index"});
    }

    if (table_header.empty())
        return;

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(10, 5));
    float const row_height = ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;

    if (!ImGui::BeginTable(
            app_state.app_options.show_logs_table_idx ? "AllLogsTable_+index" : "AllLogsTable_-index",
            static_cast<int>(table_header.size()),
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX |
                ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable |
                ImGuiTableFlags_Reorderable | ImGuiTableFlags_SizingFixedFit,
            ImVec2(0.0f, ImGui::GetContentRegionAvail().y)))
    {
        ImGui::PopStyleVar();
        return;
    }

    auto const& front_buffer = app_state.logs.all_visible.GetFront();
    if (m_autofit_columns_on_load && !front_buffer.logs.empty())
    {
        ImGui::TableSetColumnWidthAutoAll(ImGui::GetCurrentTable());
        m_autofit_columns_on_load = false;
    }

    for (auto const& header : table_header)
        ImGui::TableSetupColumn(header.display_name.c_str());
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    auto const& located_log = app_state.logs.located_log.GetFront();
    if (located_log.request_id != m_last_locate_request_id)
    {
        m_last_locate_request_id = located_log.request_id;
        if (located_log.index)
        {
            auto const target_index = *located_log.index;
            m_selected_row_indices = {target_index};
            m_selected_row_text.clear();
            auto const target_top = row_height * static_cast<float>(target_index);
            auto const target_bottom = target_top + row_height;
            auto const current_scroll = ImGui::GetScrollY();
            auto const visible_height = ImGui::GetWindowHeight();
            if (target_top < current_scroll || target_bottom > current_scroll + visible_height)
            {
                ImGui::SetScrollY(std::max(0.0f, target_top - row_height * 2.0f));
            }
        }
    }

    auto const total_logs = app_state.logs_plugin.GetTotalLogs(API::LogsPlugin::ELogsScope::All);
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(total_logs), row_height);
    std::vector<API::LogsPlugin::Range> ranges;

    while (clipper.Step())
    {
        static constexpr int margin = 25;
        ranges.emplace_back(
            static_cast<std::size_t>(std::max(0, clipper.DisplayStart - margin)),
            static_cast<std::size_t>(
                std::min(static_cast<int>(total_logs), clipper.DisplayEnd + margin)));

        for (auto row_idx = clipper.DisplayStart; row_idx < clipper.DisplayEnd; ++row_idx)
        {
            ImGui::TableNextRow();
            auto const table = ImGui::GetCurrentTable();
            ImRect row_rect = table->BgClipRect;
            row_rect.Min.y = std::max(row_rect.Min.y, table->RowPosY1);
            row_rect.Max.y = std::min(row_rect.Max.y, table->RowPosY1 + row_height);
            auto const row_index = static_cast<std::size_t>(row_idx);
            auto const row_it = front_buffer.logs.find(row_index);
            if (row_it == front_buffer.logs.end())
            {
                for (std::size_t column = 0; column < table_header.size(); ++column)
                {
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("...");
                }
                continue;
            }

            auto const& row = row_it->second;
            auto const highlight_it = app_state.filters.id_to_metadata.find(row.metadata.highlight_id);
            bool const has_highlight =
                row.metadata.highlight_id != Graphite::Common::Utility::UniqueID::GetDefault() &&
                highlight_it != app_state.filters.id_to_metadata.cend();
            bool const selected = m_selected_row_indices.contains(row_index);
            if (selected && !m_selected_row_text.contains(row_index))
            {
                m_selected_row_text[row_index] = Data::Logs::JoinLogRow(
                    row_index, row.data, app_state.app_options.show_logs_table_idx);
            }
            if (selected)
            {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_Header));
            }
            else if (has_highlight)
            {
                auto const& highlight = highlight_it->second.colors;
                ImGui::TableSetBgColor(
                    ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(highlight.background));
                ImGui::PushStyleColor(
                    ImGuiCol_Text,
                    Graphite::Common::UI::GetReadableTextColor(
                        highlight.foreground, highlight.background));
            }

            auto render_field = [](std::string const& field) {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(field.c_str());
            };
            if (raw_column_index)
                render_field(row.data[*raw_column_index]);
            if (app_state.app_options.show_logs_table_idx)
            {
                ImGui::TableNextColumn();
                ImGui::Text("%d", row_idx);
            }
            for (std::size_t field_index = 0; field_index < row.data.size(); ++field_index)
            {
                if (!raw_column_index || field_index != *raw_column_index)
                    render_field(row.data[field_index]);
            }

            if (selected)
            {
                ImVec4 border_color = ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive);
                border_color.w *= 0.65f;
                ImGui::TablePushBackgroundChannel();
                ImGui::GetWindowDrawList()->AddRect(
                    ImVec2(row_rect.Min.x + 0.5f, row_rect.Min.y + 0.5f),
                    ImVec2(row_rect.Max.x - 0.5f, row_rect.Max.y - 0.5f),
                    ImGui::GetColorU32(border_color),
                    0.0f,
                    0,
                    1.0f);
                ImGui::TablePopBackgroundChannel();
            }

            bool const hovered = ImGui::IsMouseHoveringRect(row_rect.Min, row_rect.Max, false);
            bool const toggle = ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeySuper;
            if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                auto const row_text = Data::Logs::JoinLogRow(
                    row_index, row.data, app_state.app_options.show_logs_table_idx);
                if (toggle)
                {
                    if (m_selected_row_indices.erase(row_index) == 0)
                    {
                        m_selected_row_indices.insert(row_index);
                        m_selected_row_text[row_index] = row_text;
                    }
                    else
                    {
                        m_selected_row_text.erase(row_index);
                    }
                    m_drag_selection_anchor.reset();
                }
                else
                {
                    m_selected_row_indices = {row_index};
                    m_selected_row_text = {{row_index, row_text}};
                    m_drag_selection_anchor = row_index;
                    m_drag_selection_end = row_index;
                }
            }
            else if (hovered && m_drag_selection_anchor && ImGui::IsMouseDown(ImGuiMouseButton_Left) && !toggle)
            {
                m_drag_selection_end = row_index;
            }

            if (m_drag_selection_anchor && m_drag_selection_end)
            {
                auto const begin = std::min(*m_drag_selection_anchor, *m_drag_selection_end);
                auto const end = std::max(*m_drag_selection_anchor, *m_drag_selection_end);
                m_selected_row_indices.clear();
                std::erase_if(m_selected_row_text, [&](auto const& item) {
                    return item.first < begin || item.first > end;
                });
                for (auto index = begin; index <= end; ++index)
                    m_selected_row_indices.insert(index);
                if (row_index >= begin && row_index <= end)
                {
                    m_selected_row_text[row_index] = Data::Logs::JoinLogRow(
                        row_index, row.data, app_state.app_options.show_logs_table_idx);
                }
            }

            if (!selected && has_highlight)
                ImGui::PopStyleColor();
        }
    }

    Dispatch(
        Actions::LogsTableView::LogsTableViewActionPayload{
            .type = Actions::LogsTableView::ELogsViewActionViewType::UpdateAllVisibleLogs,
            .visible_logs_indices = std::move(ranges)});
    ImGui::EndTable();

    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
    {
        m_drag_selection_anchor.reset();
        m_drag_selection_end.reset();
    }
    ImGui::PopStyleVar();
}

void AllLogsView::OnRemove()
{
    LOG_SCOPE("::OnRemove()");
}

} // namespace Beaver::Application::Views
