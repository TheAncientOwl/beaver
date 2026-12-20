/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file OnDisable.cpp
/// @author Alexandru Delegeanu
/// @version 7.0
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V7/RegexTags.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V7);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V7);

namespace Beaver::Plugins::Logs::Text::RegexTags::V7 {

void RegexTags::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    LOG_SCOPE("::OnDisable()");
    LOG_TRACE("::OnDisable()");

    SaveSettings();

    SaveRegexTags(m_regex_tags.GetFront());
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V7
