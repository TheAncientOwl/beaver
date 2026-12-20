/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.cpp
/// @author Alexandru Delegeanu
/// @version 9.0
/// @brief Data implementation
///

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/Data.hpp"

namespace Beaver::Plugins::Logs::RegexTaggedTextFile::Data {

FilteredLog::FilteredLog(std::size_t const log_id) : log_id{log_id}
{
}

FilteredLog::FilteredLog(
    std::size_t const log_id,
    Beaver::API::LogsPlugin::UniqueID const& filter_id,
    Beaver::API::LogsPlugin::UniqueID const& highlight_filter_id)
    : log_id{log_id}, filter_id{filter_id}, highlight_filter_id{highlight_filter_id}
{
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile::Data
