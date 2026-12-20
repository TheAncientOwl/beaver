/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsTableViewActions.hpp
/// @author Alexandru Delegeanu
/// @version 0.2
/// @brief Actions of @see LogsTableView.hpp
///

#pragma once

#include "Beaver/Data/AppState.hpp"

namespace Beaver::Application::Views::Actions::LogsTableView {

enum class ELogsViewActionViewType : std::uint8_t
{
    None = 0,
    UpdateVisibleLogs = 1,
};

struct LogsTableViewActionPayload
{
    ELogsViewActionViewType type{ELogsViewActionViewType::None};
    std::vector<Beaver::API::LogsPlugin::Range> visible_logs_indices{};
};

namespace Utility {
std::vector<Beaver::API::LogsPlugin::Range> MergeRanges(
    std::vector<Beaver::API::LogsPlugin::Range>& input_ranges);
} // namespace Utility

void HandleLogsTableViewsViewAction(AppState& application_state, LogsTableViewActionPayload const& action);

} // namespace Beaver::Application::Views::Actions::LogsTableView
