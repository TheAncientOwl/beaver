/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsTableView.hpp
/// @author Alexandru Delegeanu
/// @version 0.12
/// @brief Main view responsible for rendering logs table.
///

#pragma once

#include <map>
#include <set>

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Graphite/Application/Views/Utility/TDispatcher.hpp"
#include "LogsTableViewActions.hpp"

namespace Beaver::Application::Views {

class LogsTableView
    : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
    , public Graphite::Application::Views::Utility::
          TDispatcher<LogsTableView, EBeaverAction::LogsTableViewAction, Actions::LogsTableView::LogsTableViewActionPayload>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    LogsTableView(
        BeaverApplication::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

    inline bool IsActive() const noexcept override;
    inline void SetIsActive(bool const open) override;
    inline std::string_view GetDisplayName() const noexcept override;

private:
    void RenderLogsTable();
    void RenderSearchToolbar(std::span<Beaver::API::LogsPlugin::ColumnDetails const> const table_header);

    Graphite::Common::Utility::UniqueID m_search_column_id{
        Graphite::Common::Utility::UniqueID::GetDefault()};
    std::string m_search_text{};
    bool m_search_ignore_case{true};
    bool m_search_regex{true};
    bool m_search_invert{false};
    std::set<std::size_t> m_selected_row_indices{};
    std::map<std::size_t, std::string> m_selected_row_text{};
    std::optional<std::size_t> m_drag_selection_anchor{};
    std::optional<std::size_t> m_drag_selection_end{};
    int m_last_visible_log_start{-1};
    int m_last_visible_log_end{-1};
    bool m_autofit_columns_on_load{true};
};

} // namespace Beaver::Application::Views
