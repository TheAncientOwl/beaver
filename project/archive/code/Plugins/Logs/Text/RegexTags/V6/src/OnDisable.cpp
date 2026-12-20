/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file OnDisable.cpp
/// @author Alexandru Delegeanu
/// @version 6.2
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V6/RegexTags.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V6);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V6);

namespace Beaver::Plugins::Logs::Text::RegexTags::V6 {

void RegexTags::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    LOG_SCOPE("::OnDisable()");
    LOG_TRACE("::OnDisable()");

    m_filtered_logs.clear();
    m_total_logs_imported = 0;
    m_sqlite_connection.Close();

    SaveSettings();

    SaveRegexTags(m_regex_tags.GetFront());
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V6
