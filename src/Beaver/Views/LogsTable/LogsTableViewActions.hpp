/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsTableViewActions.hpp
/// @author Alexandru Delegeanu
/// @version 0.5
/// @brief Actions of @see LogsTableView.hpp
///

#pragma once

#include "Beaver/Data/AppState.hpp"

namespace Beaver::Application::Views::Actions::LogsTableView {

enum class ELogsViewActionViewType : std::uint8_t
{
    None = 0,
    UpdateVisibleLogs = 1,
    SearchLog = 2,
    SearchNextLog = 3,
    SearchPrevLog = 4,
    ClearSearch = 5,
    UpdateAllVisibleLogs = 6,
    LocateAllLog = 7,
};

struct LogsTableViewActionPayload
{
    ELogsViewActionViewType type{ELogsViewActionViewType::None};
    std::vector<Beaver::API::LogsPlugin::Range> visible_logs_indices{};
    Graphite::Common::Utility::UniqueID search_column_id{
        Graphite::Common::Utility::UniqueID::GetDefault()};
    std::string search_text{};
    bool search_ignore_case{true};
    bool search_regex{true};
    bool search_invert{false};
    std::size_t source_index{};
};

namespace Utility {
std::vector<Beaver::API::LogsPlugin::Range> MergeRanges(
    std::vector<Beaver::API::LogsPlugin::Range>& input_ranges);
} // namespace Utility

void HandleLogsTableViewsViewAction(AppState& application_state, LogsTableViewActionPayload const& action);

} // namespace Beaver::Application::Views::Actions::LogsTableView
