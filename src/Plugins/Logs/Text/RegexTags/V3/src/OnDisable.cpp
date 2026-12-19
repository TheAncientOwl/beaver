/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file OnDisable.cpp
/// @author Alexandru Delegeanu
/// @version 3.0
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V3/RegexTags.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V3);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V3);

namespace Beaver::Plugins::Logs::Text::RegexTags::V3 {

void RegexTags::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    LOG_SCOPE("::OnDisable()");
    LOG_TRACE("::OnDisable()");

    SaveRegexTags(m_regex_tags.GetFront());
    auto config{GetConfig()};
    config.set("total_logs", 0);
    config.Save();
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V3
