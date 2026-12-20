/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetTableHeader.cpp
/// @author Alexandru Delegeanu
/// @version 9.0
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetTableHeader);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::GetTableHeader);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

std::span<Beaver::API::LogsPlugin::ColumnDetails const> RegexTaggedTextFile::GetTableHeader() const
{
    return m_imported_logs_header;
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
