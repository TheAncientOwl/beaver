/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetTotalLogs.cpp
/// @author Alexandru Delegeanu
/// @version 9.1
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetTotalLogs);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetTotalLogs);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

std::size_t RegexTaggedTextFile::GetTotalLogs(Beaver::API::LogsPlugin::ELogsScope const scope) const
{
    return scope == Beaver::API::LogsPlugin::ELogsScope::All ? m_total_logs_imported
                                                             : m_filtered_logs.size();
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
