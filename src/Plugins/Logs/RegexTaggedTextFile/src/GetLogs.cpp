/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetLogs.cpp
/// @author Alexandru Delegeanu
/// @version 9.5
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include <algorithm>
#include <limits>
#include <vector>

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetLogs);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetLogs);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

void RegexTaggedTextFile::GetLogs(
    std::span<Beaver::API::LogsPlugin::Range const> const ranges,
    Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
    Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
    void* user_data,
    Beaver::API::LogsPlugin::ELogsScope const scope)
{
    LOG_SCOPE("::GetLogs()");

    bool const all_logs = scope == Beaver::API::LogsPlugin::ELogsScope::All;
    auto const total_logs = all_logs ? m_total_logs_imported : m_filtered_logs.size();
    if (total_logs == 0 || ranges.empty() || m_imported_logs_header.empty())
    {
        return;
    }

    // Temporary storage for the strings read from SQLite
    struct ViewIndexData
    {
        std::size_t view_idx;
        std::vector<std::string> data;
    };

    std::vector<std::pair<std::size_t, std::vector<std::string>*>> log_id_to_output;
    std::vector<ViewIndexData> view_data_storage;
    std::vector<SQLiteStorage::Range> requested_id_ranges;

    std::size_t total_requested_logs = 0;
    for (auto const& range : ranges)
    {
        total_requested_logs += (range.end - range.begin);
    }

    view_data_storage.reserve(total_requested_logs);
    log_id_to_output.reserve(total_requested_logs);

    for (auto const& range : ranges)
    {
        auto const range_begin = std::min(range.begin, total_logs);
        auto const range_end = std::min(range.end, total_logs);
        if (range_begin >= range_end)
        {
            continue;
        }

        auto const first_log_id = all_logs ? range_begin : m_filtered_logs[range_begin].log_id;
        auto const last_log_id = all_logs ? range_end - 1 : m_filtered_logs[range_end - 1].log_id;
        requested_id_ranges.push_back({.begin = first_log_id, .end = last_log_id + 1});

        for (std::size_t view_idx = range_begin; view_idx < range_end; ++view_idx)
        {
            auto filtered_item = Data::FilteredLog{view_idx};
            if (!all_logs)
            {
                filtered_item = m_filtered_logs[view_idx];
            }
            else
            {
                auto const filtered_it = std::lower_bound(
                    m_filtered_logs.begin(),
                    m_filtered_logs.end(),
                    view_idx,
                    [](auto const& item, auto const log_id) { return item.log_id < log_id; });
                if (filtered_it != m_filtered_logs.end() && filtered_it->log_id == view_idx)
                {
                    filtered_item = *filtered_it;
                }
                else if (
                    auto const highlight_it = m_highlight_only_by_log_id.find(view_idx);
                    highlight_it != m_highlight_only_by_log_id.end())
                {
                    filtered_item.highlight_filter_id = highlight_it->second;
                }
            }

            GRAPHITE_ASSERT(
                write_metadata != nullptr, "Received nullptr write_metadata function pointer");
            auto const metadata{Beaver::API::LogsPlugin::Adapter::MakeMetadata(
                filtered_item.filter_id, filtered_item.highlight_filter_id, filtered_item.log_id)};
            write_metadata(user_data, view_idx, &metadata);

            std::size_t const log_id = filtered_item.log_id;

            auto& storage = view_data_storage.emplace_back();
            storage.view_idx = view_idx;
            storage.data.resize(m_imported_logs_header.size());

            log_id_to_output.emplace_back(log_id, &storage.data);
        }
    }

    if (requested_id_ranges.empty())
    {
        return;
    }

    std::sort(log_id_to_output.begin(), log_id_to_output.end(), [](auto const& lhs, auto const& rhs) {
        return lhs.first < rhs.first;
    });

    for (auto const& storage : m_sqlite_storages)
    {
        auto const shard_begin = storage->GetIDOffset();
        auto const shard_size = storage->GetWrittenRows();
        auto const shard_end = shard_size > std::numeric_limits<std::size_t>::max() - shard_begin
                                   ? std::numeric_limits<std::size_t>::max()
                                   : shard_begin + shard_size;

        std::vector<SQLiteStorage::Range> shard_id_ranges{};
        shard_id_ranges.reserve(requested_id_ranges.size());
        for (auto const& requested_range : requested_id_ranges)
        {
            auto const begin = std::max(requested_range.begin, shard_begin);
            auto const end = std::min(requested_range.end, shard_end);
            if (begin < end)
            {
                shard_id_ranges.push_back({.begin = begin, .end = end});
            }
        }

        if (!shard_id_ranges.empty())
        {
            storage->ReadRowsByIDsInto(shard_id_ranges, log_id_to_output);
        }
    }

    // Now write all the data out
    for (auto const& storage_item : view_data_storage)
    {
        std::vector<Beaver::API::LogsPlugin::LogRowItem> row_data{};
        row_data.reserve(storage_item.data.size());

        for (auto const& field : storage_item.data)
        {
            row_data.push_back({.data = field.data(), .size = field.size()});
        }

        Beaver::API::LogsPlugin::LogRowData const safe_data{
            .data = row_data.data(), .size = row_data.size()};
        GRAPHITE_ASSERT(write_data != nullptr, "Received nullptr write_data function pointer");
        write_data(user_data, storage_item.view_idx, &safe_data);
    }
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
