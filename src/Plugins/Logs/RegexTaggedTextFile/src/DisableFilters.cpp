/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file DisableFilters.cpp
/// @author Alexandru Delegeanu
/// @version 9.4
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::DisableFilters);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::DisableFilters);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

void RegexTaggedTextFile::DisableFilters()
{
    LOG_SCOPE("::DisableFilters()");
    auto const previous_highlights = m_highlight_only_by_log_id;
    auto const previous_match_counts = m_filter_match_counts;
    m_highlight_only_by_log_id.clear();
    m_filter_match_counts.clear();

    if (!static_cast<bool>(m_last_imported_logs_path))
    {
        LOG_INFO("::DisableFilters(): No logs imported before, nothing to disable");
        return;
    }

    m_logs_operation_progress = 0;
    m_logs_operation_target = m_total_logs_imported;

    std::vector<Data::FilteredLog> restored_logs{};
    restored_logs.reserve(m_total_logs_imported);
    for (auto const& storage : m_sqlite_storages)
    {
        auto const count = storage->GetWrittenRows();
        auto const offset = storage->GetIDOffset();
        for (std::size_t index = 0; index < count; ++index)
        {
            if (IsOperationCancellationRequested())
            {
                m_highlight_only_by_log_id = previous_highlights;
                m_filter_match_counts = previous_match_counts;
                m_logs_operation_progress = 0;
                m_logs_operation_target = 0;
                return;
            }
            m_logs_operation_progress.fetch_add(1, std::memory_order_relaxed);
            restored_logs.emplace_back(offset + index);
        }
    }
    m_filtered_logs = std::move(restored_logs);

    LOG_INFO(
        "::DisableFilters(): Successfully disabled filters. Restored {} logs.",
        m_filtered_logs.size());

    m_logs_operation_progress = 0;
    m_logs_operation_target = 0;
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
