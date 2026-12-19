/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file GetTableHeader.cpp
/// @author Alexandru Delegeanu
/// @version 3.4
/// @brief Implementation @see RegexTags.hpp
///

#include "Beaver/Plugins/Logs/Text/RegexTags/V3/RegexTags.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V3::GetTableHeader);
USE_LOG_SCOPE(Beaver::Plugins::Logs::Text::RegexTags::V3::GetTableHeader);

namespace Beaver::Plugins::Logs::Text::RegexTags::V3 {

std::span<Beaver::API::LogsPlugin::ColumnDetails const> RegexTags::GetTableHeader() const
{
    return m_imported_logs_header;
}

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V3
