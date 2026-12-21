/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file OnDisable.cpp
/// @author Alexandru Delegeanu
/// @version 9.3
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

void RegexTaggedTextFile::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    LOG_SCOPE("::OnDisable()");
    LOG_TRACE("::OnDisable()");

    m_imported_logs_header.clear();
    m_filtered_logs.clear();
    m_highlight_only_by_log_id.clear();
    m_filter_match_counts.clear();
    m_total_logs_imported = 0;
    m_sqlite_storages.clear();

    SaveSettings();

    SaveRegexTags(m_regex_tags.GetFront());
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
