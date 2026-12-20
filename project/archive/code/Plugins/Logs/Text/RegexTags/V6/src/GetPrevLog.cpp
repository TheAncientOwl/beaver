/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetPrevLog.cpp
/// @author Alexandru Delegeanu
/// @version 6.1
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V6/RegexTags.hpp"
#include "Graphite/Logger.hpp"
#include "SQLite/FilteredLogsReader.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V6::GetPrevLog);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V6::GetPrevLog);

namespace Beaver::Plugins::Logs::Text::RegexTags::V6 {

std::optional<std::size_t> RegexTags::GetPrevLog(
    Beaver::API::LogsPlugin::UniqueID const& filter_id,
    std::size_t current_index)
{
    LOG_SCOPE("::GetPrevLog()");

    if (m_filtered_logs.empty())
    {
        return std::nullopt;
    }

    return SQLite::FilteredLogsReader{m_sqlite_connection.GetDatabaseRef()}.GetPrevFilteredIndex(
        m_filtered_logs, filter_id, current_index);
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V6
