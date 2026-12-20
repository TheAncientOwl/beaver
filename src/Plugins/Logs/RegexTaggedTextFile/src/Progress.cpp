/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Progress.cpp
/// @author Alexandru Delegeanu
/// @version 9.0
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

std::size_t RegexTaggedTextFile::GetLogsOperationTarget() const
{
    return m_logs_operation_target;
}

std::size_t RegexTaggedTextFile::GetLogsOperationProgress() const
{
    return m_logs_operation_progress;
}

Beaver::API::LogsPlugin::ELogsOperationUnit RegexTaggedTextFile::GetLogsOperationUnit() const
{
    return m_logs_operation_unit;
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
