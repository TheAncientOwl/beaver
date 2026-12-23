/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsTableView.cpp
/// @author Alexandru Delegeanu
/// @version 0.47
/// @brief Implementation of @see LogsTableView.hpp.
///

#include "LogsTableView.hpp"
#include "Beaver/Common/Utility/Math.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Beaver/Data/Formatters.hpp" // IWYU pragma: keep
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

#include "IconsCodicons.h"
#include "imgui.h"
#include "imgui_internal.h"

DEFINE_LOG_SCOPE(Beaver::Application::Views::LogsTableView);
USE_LOG_SCOPE(Beaver::Application::Views::LogsTableView);

namespace Beaver::Application::Views {

namespace UIHelpers {

std::string FormatLogsCount(std::size_t const count)
{
    auto formatted = std::to_string(count);
    for (auto position = formatted.size(); position > 3; position -= 3)
    {
        formatted.insert(position - 3, 1, ',');
    }
    return formatted;
}

void PushFoundRowStyles()
{
    ImGui::TableSetBgColor(
        ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImVec4{0.0f, 0.4f, 0.0f, 1.0f}));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.9f, 0.0f, 1.0f));
}

void PopFoundRowStyles()
{
    ImGui::PopStyleColor(1);
}

void PushToggleButtonStyle(bool const enabled)
{
    if (!enabled)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, {0.5f, 0.5f, 0.5f, 0.6f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.6f, 0.6f, 0.6f, 0.9f});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, {0.4f, 0.4f, 0.4f, 0.3f});
    }
}

void PopToggleButtonStyle(bool const enabled)
{
    if (!enabled)
    {
        ImGui::PopStyleColor(3);
    }
}

}; // namespace UIHelpers

std::string_view LogsTableView::GetViewName() noexcept
{
    return "LogsTableView";
}

std::string_view LogsTableView::GetName() const noexcept
{
    return LogsTableView::GetViewName();
}

LogsTableView::LogsTableView(
    BeaverApplication::BeaverApplication::Ptr application,
    Graphite::Application::Views::RenderPriority const render_priority)
    : TSoftCloseableView{std::move(application), render_priority}
{
    LOG_SCOPE("::LogsTableView()");
}

void LogsTableView::OnAdd()
{
    LOG_SCOPE("::OnAdd()");
}

void LogsTableView::OnIterate()
{
    LOG_SCOPE("::OnIterate()");
    auto& app_state{m_application->GetApplicationState()};

    if (app_state.logs_progress.operation == Beaver::Application::ELogsOperation::None)
    {
        app_state.logs.visible.SyncFrontBufferSwap();
        app_state.logs.searched_log.SyncFrontBufferCopy();
    }
}

void LogsTableView::OnRender()
{
    LOG_SCOPE("::OnRender()");

    auto& app_state{m_application->GetApplicationState()};

    ImGui::Begin(ICON_CI_OUTPUT " Logs", &app_state.views_active.logs_view);
    if (!m_selected_row_text.empty() && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        ImGui::IsKeyPressed(ImGuiKey_C) && (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeySuper))
    {
        std::string selected_text{};
        for (auto const& [_, text] : m_selected_row_text)
        {
            if (!selected_text.empty())
            {
                selected_text += '\n';
            }
            selected_text += text;
        }
        ImGui::SetClipboardText(selected_text.c_str());
    }
    RenderSearchToolbar(app_state.logs_plugin.GetTableHeader());

    if (app_state.logs_progress.operation == Beaver::Application::ELogsOperation::Export)
    {
        ImGui::TextUnformatted(ICON_CI_EXPORT " Exporting logs...");
    }
    else if (
        app_state.logs_progress.operation != Beaver::Application::ELogsOperation::None &&
        app_state.logs_progress.operation != Beaver::Application::ELogsOperation::Search)
    {
        m_autofit_columns_on_load = true;

        auto const processed{app_state.logs_plugin.GetLogsOperationProgress()};
        auto const total{
            app_state.logs_progress.operation == Beaver::Application::ELogsOperation::Import
                ? app_state.logs_plugin.GetLogsOperationTarget()
                : app_state.logs_plugin.GetTotalLogs()};

        ImGui::Text(
            ICON_CI_COFFEE " Operation in progress... %zu/%zu %s (%.1f%%)",
            processed,
            total,
            app_state.logs_plugin.GetLogsOperationUnit() ==
                    Beaver::API::LogsPlugin::ELogsOperationUnit::Bytes
                ? "bytes"
                : "logs",
            static_cast<double>(Beaver::Common::Utility::Math::Percentage(processed, total)));
    }
    else if (app_state.logs_plugin.GetTotalLogs())
    {
        RenderLogsTable();
    }
    else
    {
        ImGui::TextUnformatted(ICON_CI_THINKING " No logs loaded...");
    }

    ImGui::End();
}

inline bool LogsTableView::IsActive() const noexcept
{
    return m_application->GetApplicationState().views_active.logs_view;
}

inline void LogsTableView::SetIsActive(bool const open)
{
    m_application->GetApplicationState().views_active.logs_view = open;
}

inline std::string_view LogsTableView::GetDisplayName() const noexcept
{
    return "Logs";
}

void LogsTableView::RenderLogsTable()
{
    LOG_SCOPE("::RenderLogsTable()");
    auto& app_state{m_application->GetApplicationState()};
    auto const table_header_span{app_state.logs_plugin.GetTableHeader()};
    std::vector<Beaver::API::LogsPlugin::ColumnDetails> table_header{
        table_header_span.begin(), table_header_span.end()};

    auto const unparsed_header =
        std::find_if(table_header.begin(), table_header.end(), [](auto const& header) {
            return header.display_name.starts_with("Raw Log");
        });
    std::optional<std::size_t> unparsed_column_index{};
    if (unparsed_header != table_header.end())
    {
        unparsed_column_index =
            static_cast<std::size_t>(std::distance(table_header.begin(), unparsed_header));
        if (*unparsed_column_index > 0)
        {
            std::rotate(
                table_header.begin(),
                table_header.begin() + static_cast<std::ptrdiff_t>(*unparsed_column_index),
                table_header.begin() + static_cast<std::ptrdiff_t>(*unparsed_column_index) + 1);
        }
    }

    static Graphite::Common::Utility::UniqueID s_index_id{
        Graphite::Common::Utility::UniqueID::Generate()};
    if (app_state.app_options.show_logs_table_idx)
    {
        table_header.insert(
            table_header.begin() + (unparsed_column_index ? 1 : 0),
            Beaver::API::LogsPlugin::ColumnDetails{.id = s_index_id, .display_name = "Index"});
    }

    if (table_header.empty())
    {
        LOG_TRACE("::RenderLogsTable(): Received empty header");
        m_selected_row_indices.clear();
        m_selected_row_text.clear();
        m_drag_selection_anchor.reset();
        m_drag_selection_end.reset();
        return;
    }

    for (auto const& header : table_header)
    {
        if (header.display_name.starts_with("Raw Log ("))
        {
            auto const count_begin = header.display_name.find('(') + 1;
            auto const count_end = header.display_name.find(')', count_begin);
            auto const unparsed_count = header.display_name.substr(
                count_begin,
                count_end == std::string_view::npos ? std::string_view::npos : count_end - count_begin);
            ImGui::TextColored(
                ImVec4(0.95f, 0.65f, 0.2f, 1.0f),
                "%s log lines could not be parsed and are available in the Raw Log column.",
                std::string{unparsed_count}.c_str());
            break;
        }
    }

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(10, 5));
    float const clipper_row_height =
        ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;
    ImVec2 const outer_size = ImVec2(0.0f, ImGui::GetContentRegionAvail().y);

    if (ImGui::BeginTable(
            app_state.app_options.show_logs_table_idx ? "LogsTable_+index" : "LogsTable_-index",
            static_cast<int>(table_header.size()),
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX |
                ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable |
                ImGuiTableFlags_Reorderable | ImGuiTableFlags_SizingFixedFit,
            outer_size))
    {
        auto const& front_buffer = app_state.logs.visible.GetFront();
        if (m_autofit_columns_on_load && !front_buffer.logs.empty())
        {
            ImGui::TableSetColumnWidthAutoAll(ImGui::GetCurrentTable());
            m_autofit_columns_on_load = false;
        }

        // 1. Render Table Header
        for (auto const& header : table_header)
        {
            ImGui::TableSetupColumn(header.display_name.c_str());
        }
        ImGui::TableSetupScrollFreeze(0, 1);

        ImGui::TableHeadersRow();

        // 2. Search Jump Pre-pass (Before Clipper init)
        auto const& searched_log_state = app_state.logs.searched_log.GetFront();
        static std::optional<std::size_t> s_last_search_index{std::nullopt};
        bool const search_index_changed = s_last_search_index != searched_log_state.index;

        if (search_index_changed)
        {
            s_last_search_index = searched_log_state.index;
            if (searched_log_state.index)
            {
                auto const target_index = *searched_log_state.index;
                auto const target_idx = static_cast<float>(target_index);
                float const target_top = clipper_row_height * target_idx;
                bool const target_was_visible =
                    m_last_visible_log_start >= 0 &&
                    target_index >= static_cast<std::size_t>(m_last_visible_log_start) &&
                    target_index < static_cast<std::size_t>(m_last_visible_log_end);

                if (!target_was_visible)
                {
                    static constexpr float upper_padding_rows = 2.0f;
                    float const target_scroll =
                        std::max(0.0f, target_top - (clipper_row_height * upper_padding_rows));
                    ImGui::SetScrollY(target_scroll);
                }
            }
        }

        // 3. Render Logs Rows using Clipper
        ImGuiListClipper clipper{};
        LOG_DEBUG(
            "::RenderLogsTable(): clipper.Begin({}, {})",
            app_state.logs_plugin.GetTotalLogs(),
            clipper_row_height);
        clipper.Begin(static_cast<int>(app_state.logs_plugin.GetTotalLogs()), clipper_row_height);

        std::vector<Beaver::API::LogsPlugin::Range> ranges{};
        m_last_visible_log_start = -1;
        m_last_visible_log_end = -1;

        while (clipper.Step())
        {
            LOG_TRACE(
                "::RenderLogsTable(): DisplayStart == {} | DisplayEnd == {} | Searched == {} | "
                "ScrollY == {}",
                clipper.DisplayStart,
                clipper.DisplayEnd,
                searched_log_state.index,
                ImGui::GetScrollY());

            static auto constexpr margin{25};
            ranges.emplace_back(
                static_cast<std::size_t>(std::max(0, clipper.DisplayStart - margin)),
                static_cast<std::size_t>(std::min(
                    static_cast<int>(app_state.logs_plugin.GetTotalLogs()),
                    clipper.DisplayEnd + margin)));

            for (auto row_idx = clipper.DisplayStart; row_idx < clipper.DisplayEnd; ++row_idx)
            {
                ImGui::TableNextRow();
                auto const table = ImGui::GetCurrentTable();
                ImRect row_rect = table->BgClipRect;
                row_rect.Min.y = std::max(row_rect.Min.y, table->RowPosY1);
                row_rect.Max.y = std::min(row_rect.Max.y, table->RowPosY1 + clipper_row_height);
                if (row_rect.Min.y <= table->RowPosY1 &&
                    row_rect.Max.y >= table->RowPosY1 + clipper_row_height)
                {
                    if (m_last_visible_log_start < 0)
                    {
                        m_last_visible_log_start = row_idx;
                        m_last_visible_log_end = row_idx + 1;
                    }
                    else
                    {
                        m_last_visible_log_start = std::min(m_last_visible_log_start, row_idx);
                        m_last_visible_log_end = std::max(m_last_visible_log_end, row_idx + 1);
                    }
                }

                auto const it = front_buffer.logs.find(static_cast<std::size_t>(row_idx));
                if (it != front_buffer.logs.cend())
                {
                    auto const& row{it->second};
                    auto const highlight_it =
                        app_state.filters.id_to_metadata.find(row.metadata.highlight_id);
                    bool const has_highlight =
                        row.metadata.highlight_id !=
                            Graphite::Common::Utility::UniqueID::GetDefault() &&
                        highlight_it != app_state.filters.id_to_metadata.cend();

                    auto const row_index = static_cast<std::size_t>(row_idx);
                    bool const is_selected = m_selected_row_indices.contains(row_index);
                    bool row_text_style_pushed = false;
                    if (is_selected)
                    {
                        ImGui::TableSetBgColor(
                            ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_Header));
                    }
                    else if (row_idx == searched_log_state.index)
                    {
                        UIHelpers::PushFoundRowStyles();
                        row_text_style_pushed = true;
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
                        row_text_style_pushed = true;
                    }

                    GRAPHITE_ASSERT(
                        row.data.size() + (app_state.app_options.show_logs_table_idx ? 1 : 0) ==
                            table_header.size(),
                        "Row size != header size");

                    auto render_field = [](std::string const& field) {
                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(field.c_str());
                    };
                    if (unparsed_column_index)
                    {
                        render_field(row.data[*unparsed_column_index]);
                    }
                    if (app_state.app_options.show_logs_table_idx)
                    {
                        ImGui::TableNextColumn();
                        ImGui::Text("%d", row_idx);
                    }
                    for (std::size_t field_index = 0; field_index < row.data.size(); ++field_index)
                    {
                        if (!unparsed_column_index || field_index != *unparsed_column_index)
                            render_field(row.data[field_index]);
                    }

                    if (is_selected)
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

                    bool const row_hovered =
                        ImGui::IsMouseHoveringRect(row_rect.Min, row_rect.Max, false);
                    bool const toggle_selection = ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeySuper;
                    if (row_hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                    {
                        if (app_state.views_active.all_logs_view)
                        {
                            Dispatch(
                                Actions::LogsTableView::LogsTableViewActionPayload{
                                    .type = Actions::LogsTableView::ELogsViewActionViewType::LocateAllLog,
                                    .source_index = row.metadata.source_index});
                        }

                        auto const row_text = Data::Logs::JoinLogRow(
                            row_index, row.data, app_state.app_options.show_logs_table_idx);

                        if (toggle_selection)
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
                    else if (row_hovered && m_drag_selection_anchor && ImGui::IsMouseDown(ImGuiMouseButton_Left) && !toggle_selection)
                    {
                        m_drag_selection_end = row_index;
                    }

                    if (m_drag_selection_anchor && m_drag_selection_end)
                    {
                        auto const drag_begin =
                            std::min(*m_drag_selection_anchor, *m_drag_selection_end);
                        auto const drag_end =
                            std::max(*m_drag_selection_anchor, *m_drag_selection_end);
                        m_selected_row_indices.clear();
                        std::erase_if(m_selected_row_text, [&](auto const& item) {
                            return item.first < drag_begin || item.first > drag_end;
                        });
                        for (auto selected_idx = drag_begin; selected_idx <= drag_end; ++selected_idx)
                        {
                            m_selected_row_indices.insert(selected_idx);
                        }

                        if (row_index >= drag_begin && row_index <= drag_end)
                        {
                            m_selected_row_text[row_index] = Data::Logs::JoinLogRow(
                                row_index, row.data, app_state.app_options.show_logs_table_idx);
                        }
                    }

                    if (row_text_style_pushed && row_idx == searched_log_state.index)
                    {
                        UIHelpers::PopFoundRowStyles();
                    }
                    else if (row_text_style_pushed)
                    {
                        ImGui::PopStyleColor();
                    }
                }
                else
                {
                    // Placeholder for the "Sync Gap" frame / Missing data
                    for (auto _ = 0u; _ < table_header.size(); ++_)
                    {
                        ImGui::TableNextColumn();
                        ImGui::TextDisabled("...");
                    }
                }
            }
        }

        for (auto const& range : ranges)
        {
            LOG_TRACE("::RenderLogsTable(): Request => start {} | end {}", range.begin, range.end);
        }

        Dispatch(
            Actions::LogsTableView::LogsTableViewActionPayload{
                .type = Actions::LogsTableView::ELogsViewActionViewType::UpdateVisibleLogs,
                .visible_logs_indices = std::move(ranges)});

        ImGui::EndTable();

        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        {
            m_drag_selection_anchor.reset();
            m_drag_selection_end.reset();
        }
    }
    ImGui::PopStyleVar();
}

void LogsTableView::RenderSearchToolbar(
    std::span<Beaver::API::LogsPlugin::ColumnDetails const> const table_header)
{
    if (table_header.empty())
        m_search_column_id = Graphite::Common::Utility::UniqueID::GetDefault();

    auto const selected_column =
        std::find_if(table_header.begin(), table_header.end(), [&](auto const& column) {
            return column.id == m_search_column_id;
        });
    if (selected_column == table_header.end() && !table_header.empty())
    {
        m_search_column_id = table_header.front().id;
    }

    auto const selected =
        std::find_if(table_header.begin(), table_header.end(), [&](auto const& column) {
            return column.id == m_search_column_id;
        });

    auto const operation_in_progress = m_application->GetApplicationState().logs_progress.operation !=
                                       Beaver::Application::ELogsOperation::None;
    bool const no_columns = selected == table_header.end();
    auto dispatch_search = [this](auto const type) {
        Dispatch(
            Actions::LogsTableView::LogsTableViewActionPayload{
                .type = type,
                .search_column_id = m_search_column_id,
                .search_text = m_search_text,
                .search_ignore_case = m_search_ignore_case,
                .search_regex = m_search_regex,
                .search_invert = m_search_invert});
    };

    ImGui::BeginDisabled(no_columns || operation_in_progress);
    ImGui::PushItemWidth(160.0f);
    if (ImGui::BeginCombo("##search_column", no_columns ? "Tag" : selected->display_name.c_str()))
    {
        for (auto const& column : table_header)
        {
            if (ImGui::Selectable(column.display_name.c_str(), column.id == m_search_column_id))
            {
                m_search_column_id = column.id;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
    ImGui::EndDisabled();

    ImGui::SameLine();
    Graphite::Common::UI::VerticalSeparator();
    ImGui::SameLine();
    ImGui::BeginDisabled(operation_in_progress);
    bool const search_ignore_case = m_search_ignore_case;
    UIHelpers::PushToggleButtonStyle(search_ignore_case);
    Graphite::Common::UI::IconButton(
        ICON_CI_CASE_SENSITIVE, search_ignore_case ? "Ignore Case: On" : "Ignore Case: Off", [this] {
            m_search_ignore_case = !m_search_ignore_case;
        });
    UIHelpers::PopToggleButtonStyle(search_ignore_case);
    ImGui::SameLine();
    bool const search_regex = m_search_regex;
    UIHelpers::PushToggleButtonStyle(search_regex);
    Graphite::Common::UI::IconButton(ICON_CI_REGEX, search_regex ? "Regex: On" : "Regex: Off", [this] {
        m_search_regex = !m_search_regex;
    });
    UIHelpers::PopToggleButtonStyle(search_regex);
    ImGui::SameLine();
    bool const search_invert = m_search_invert;
    UIHelpers::PushToggleButtonStyle(!search_invert);
    float const comparison_button_width =
        ImGui::CalcTextSize("!=").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    if (ImGui::Button(
            search_invert ? "!=" : "=", ImVec2(comparison_button_width, ImGui::GetFrameHeight())))
    {
        m_search_invert = !m_search_invert;
    }
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip(search_invert ? "Match: Not equal" : "Match: Equal");
    }
    UIHelpers::PopToggleButtonStyle(!search_invert);
    ImGui::EndDisabled();

    ImGui::SameLine();
    Graphite::Common::UI::VerticalSeparator();
    ImGui::SameLine();
    ImGui::BeginDisabled(operation_in_progress);
    ImGui::BeginDisabled(no_columns || m_search_text.empty());
    bool const search_clicked =
        Graphite::Common::UI::IconButton(ICON_CI_SEARCH, "Search from beginning", [&] {
            dispatch_search(Actions::LogsTableView::ELogsViewActionViewType::SearchLog);
        });
    ImGui::EndDisabled();
    ImGui::SameLine();
    Graphite::Common::UI::IconButton(ICON_CI_CLOSE, "Clear search", [&] {
        m_search_text.clear();
        Dispatch(
            Actions::LogsTableView::LogsTableViewActionPayload{
                .type = Actions::LogsTableView::ELogsViewActionViewType::ClearSearch});
    });
    ImGui::EndDisabled();

    ImGui::SameLine();
    Graphite::Common::UI::VerticalSeparator();
    ImGui::SameLine();
    ImGui::BeginDisabled(no_columns || m_search_text.empty() || operation_in_progress);
    Graphite::Common::UI::IconButton(ICON_CI_CHEVRON_LEFT, "Previous match", [&] {
        dispatch_search(Actions::LogsTableView::ELogsViewActionViewType::SearchPrevLog);
    });
    ImGui::SameLine();
    Graphite::Common::UI::IconButton(ICON_CI_CHEVRON_RIGHT, "Next match", [&] {
        dispatch_search(Actions::LogsTableView::ELogsViewActionViewType::SearchNextLog);
    });
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::BeginDisabled(operation_in_progress);
    auto const total_logs = m_application->GetApplicationState().logs_plugin.GetTotalLogs(
        Beaver::API::LogsPlugin::ELogsScope::All);
    auto const total_logs_label = UIHelpers::FormatLogsCount(total_logs) + " total logs";
    float const total_logs_width =
        ImGui::CalcTextSize(total_logs_label.c_str()).x + ImGui::GetStyle().ItemSpacing.x;
    ImGui::SetNextItemWidth(std::max(80.0f, ImGui::GetContentRegionAvail().x - total_logs_width));
    bool const enter_pressed = ImGui::InputTextWithHint(
        "##log_search_pattern",
        m_search_regex ? "Regex..." : "Text...",
        &m_search_text,
        ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("%s", total_logs_label.c_str());

    if (enter_pressed && !no_columns && !m_search_text.empty() && !operation_in_progress &&
        !search_clicked)
    {
        dispatch_search(Actions::LogsTableView::ELogsViewActionViewType::SearchLog);
    }
}

void LogsTableView::OnRemove()
{
    LOG_SCOPE("::OnRemove()");
}

} // namespace Beaver::Application::Views
