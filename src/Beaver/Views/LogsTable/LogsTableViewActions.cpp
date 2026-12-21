/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file LogsTableViewActions.cpp
/// @author Alexandru Delegeanu
/// @version 0.14
/// @brief Main view responsible for rendering logs table.
///

#include "LogsTableViewActions.hpp"
#include "Beaver/API/LogsPlugin/Private/ABI/Adapter.hpp"
#include "Beaver/Data/AppState.hpp"
#include "Beaver/Data/Formatters.hpp" // IWYU pragma: keep <for Range>
#include "Graphite/Logger.hpp"

#include <thread>

DEFINE_LOG_SCOPE(Beaver::Application::Views::LogsTableView::Actions);
USE_LOG_SCOPE(Beaver::Application::Views::LogsTableView::Actions);

namespace Beaver::Application::Views::Actions::LogsTableView {

using namespace Beaver::Application::Data;
using namespace Beaver::Application::Data::Logs;

template <ELogsViewActionViewType ActionType, typename TPayload>
void handle(AppState& application_state, TPayload const& payload) = delete;

namespace Utility {

std::vector<Beaver::API::LogsPlugin::Range> MergeRanges(
    std::vector<Beaver::API::LogsPlugin::Range>& input_ranges)
{
    if (input_ranges.empty())
    {
        return {};
    }

    std::sort(input_ranges.begin(), input_ranges.end(), [](auto const& a, auto const& b) {
        if (a.begin != b.begin)
        {
            return a.begin < b.begin;
        }
        return a.end < b.end;
    });

    std::vector<Beaver::API::LogsPlugin::Range> merged;
    merged.push_back(input_ranges[0]);

    for (std::size_t idx = 1; idx < input_ranges.size(); ++idx)
    {
        auto& last = merged.back();
        auto const& current = input_ranges[idx];

        if (current.begin <= last.end)
        {
            last.end = std::max(last.end, current.end);
        }
        else
        {
            merged.push_back(current);
        }
    }

    return merged;
}

} // namespace Utility

template <>
void handle<ELogsViewActionViewType::UpdateVisibleLogs>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    LOG_SCOPE("::handle<UpdateVisibleLogs>()");
    // LOG_INFO("begin {} | end {}", action.visible_logs_indices.begin, action.visible_logs_indices.end);

    LOG_INFO("::handle<UpdateVisibleLogs>(): cleaning up visible logs indices");
    LOG_INFO("::handle<UpdateVisibleLogs>(): logs indices request: {}", payload.visible_logs_indices);
    auto final_request_indices{std::vector<Beaver::API::LogsPlugin::Range>{}};
    auto const& visible_logs{application_state.logs.visible.GetBack().logs};
    for (auto const& range : payload.visible_logs_indices)
    {
        if (!visible_logs.contains(range.begin) || !visible_logs.contains(range.end - 1))
        {
            final_request_indices.emplace_back(range.begin, range.end);
        }
    }
    final_request_indices = Utility::MergeRanges(final_request_indices);
    LOG_INFO("::handle<UpdateVisibleLogs>(): final logs indices request: {}", final_request_indices);

    application_state.logs.visible.UpdateBackBufferSwap(
        // 1. Prepare Back Buffer
        [payload, columns_count = application_state.logs.table_header.size()](
            VisibleLogs& visible_logs_chunk) {
            if (payload.visible_logs_indices.empty())
            {
                return;
            }

            LOG_INFO(
                "::handle<UpdateVisibleLogs>(): buffer_preparer > Begin culling. Map size: {}",
                visible_logs_chunk.logs.size());

            std::erase_if(
                visible_logs_chunk.logs, [&indices = payload.visible_logs_indices](auto const& item) {
                    const auto idx = item.first;
                    // Check if idx is inside any valid interval
                    for (auto const& interval : indices)
                    {
                        if (idx >= interval.begin && idx < interval.end)
                        {
                            return false; // Keep it
                        }
                    }
                    return true; // Cull it
                });

            LOG_INFO(
                "::handle<UpdateVisibleLogs>(): buffer_preparer > Culling complete. Map size: {}",
                visible_logs_chunk.logs.size());
        },
        // 2. Update Back Buffer
        [&final_request_indices,
         &logs_plugin = application_state.logs_plugin](VisibleLogs& visible_logs_chunk) {
            if (!final_request_indices.empty())
            {
                logs_plugin.GetLogs(
                    final_request_indices,
                    +[](void* user_data,
                        std::size_t const index,
                        Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                        auto& logs = *static_cast<decltype(visible_logs_chunk.logs)*>(user_data);

                        auto& log = logs[index];
                        log.data.clear();
                        log.data.reserve(data->size);

                        for (auto const& value : std::span{data->data, data->size})
                        {
                            log.data.emplace_back(value.data, value.size);
                        }
                    },
                    +[](void* user_data,
                        std::size_t const index,
                        Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                        auto& logs = *static_cast<decltype(visible_logs_chunk.logs)*>(user_data);

                        logs[index].metadata =
                            Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
                    },
                    &visible_logs_chunk.logs);
            }
        });
}

template <>
void handle<ELogsViewActionViewType::UpdateAllVisibleLogs>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    LOG_SCOPE("::handle<UpdateAllVisibleLogs>()");
    std::vector<Beaver::API::LogsPlugin::Range> final_request_indices{};
    auto const& visible_logs = application_state.logs.all_visible.GetBack().logs;
    for (auto const& range : payload.visible_logs_indices)
    {
        if (!visible_logs.contains(range.begin) || !visible_logs.contains(range.end - 1))
        {
            final_request_indices.emplace_back(range);
        }
    }
    final_request_indices = Utility::MergeRanges(final_request_indices);

    application_state.logs.all_visible.UpdateBackBufferSwap(
        [payload](VisibleLogs& visible_logs_chunk) {
            if (payload.visible_logs_indices.empty())
                return;

            std::erase_if(
                visible_logs_chunk.logs, [&indices = payload.visible_logs_indices](auto const& item) {
                    return std::none_of(
                        indices.begin(), indices.end(), [index = item.first](auto const& interval) {
                            return index >= interval.begin && index < interval.end;
                        });
                });
        },
        [&final_request_indices,
         &logs_plugin = application_state.logs_plugin](VisibleLogs& visible_logs_chunk) {
            if (final_request_indices.empty())
                return;

            logs_plugin.GetLogs(
                final_request_indices,
                +[](void* user_data,
                    std::size_t const index,
                    Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowData const* data) {
                    auto& logs = *static_cast<decltype(visible_logs_chunk.logs)*>(user_data);
                    auto& log = logs[index];
                    log.data.clear();
                    log.data.reserve(data->size);
                    for (auto const& value : std::span{data->data, data->size})
                        log.data.emplace_back(value.data, value.size);
                },
                +[](void* user_data,
                    std::size_t const index,
                    Beaver::API::LogsPlugin::Private::ABI::Safe::LogRowMetadata const* metadata) {
                    auto& logs = *static_cast<decltype(visible_logs_chunk.logs)*>(user_data);
                    logs[index].metadata =
                        Beaver::API::LogsPlugin::Private::ABI::Adapter::ToNative(*metadata);
                },
                &visible_logs_chunk.logs,
                Beaver::API::LogsPlugin::ELogsScope::All);
        });
}

template <>
void handle<ELogsViewActionViewType::LocateAllLog>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    if (!application_state.views_active.all_logs_view ||
        payload.source_index >=
            application_state.logs_plugin.GetTotalLogs(Beaver::API::LogsPlugin::ELogsScope::All))
    {
        return;
    }

    application_state.logs.located_log.UpdateBackBufferCopyLocking(
        [source_index = payload.source_index](Data::Logs::LocatedLog& located_log) {
            located_log.index = source_index;
            ++located_log.request_id;
        });
}

template <>
void handle<ELogsViewActionViewType::SearchLog>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    LOG_SCOPE("::handle<SearchLog>()");
    auto const total_logs = application_state.logs_plugin.GetTotalLogs();
    if (total_logs == 0 || payload.search_text.empty())
    {
        return;
    }

    if (application_state.logs_progress.operation != ELogsOperation::None)
    {
        return;
    }
    application_state.logs_plugin.ResetOperationCancellation();
    application_state.logs_progress.operation = ELogsOperation::Search;
    application_state.logs_progress.start_time = std::chrono::steady_clock::now();
    application_state.logs_progress.end_time = std::nullopt;
    std::thread{[&application_state, payload, current_index = total_logs - 1]() mutable {
        auto const match = application_state.logs_plugin.SearchNextLog(
            payload.search_column_id,
            payload.search_text,
            current_index,
            payload.search_ignore_case,
            payload.search_regex,
            payload.search_invert);
        if (!application_state.logs_plugin.IsOperationCancellationRequested())
        {
            application_state.logs.searched_log.UpdateBackBufferCopyLocking(
                [match](Data::Logs::SearchedLog& searched_log) { searched_log.index = match; });
        }
        application_state.logs_progress.operation = ELogsOperation::None;
        application_state.logs_progress.end_time = std::chrono::steady_clock::now();
    }}.detach();
}

template <>
void handle<ELogsViewActionViewType::SearchNextLog>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    LOG_SCOPE("::handle<SearchNextLog>()");
    auto const total_logs = application_state.logs_plugin.GetTotalLogs();
    if (total_logs == 0 || payload.search_text.empty())
    {
        return;
    }

    if (application_state.logs_progress.operation != ELogsOperation::None)
    {
        return;
    }
    auto const current_index =
        application_state.logs.searched_log.GetBack().index.value_or(total_logs - 1);
    application_state.logs_plugin.ResetOperationCancellation();
    application_state.logs_progress.operation = ELogsOperation::Search;
    application_state.logs_progress.start_time = std::chrono::steady_clock::now();
    application_state.logs_progress.end_time = std::nullopt;
    std::thread{[&application_state, payload, current_index]() {
        auto const match = application_state.logs_plugin.SearchNextLog(
            payload.search_column_id,
            payload.search_text,
            current_index,
            payload.search_ignore_case,
            payload.search_regex,
            payload.search_invert);
        if (!application_state.logs_plugin.IsOperationCancellationRequested())
        {
            application_state.logs.searched_log.UpdateBackBufferCopyLocking(
                [match](Data::Logs::SearchedLog& searched_log) { searched_log.index = match; });
        }
        application_state.logs_progress.operation = ELogsOperation::None;
        application_state.logs_progress.end_time = std::chrono::steady_clock::now();
    }}.detach();
}

template <>
void handle<ELogsViewActionViewType::SearchPrevLog>(
    AppState& application_state,
    LogsTableViewActionPayload const& payload)
{
    LOG_SCOPE("::handle<SearchPrevLog>()");
    auto const total_logs = application_state.logs_plugin.GetTotalLogs();
    if (total_logs == 0 || payload.search_text.empty())
    {
        return;
    }

    if (application_state.logs_progress.operation != ELogsOperation::None)
    {
        return;
    }
    auto const current_index = application_state.logs.searched_log.GetBack().index.value_or(0);
    application_state.logs_plugin.ResetOperationCancellation();
    application_state.logs_progress.operation = ELogsOperation::Search;
    application_state.logs_progress.start_time = std::chrono::steady_clock::now();
    application_state.logs_progress.end_time = std::nullopt;
    std::thread{[&application_state, payload, current_index]() {
        auto const match = application_state.logs_plugin.SearchPrevLog(
            payload.search_column_id,
            payload.search_text,
            current_index,
            payload.search_ignore_case,
            payload.search_regex,
            payload.search_invert);
        if (!application_state.logs_plugin.IsOperationCancellationRequested())
        {
            application_state.logs.searched_log.UpdateBackBufferCopyLocking(
                [match](Data::Logs::SearchedLog& searched_log) { searched_log.index = match; });
        }
        application_state.logs_progress.operation = ELogsOperation::None;
        application_state.logs_progress.end_time = std::chrono::steady_clock::now();
    }}.detach();
}

template <>
void handle<ELogsViewActionViewType::ClearSearch>(
    AppState& application_state,
    LogsTableViewActionPayload const& /*payload*/)
{
    application_state.logs.searched_log.UpdateBackBufferCopyLocking(
        [](Data::Logs::SearchedLog& searched_log) { searched_log.index = std::nullopt; });
}

void HandleLogsTableViewsViewAction(AppState& application_state, LogsTableViewActionPayload const& action)
{
    LOG_SCOPE("::HandleLogsTableViewsViewAction()");

    if (action.type == ELogsViewActionViewType::None)
    {
        return;
    }

    switch (action.type)
    {
    case ELogsViewActionViewType::UpdateVisibleLogs: {
        handle<ELogsViewActionViewType::UpdateVisibleLogs>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::SearchLog: {
        handle<ELogsViewActionViewType::SearchLog>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::SearchNextLog: {
        handle<ELogsViewActionViewType::SearchNextLog>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::SearchPrevLog: {
        handle<ELogsViewActionViewType::SearchPrevLog>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::ClearSearch: {
        handle<ELogsViewActionViewType::ClearSearch>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::UpdateAllVisibleLogs: {
        handle<ELogsViewActionViewType::UpdateAllVisibleLogs>(application_state, action);
        break;
    }
    case ELogsViewActionViewType::LocateAllLog: {
        handle<ELogsViewActionViewType::LocateAllLog>(application_state, action);
        break;
    }
    default: {
        LOG_WARN(
            "::HandleLogsTableViewsViewAction(): Unknown action type {}",
            static_cast<std::uint32_t>(action.type));
        break;
    }
    }
}

} // namespace Beaver::Application::Views::Actions::LogsTableView
