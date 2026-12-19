/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetTotalLogs.cpp
/// @author Alexandru Delegeanu
/// @version 5.0
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V5/RegexTags.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V5::GetTotalLogs);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V5::GetTotalLogs);

namespace Beaver::Plugins::Logs::Text::RegexTags::V5 {

std::size_t RegexTags::GetTotalLogs() const
{
    auto const total_logs_opt{GetConfig().get<std::size_t>("total_logs")};
    return static_cast<bool>(total_logs_opt) ? *total_logs_opt : 0;
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V5
