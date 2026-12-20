
/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Utilityy.hpp
/// @author Alexandru Delegeanu
/// @version 3.0
/// @brief Utilities
///

#pragma once

#include <memory>
#include <vector>

#include "Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp"
#include "Beaver/Plugins/Logs/Text/RegexTags/V3/Data.hpp"

namespace Beaver::Plugins::Logs::Text::RegexTags::V3::SQLite::Utility {

[[nodiscard]] std::vector<std::string> MakeFieldsIDs(
    std::vector<std::shared_ptr<Data::RegexTag>> const& tags);

[[nodiscard]] std::vector<std::string> MakeFieldsIDs(
    std::vector<Beaver::API::LogsPlugin::ColumnDetails> const& columns);

} // namespace Beaver::Plugins::Logs::Text::RegexTags::V3::SQLite::Utility
