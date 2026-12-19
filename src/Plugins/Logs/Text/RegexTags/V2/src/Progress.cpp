/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Progress.cpp
/// @author Alexandru Delegeanu
/// @version 2.1
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V2/RegexTags.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V2);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V2);

namespace Beaver::Plugins::Logs::Text::RegexTags::V2 {

std::size_t RegexTags::GetLogsOperationTarget() const
{
    return m_logs_operation_target;
}

std::size_t RegexTags::GetLogsOperationProgress() const
{
    return m_logs_operation_progress;
}

Beaver::API::LogsPlugin::ELogsOperationUnit RegexTags::GetLogsOperationUnit() const
{
    return Beaver::API::LogsPlugin::ELogsOperationUnit::Logs;
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V2
