/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file AllLogsView.hpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief View responsible for rendering the complete logs set.

#pragma once

#include <map>
#include <set>

#include "Beaver.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Graphite/Application/Views/TSoftCloseableView.hpp"
#include "Graphite/Application/Views/Utility/TDispatcher.hpp"
#include "LogsTableViewActions.hpp"

namespace Beaver::Application::Views {

class AllLogsView
    : public Graphite::Application::Views::TSoftCloseableView<AppState, EBeaverAction>
    , public Graphite::Application::Views::Utility::
          TDispatcher<AllLogsView, EBeaverAction::LogsTableViewAction, Actions::LogsTableView::LogsTableViewActionPayload>
{
public:
    static std::string_view GetViewName() noexcept;
    std::string_view GetName() const noexcept override;

    AllLogsView(
        BeaverApplication::BeaverApplication::Ptr application,
        Graphite::Application::Views::RenderPriority const render_priority);

    void OnAdd() override;
    void OnIterate() override;
    void OnRender() override;
    void OnRemove() override;

    bool IsActive() const noexcept override;
    void SetIsActive(bool const open) override;
    std::string_view GetDisplayName() const noexcept override;

private:
    void RenderLogsTable();

    std::set<std::size_t> m_selected_row_indices{};
    std::map<std::size_t, std::string> m_selected_row_text{};
    std::optional<std::size_t> m_drag_selection_anchor{};
    std::optional<std::size_t> m_drag_selection_end{};
    std::uint64_t m_last_locate_request_id{};
    bool m_autofit_columns_on_load{true};
};

} // namespace Beaver::Application::Views
